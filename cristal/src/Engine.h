#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <vector>
#include "../../common/MidiClock.h"

namespace cristal {

inline float em(float n, float a, float b) { return a * std::pow(b / a, n); }
inline float cl01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

struct Op { int c = 1, f = 0, d = 0, ol = 99, R[4] { 99, 50, 50, 50 }, L[4] { 99, 99, 99, 0 }, vs = 0, ams = 0, rs = 0, fx = 0, on = 1; };
struct Patch { juce::String name; int alg = 5, fb = 6, spd = 35, dly = 0, pmd = 3, amd = 0, wave = 4, pms = 3; Op ops[6]; };

struct Params { float mbr, mdec, msus, vol, bpm, swing, prob, evo, hum, chR, chD, chM, dlT, dlF, dlM, rvS, rvT, rvM, fine;
                bool chOn, dlOn, rvOn, dac, run; int syncMode, root, scale, oct, divIdx, midiMode; bool follow; };

constexpr int MAXSTEPS = 32, NV = 16;
static const float DIVS_B[4] = { .5f, .25f, .1666667f, .125f };

struct Seq { std::atomic<int> d[MAXSTEPS]; std::atomic<float> v[MAXSTEPS], g[MAXSTEPS]; std::atomic<int> len { 16 };
    Seq() { for (int i = 0; i < MAXSTEPS; ++i) { d[i] = -1; v[i] = .75f; g[i] = .6f; } } };

struct DelayLine {
    std::vector<float> b; int w = 0;
    void init(int n) { b.assign((size_t) juce::jmax(4, n), 0.f); w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); }
    inline void push(float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    inline float read(float d) const { const int n = (int) b.size(); d = juce::jlimit(1.f, (float) n - 2.f, d); float rp = (float) w - d; while (rp < 0) rp += (float) n;
        const int i0 = (int) rp; const float f = rp - (float) i0; const int i1 = (i0 + 1) % n; return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f; }
};
struct LP { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set(float fs, float f, float qDb) { f = juce::jlimit(10.f, fs * .45f, f); const float w = juce::MathConstants<float>::twoPi * f / fs, c = std::cos(w), al = std::sin(w) / (2.f * std::pow(10.f, qDb / 20.f)), a0 = 1 + al;
        b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0; }
    inline float tick(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
struct Smooth { float v = 0, t = 0, c = .001f; void setTau(float fs, float tau) { c = 1.f - std::exp(-1.f / (tau * fs)); } inline float tick() { v += (t - v) * c; return v; } };

// Reverb algorítmica de 8 líneas (sin picos de CPU)
struct FDN {
    DelayLine line[8]; DelayLine ap[4]; float lp[8] {}; float apG = .6f; double fs = 48000;
    static constexpr float BASE[8] = { .0297f, .0371f, .0411f, .0437f, .0533f, .0599f, .0677f, .0733f };
    static constexpr float APL[4] = { .0047f, .0036f, .0127f, .0093f };
    float scale = 1, gain[8] {}, damp = .5f; double modPh = 0;
    void prepare(double sr) { fs = sr; for (auto& l : line) l.init((int) (sr * .25)); for (int i = 0; i < 4; ++i) ap[i].init((int) (sr * .02)); }
    void clear() { for (auto& l : line) l.clear(); for (auto& a : ap) a.clear(); for (auto& z : lp) z = 0; }
    void set(float sizeNorm, float t60) { scale = .5f + sizeNorm * 2.f; for (int i = 0; i < 8; ++i) gain[i] = std::pow(10.f, -3.f * BASE[i] * scale / t60); damp = 1.f; }
    inline void tick(float inL, float inR, float& outL, float& outR) {
        float x = (inL + inR) * .5f;
        for (int i = 0; i < 4; ++i) { const float d = ap[i].read(APL[i] * (float) fs); const float v = x + apG * d; ap[i].push(v); x = d - apG * v; }
        modPh += .3 / fs; if (modPh >= 1) modPh -= 1; const float md = std::sin(juce::MathConstants<float>::twoPi * (float) modPh) * .0008f * (float) fs;
        float y[8]; for (int i = 0; i < 8; ++i) { const float len = BASE[i] * scale * (float) fs + (i & 1 ? md : -md); y[i] = line[i].read(len) * gain[i]; }
        float a[8]; for (int i = 0; i < 8; ++i) a[i] = y[i];
        for (int h = 1; h < 8; h <<= 1) for (int i = 0; i < 8; i += h * 2) for (int j = i; j < i + h; ++j) { const float u = a[j], w = a[j + h]; a[j] = u + w; a[j + h] = u - w; }
        for (int i = 0; i < 8; ++i) line[i].push(a[i] * .35355339f + (i & 1 ? inR : inL) * .5f + x * .3f);
        outL = (y[0] + y[2] + y[4] + y[6]) * .5f; outR = (y[1] + y[3] + y[5] + y[7]) * .5f;
    }
};

struct WebComp { float env = 0, cA = 0, cR = 0, thr = -4, ratio = 20, knee = 30, makeup = 1;
    void prepare(float fs, float att, float rel) { cA = 1.f - std::exp(-1.f / (att * fs)); cR = 1.f - std::exp(-1.f / (rel * fs)); }
    float curve(float x) const { const float d = x - thr; if (2 * d < -knee) return x; if (2 * std::abs(d) <= knee) return x + (1.f / ratio - 1.f) * (d + knee / 2) * (d + knee / 2) / (2 * knee); return thr + d / ratio; }
    void setParams(float t, float r) { thr = t; ratio = r; makeup = juce::Decibels::decibelsToGain(-.6f * curve(0.f)); }
    inline float gain(float lvl) { const float x = juce::Decibels::gainToDecibels(lvl, -100.f); const float red = curve(x) - x; env += (red - env) * (red < env ? cA : cR); return juce::Decibels::decibelsToGain(env) * makeup; } };

struct Voice { bool act = false, gate = false; int id = 0, note = 60; float vel = 1; long age = 0; double t = 0;
    double ph[7] {}; double o[7] {}, lv[7] {}, am[7] {}, at[7] {}, inc[7] {}; int st[7] {}; double fb0 = 0, fb1 = 0; float lfoD = 1; };

class Engine {
public:
    void prepare(double sr, int maxBlock);
    void setPatch(const Patch& p) { const juce::SpinLock::ScopedLockType l(lock); pending = p; hasPending = true; }
    void process(juce::AudioBuffer<float>& out, juce::MidiBuffer& midi, const Params& P, bool hostPlaying, double hostPpq, double hostBpm);
    Seq seq;
    // interfaz → audio
    juce::AbstractFifo noteFifo { 128 }; std::array<int, 128> noteBuf {};
    void pushNote(int note, float vel) { int s1, z1, s2, z2; noteFifo.prepareToWrite(1, s1, z1, s2, z2); if (z1 > 0) { noteBuf[(size_t) s1] = note * 1000 + (int) (vel * 100); noteFifo.finishedWrite(1); } }
    std::atomic<bool> panicReq { false }, sustainUi { false };
    // audio → interfaz
    std::atomic<int> uiStep { -1 }; std::atomic<bool> playingNow { false }, susNow { false }; std::atomic<double> bpmNow { 96 };
    std::atomic<int> reqRoot { -1 }, reqFine { -999 }; std::atomic<bool> seqChanged { false };
    std::atomic<int> heldMask[4] {};
    juce::AbstractFifo scopeFifo { 4096 }; std::vector<float> scopeBuf = std::vector<float>(4096);
    void evolve(const Params& P, juce::Random& r);
    int degNote(int d, const Params& P) const;
private:
    double fs = 48000; juce::SpinLock lock; Patch pending, P0; bool hasPending = false;
    std::array<Voice, NV> V; long ageC = 0; int nid = 1;
    int mods[7][6] {}, nm[7] {}, car[6] {}, nc = 1, fbT = 6, fbF = 6; bool isCar[7] {}; double fbA = 0, norm = 1;
    double lp = 0, sh = 0, lb = 0, lu = .5, mw = 0; int bc = 0;
    void prepPatch();
    void on(int id, int note, float vel);
    void off(int id);
    void env(Voice& v, double dt, const Params& P);
    // eventos programados (secuenciador y notas)
    struct Ev { double at; int type; int id; int note; float vel; bool used; }; std::array<Ev, 512> ev {}; int nEv = 0;
    void addEv(double at, int type, int id, int note, float vel);
    std::array<int, 128> held {}; bool sustain = false, midiSus = false; std::vector<int> susQ, susSeq;
    // secuenciador
    emu::ClockIn clockIn; double absClock = 0, intPos = 0; long nextIdx = 0; bool wasRunning = false; juce::Random rnd;
    void schedStep(long a, const Params& P, double stepSamples, double at);
    // efectos
    DelayLine cL, cR, dL, dR; LP dF1, dF2, rT[2]; FDN rev; double chPh = 0; Smooth smChW, smDS, smDt, smDfb, smRS, smVol; WebComp lim;
    float irKey = -1;
};

} // namespace cristal
