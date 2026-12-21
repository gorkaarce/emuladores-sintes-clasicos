#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <vector>
#include <memory>
#include "../../common/MidiClock.h"
#include "../../common/PatternQueue.h"

// Trueno TD-4: caja de ritmos y drones de 4 voces híbridas (motor digital + filtro multimodo analógico
// con overdrive), BBD, compresor óptico, LFO y un quinto canal de muestras troceables.
namespace trn {

constexpr int NT = 5, NV = 4, NK = 8, MAXLEN = 64, MAXSL = 64, NPEND = 512;
enum KnobId { TUNE, DECAY, P1, P2, CUT, DRV, SEND, LVL };
static const char* const KID[NK] = { "tune", "dec", "p1", "p2", "cut", "drv", "snd", "lvl" };
static const float SPEEDS[9] = { .25f, 1.f / 3.f, .5f, .75f, 1.f, 1.5f, 2.f, 3.f, 4.f };
static const char* const SPEED_TXT[9] = { "/4", "/3", "/2", "x3/4", "x1", "x1.5", "x2", "x3", "x4" };

inline float em(float n, float a, float b) { return a * std::pow(b / a, n); }
inline float cl01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline bool isNone(float v) { return std::isnan(v); }
constexpr float TWO_PI = 6.28318530718f;

// condiciones de paso: 0 siempre · 1-4 probabilidad 90/50/25/10 % · 5-8 odds 1/2 1/3 1/4 1/8 · 9-12 odds 2/3 3/4 4/5 7/8
inline const char* condText(int c) {
    static const char* T[13] = { "", "90%", "50%", "25%", "10%", "1/2", "1/3", "1/4", "1/8", "2/3", "3/4", "4/5", "7/8" };
    return T[juce::jlimit(0, 12, c)];
}

// Patrón y ajustes de pista, compartidos entre interfaz y audio
struct Kit {
    std::atomic<int> len[NT], speed[NT], dir[NT], shuf[NT], eucK[NT], eucRot[NT];
    std::atomic<bool> mute[NT], eucOn[NT];
    std::atomic<uint8_t> st[NT][MAXLEN], rat[NT][MAXLEN], cond[NT][MAXLEN];
    std::atomic<float> lk[NT][MAXLEN][NK];
    std::atomic<int> nsl { 0 }, sl[MAXSL + 1];
    Kit();
    bool hasLocks(int t, int s) const { for (int k = 0; k < NK; ++k) if (!isNone(lk[t][s][k].load())) return true; return false; }
    void clearLocks(int t, int s) { for (int k = 0; k < NK; ++k) lk[t][s][k] = std::numeric_limits<float>::quiet_NaN(); }
    void clearStep(int t, int s) { st[t][s] = 0; rat[t][s] = 1; cond[t][s] = 0; clearLocks(t, s); }
    void applyEuclid(int t);
};

struct KitData { // copia para deshacer
    int len[NT], speed[NT], dir[NT], shuf[NT], eucK[NT], eucRot[NT]; bool mute[NT], eucOn[NT];
    uint8_t st[NT][MAXLEN], rat[NT][MAXLEN], cond[NT][MAXLEN]; float lk[NT][MAXLEN][NK];
    void from(const Kit& k); void to(Kit& k) const;
};

// Muestra cargada en el canal 5
struct SampleData {
    juce::AudioBuffer<float> buf; double rate = 48000; juce::String path, name;
    std::vector<float> pmin, pmax; // vista reducida para la forma de onda
    int len() const { return buf.getNumSamples(); }
};

struct Params {
    float v[NT][NK]; int algo[NT], mode[NT], vcf[NT];
    float bpm, dTime, dFb, fxRet, lRate, lDepth, cThr, cRatio, cRel, cGain, mDrive, mVol;
    int lWave, lVoice, lDest, groove, syncMode, recBars, recSrc; bool dSync, dVint, lSync, lofi, run, rec;
};

// ---------------- bloques
struct DelayLine {
    std::vector<float> b; int w = 0;
    void init(int n) { b.assign((size_t) juce::jmax(8, n), 0.f); w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); }
    inline void push(float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    inline float read(float d) const { const int n = (int) b.size(); d = juce::jlimit(1.f, (float) n - 3.f, d); float rp = (float) w - d; if (rp < 0) rp += (float) n;
        const int i0 = (int) rp; const float f = rp - (float) i0; const int i1 = i0 + 1 >= n ? 0 : i0 + 1; return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f; }
};

// Filtro de variable de estado (TPT) con saturación suave de OTA a la entrada: el VCF multimodo LP/BP/HP de cada voz
struct SVF {
    float ic1 = 0, ic2 = 0, g = .5f, k = 1.2f, a1 = 0, a2 = 0, a3 = 0;
    void set(float fc, float fs, float q) { fc = juce::jlimit(10.f, fs * .45f, fc); g = std::tan(juce::MathConstants<float>::pi * fc / fs); k = 1.f / q;
        a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    inline void tick(float x, float& lp, float& bp, float& hp) {
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; lp = v2; bp = v1; hp = x - k * v1 - v2;
        // el integrador real satura: limitar la energía guardada evita que una resonancia se dispare con el drive
        ic1 = juce::jlimit(-4.f, 4.f, ic1); ic2 = juce::jlimit(-4.f, 4.f, ic2);
    }
    void reset() { ic1 = ic2 = 0; }
};

struct OnePole { float z = 0, a = 1; void set(float fc, float fs) { a = 1.f - std::exp(-TWO_PI * juce::jmin(fc, fs * .49f) / fs); } inline float lp(float x) { z += a * (x - z); return z; } };

// Resonador modal de 2º orden: decaimiento exacto en segundos
struct Mode {
    float y1 = 0, y2 = 0, c1 = 0, c2 = 0, gn = 0, sw = 0;
    void set(float f, float t60, float fs) { f = juce::jlimit(10.f, fs * .45f, f); const float r = std::exp(-6.9078f / (juce::jmax(.002f, t60) * fs));
        c1 = 2.f * r * std::cos(TWO_PI * f / fs); sw = std::sin(TWO_PI * f / fs); c2 = -r * r; gn = (1.f - r * r) * .5f; }
    inline float tick(float x) { const float y = c1 * y1 + c2 * y2 + gn * x; y2 = y1; y1 = y; return y; }
    void reset() { y1 = y2 = 0; }
};

// ---------------- voz sintética (una por pista, monofónica como el original)
struct Voice {
    int track = 0, algo = 0, mode = 0, vcf = 0; bool on = false, drone = false;
    float lock[NK]; float eff[NK] {}; float vel = 1;
    // envolventes
    float amp = 0, ampMul = .999f, atk = 1, atkInc = 1, pe = 0, peMul = .99f, tr = 0, trMul = .9f, ne = 0, neMul = .99f, ie = 0, ieMul = .99f, tw = 0, twMul = .99f;
    long age = 0;
    // osciladores
    double ph = 0, ph2 = 0, phs[24] {}; float pf[24] {}, pa[24] {}, pm[24] {}, pd[24] {};
    float f0 = 100, lastOut = 0, tail = 0, tailMul = .99f, held = 0; int holdC = 0, holdN = 1;
    // ruido y estado de algoritmos
    uint32_t seed = 22222; float bp1 = 0, bp2 = 0, nlp = 0, nhp = 0; SVF nf, nf2; Mode md[6]; float mdAmp[6] {};
    int burstN = 0, burstI = 0; long burstNext = 0, burstGap = 0; float burstE = 0;
    DelayLine ks; float ksLp = 0, ksAp = 0, ksX = 0; int ksExc = 0; DelayLine ap[3]; float tailFb = 0;
    // VCF y drive analógicos
    SVF vcfF; float drvLp = 0;
    inline float white() { seed = seed * 1664525u + 1013904223u; return (float) (int32_t) seed * (1.f / 2147483648.f); }
};

// ---------------- voz de muestras (canal 5)
struct SVoice {
    bool on = false, loop = false, rev = false; double pos = 0, inc = 1, a = 0, b = 0; float amp = 0, ampMul = 1, vel = 1, lock[NK]; float eff[NK] {};
    SVF fL, fR; float tail[2] {}, tailMul = .99f, last[2] {}, hold[2] {}; int holdC = 0; int slice = 0;
};

class Engine {
public:
    explicit Engine(Kit& k);
    void prepare(double sr, int maxBlock);
    void process(juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>* in, juce::MidiBuffer& midi, const Params& P, bool hostPlaying, double hostPpq, double hostBpm);

