#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <vector>
#include "../../common/MidiClock.h"
#include "../../common/PatternQueue.h"

namespace perk {

constexpr int NT = 16, NP = 24, MAXLEN = 64, NV = 48;
enum Machine { BD, TM, SD, RS, CP, HC, HO, CY, CB, FM, FB, NS, GL, NUM_MACH };
inline float em(float n, float a, float b) { return a * std::pow(b / a, n); }
inline float cl01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline bool isNone(float v) { return std::isnan(v); }

// Kit y patrón compartidos entre la interfaz y el audio
struct Kit {
    std::atomic<int> mach[NT], shape[NT], len[NT];
    std::atomic<bool> mute[NT];
    std::atomic<float> P[NT][NP];
    std::atomic<uint8_t> st[NT][MAXLEN];
    std::atomic<float> lk[NT][MAXLEN][NP];
    Kit();
    bool hasLocks(int t, int s) const { for (int p = 0; p < NP; ++p) if (!isNone(lk[t][s][p].load())) return true; return false; }
    void clearLocks(int t, int s) { for (int p = 0; p < NP; ++p) lk[t][s][p] = std::numeric_limits<float>::quiet_NaN(); }
};

// Copia simple para deshacer y guardar
struct KitData {
    int mach[NT], shape[NT], len[NT]; bool mute[NT]; float P[NT][NP]; uint8_t st[NT][MAXLEN]; float lk[NT][MAXLEN][NP];
    void from(const Kit& k); void to(Kit& k) const;
};

struct Params {
    float bpm, swing, acc, comp, vol, mas[8], prob, rat, mut, rlk; int syncMode, midiBase; bool run, rec;
};

// ---------- bloques de DSP
struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    // tipos: 0 paso bajo, 1 paso alto, 2 paso banda, 3 campana. Q en dB para LP/HP (como Web Audio), lineal para banda y campana.
    void set(int type, float fs, float f, float q, float gainDb = 0) {
        f = juce::jlimit(10.f, fs * .45f, f);
        const float w = juce::MathConstants<float>::twoPi * f / fs, c = std::cos(w), s = std::sin(w);
        float Q = (type <= 1) ? std::pow(10.f, q / 20.f) : juce::jmax(.0001f, q);
        const float al = s / (2.f * Q); float B0, B1, B2, A0, A1, A2;
        if (type == 0) { B0 = (1 - c) / 2; B1 = 1 - c; B2 = B0; A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; }
        else if (type == 1) { B0 = (1 + c) / 2; B1 = -(1 + c); B2 = B0; A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; }
        else if (type == 2) { B0 = al; B1 = 0; B2 = -al; A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; }
        else { const float A = std::pow(10.f, gainDb / 40.f); B0 = 1 + al * A; B1 = -2 * c; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * c; A2 = 1 - al / A; }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    inline float tick(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
};
struct ExpSeg { // rampa exponencial como exponentialRampToValueAtTime
    float v = 0, mul = 1; int n = 0;
    void set(float from, float to, float secs, float fs) { from = juce::jmax(1e-6f, from); to = juce::jmax(1e-6f, to); v = from; n = juce::jmax(1, (int) (secs * fs)); mul = std::pow(to / from, 1.f / (float) n); }
    void hold(float x) { v = x; n = 0; mul = 1; }
    inline float tick() { const float o = v; if (n > 0) { v *= mul; --n; } return o; }
};
struct DelayLine {
    std::vector<float> b; int w = 0;
    void init(int n) { b.assign((size_t) juce::jmax(4, n), 0.f); w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); }
    inline void push(float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    inline float read(float d) const { const int n = (int) b.size(); d = juce::jlimit(1.f, (float) n - 2.f, d); float rp = (float) w - d; while (rp < 0) rp += (float) n;
        const int i0 = (int) rp; const float f = rp - (float) i0; const int i1 = (i0 + 1) % n; return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f; }
};
struct WebComp { // compresor con rodilla suave y ganancia de compensación, como DynamicsCompressor de Web Audio
    float env = 0, att = .01f, rel = .15f, cA = 0, cR = 0, thr = -24, ratio = 12, knee = 30, makeup = 1;
    void prepare(float fs) { cA = 1.f - std::exp(-1.f / (att * fs)); cR = 1.f - std::exp(-1.f / (rel * fs)); }
    float curve(float x) const { const float d = x - thr;
        if (2 * d < -knee) return x; if (2 * std::abs(d) <= knee) return x + (1.f / ratio - 1.f) * (d + knee / 2) * (d + knee / 2) / (2 * knee); return thr + d / ratio; }
    void setParams(float t, float r) { thr = t; ratio = r; makeup = juce::Decibels::decibelsToGain(-.6f * curve(0.f)); }
    inline float gain(float lvl) { const float x = juce::Decibels::gainToDecibels(lvl, -100.f); const float red = curve(x) - x;
        env += (red - env) * (red < env ? cA : cR); return juce::Decibels::decibelsToGain(env) * makeup; }
};

// Reverb algorítmica (8 líneas) con puerta opcional: coste constante, sin picos de CPU
struct FDN {
    DelayLine line[8]; DelayLine ap[4]; float lp[8] {}; float apG = .6f; double fs = 48000;
    static constexpr float BASE[8] = { .0297f, .0371f, .0411f, .0437f, .0533f, .0599f, .0677f, .0733f };
    static constexpr float APL[4] = { .0047f, .0036f, .0127f, .0093f };
    float scale = 1, gain[8] {}, damp = .5f; double modPh = 0;
    void prepare(double sr) { fs = sr; for (auto& l : line) l.init((int) (sr * .25)); for (int i = 0; i < 4; ++i) ap[i].init((int) (sr * .02)); }
    void clear() { for (auto& l : line) l.clear(); for (auto& a : ap) a.clear(); for (auto& z : lp) z = 0; }
    void set(float sizeNorm, float t60, float dampHz) {
        scale = .5f + sizeNorm * 2.f;
        for (int i = 0; i < 8; ++i) gain[i] = std::pow(10.f, -3.f * BASE[i] * scale / t60);
        damp = 1.f - std::exp(-juce::MathConstants<float>::twoPi * dampHz / (float) fs);
    }
    inline void tick(float inL, float inR, float& outL, float& outR) {
        float x = (inL + inR) * .5f;
        for (int i = 0; i < 4; ++i) { const float d = ap[i].read(APL[i] * (float) fs); const float v = x + apG * d; ap[i].push(v); x = d - apG * v; }
        modPh += .3 / fs; if (modPh >= 1) modPh -= 1; const float md = std::sin(juce::MathConstants<float>::twoPi * (float) modPh) * .0008f * (float) fs;
        float y[8];
        for (int i = 0; i < 8; ++i) { const float len = BASE[i] * scale * (float) fs + (i & 1 ? md : -md);
            float v = line[i].read(len); lp[i] += (v - lp[i]) * damp; y[i] = lp[i] * gain[i]; }
        // matriz de Hadamard 8x8 (normalizada)
        float a[8]; for (int i = 0; i < 8; ++i) a[i] = y[i];
        for (int h = 1; h < 8; h <<= 1) for (int i = 0; i < 8; i += h * 2) for (int j = i; j < i + h; ++j) { const float u = a[j], w = a[j + h]; a[j] = u + w; a[j + h] = u - w; }
        const float nrm = 0.35355339f;
        for (int i = 0; i < 8; ++i) line[i].push(a[i] * nrm + (i & 1 ? inR : inL) * .5f + x * .3f);
        outL = (y[0] + y[2] + y[4] + y[6]) * .5f; outR = (y[1] + y[3] + y[5] + y[7]) * .5f;
    }
};

struct Voice {
    bool on = false, choke = false; int track = 0, m = 0; long age = 0, endAt = 0; float vel = 0, fade = 1, sat = 0, satK = 1, satN = 1;
    float P[8] {};
    double ph[8] {}; float fr[8] {}; ExpSeg env, env2, env3, fRamp, fRamp2, dev, dev2; Biquad f1, f2, f3; float gainA = 0, gainB = 0;
    // palmas / cencerro / ruido: segmentos de envolvente
    int seg = 0; long segAt[10] {}; float segFrom[10] {}, segTo[10] {}, segLen[10] {};
    // glitch
    int gN = 0, gW = 0, gW2 = -1; long gStart[8] {}; long gLen[8] {}; bool gNoise[8] {}; float gF[8] {};
    // destellos de ruido
    ExpSeg blipE[2]; Biquad blipF[2]; bool blipOn[2] {};
};

struct Strip {
    float P[NP] {}; double amPh = 0; float amF = 1, amD = 0; Biquad eq, hp, lp; int srrR = 1, srrC = 0; float srrH = 0;
    int distK = 0; float distN = 1, vol = .8f, gL = .7f, gR = .7f, dS = 0, rS = 0; float acc = 0; int quiet = 0;
};

class Engine {
public:
    explicit Engine(Kit& k) : kit(k) {}
    void prepare(double sr, int maxBlock);
    void process(juce::AudioBuffer<float>& out, juce::MidiBuffer& midi, const Params& P, bool hostPlaying, double hostPpq, double hostBpm);
    void setIR(float size, float gate);
    // interfaz → audio
    juce::AbstractFifo padFifo { 64 }; std::array<int, 64> padBuf {};
    void pushPad(int t, float vel) { int s1, z1, s2, z2; padFifo.prepareToWrite(1, s1, z1, s2, z2); if (z1 > 0) { padBuf[(size_t) s1] = t * 1000 + (int) (vel * 100); padFifo.finishedWrite(1); } }
    // audio → interfaz
    std::atomic<long> curAbs { -1 }; std::atomic<bool> playingNow { false }; std::atomic<double> bpmNow { 120 };
    std::atomic<int> trigCount[NT] {}; std::atomic<bool> patChanged { false }; std::atomic<int> lastMidiNote { -1 };
    // patrón siguiente (Program Change): solo pasos, longitudes y locks; entra al empezar el compás
    emu::PatternQueue<KitData> nextPat;
    void applyPattern(const KitData& d);
    juce::AbstractFifo scopeFifo { 4096 }; std::vector<float> scopeBuf = std::vector<float>(4096);
    void mutate(float str, juce::Random& r);
    std::array<float, NP> effective(int t, int step, long abs, bool jitter);

private:
    Kit& kit; double fs = 48000; juce::Random rnd;
    std::array<Voice, NV> V; std::array<Strip, NT> S; std::array<float, NT> tAcc {};
    // secuenciador
    emu::ClockIn clockIn; double absClock = 0, intPos = 0; long nextIdx = 0; bool wasRunning = false;
    struct Pending { double at; int t; float vel; int step; long abs; bool used; }; std::array<Pending, 256> pend {};
    void schedStep(long a, const Params& P, double sd, double atSample);
    void trig(int t, float vel, int step, long abs, const Params& P);
    void startVoice(Voice& v, int t, int m, const std::array<float, NP>& p, float vel);
    float tickVoice(Voice& v);
    void applyStrip(int t, const std::array<float, NP>& p);
    float noise() { return rnd.nextFloat() * 2.f - 1.f; }
    // master
    DelayLine eL, eR; Biquad eLp, eLp2, rTone[2]; float dtS = 0, dtT = 0; WebComp comp, lim;
    FDN rev; float gateEnv = 0, gateG = 0; int gateHold = 0, gateLen = 0; bool gateOn = false; juce::AudioBuffer<float> revIn, dry;
};

} // namespace perk