    // interfaz → audio: toques de los pads (t*1000 + vel*100 ; t>=10 audición de trozo: 10000+trozo)
    juce::AbstractFifo padFifo { 128 }; std::array<int, 128> padBuf {};
    void pushPad(int code) { int s1, z1, s2, z2; padFifo.prepareToWrite(1, s1, z1, s2, z2); if (z1 > 0) { padBuf[(size_t) s1] = code; padFifo.finishedWrite(1); } }
    std::atomic<SampleData*> smp { nullptr };
    // grabación al vuelo del canal 5: 0 libre, 1 esperando compás, 2 grabando, 3 lista para recoger
    std::atomic<int> recState { 0 }; std::atomic<bool> recRequest { false }, recCancel { false };
    juce::AudioBuffer<float> recBuf; std::atomic<int> recLen { 0 }; int recTarget = 0, recBarsTaken = 1;

    // audio → interfaz
    std::atomic<int> curIdx[NT]; std::atomic<int> trigCount[NT] {}; std::atomic<bool> playingNow { false }, patChanged { false };
    std::atomic<double> bpmNow { 120 }; std::atomic<float> gr { 0 }, outLvl { 0 }, lfoNow { 0 }; std::atomic<int> sPlayPos { -1 }, sSlice { -1 };
    std::atomic<long> globalStep { -1 };
    // patrón siguiente (Program Change): entra al empezar el compás, sin tocar sonido ni mutes
    emu::PatternQueue<KitData> nextPat;
    void applyPattern(const KitData& d);

private:
    Kit& kit; double fs = 48000; juce::Random rnd;
    std::array<Voice, NV> V; SVoice S;
    // secuenciador
    emu::ClockIn clockIn; double absClock = 0, intPos = 0; long nextT[NT] {}; long nextG = 0; bool wasRunning = false;
    struct Pending { double at; int t; float vel; int idx; bool used; }; std::array<Pending, NPEND> pend {}; int nPend = 0;
    void schedTrack(int t, long c, const Params& P, double stepLen, double at, bool running);
    void trig(int t, float vel, int idx, const Params& P, int forceSlice = -1);
    void startVoice(Voice& v, const Params& P, float vel);
    void startSample(const Params& P, float vel, int idx, int forceSlice);
    void control(Voice& v, const Params& P, const float* live);
    void controlS(const Params& P, const float* live);
    float tickVoice(Voice& v);
    void tickSample(float& L, float& R);
    // master
    DelayLine bbdL, bbdR; juce::IIRFilter bbdPre, bbdPostL, bbdPostR; float dCur = .3f, wowPh = 0, bwKey = -1; uint32_t hiss = 777;
    float lfoPh = 0, lfoVal = 0, lfoHeld = 0, lfoPrevPh = 0; double lfoSyncPos = 0;
    float cFast = 0, cSlow = 0, mDrvLp = 0; float vuEnv = 0;
    bool lofiOn = false; int vcfS = 0;
    float live[NT][NK] {}; void updateLive(const Params& P);
    void prepareVoiceTables();
};

} // namespace trn
