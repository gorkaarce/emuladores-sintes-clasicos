#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <vector>
#include "../../common/MidiClock.h"

namespace acida {

inline float em(float n, float a, float b) { return a * std::pow(b / a, n); }

// Paso del secuenciador empaquetado en 16 bits: tipo(2) nota(4) arriba abajo acento slide
enum StepType { REST = 0, NOTE = 1, TIE = 2 };
struct Step {
    int t = REST, n = 0; bool u = false, d = false, a = false, s = false;
    uint16_t pack() const { return (uint16_t) (t | (n << 2) | (u << 6) | (d << 7) | (a << 8) | (s << 9)); }
    static Step unpack(uint16_t v) { Step x; x.t = v & 3; x.n = (v >> 2) & 15; x.u = (v >> 6) & 1; x.d = (v >> 7) & 1; x.a = (v >> 8) & 1; x.s = (v >> 9) & 1; return x; }
};
struct Pattern { std::atomic<uint16_t> st[16]; std::atomic<int> len { 16 }; };

static const int SCALES[6][12] = { {0,2,3,5,7,8,10,-1}, {0,1,3,5,7,8,10,-1}, {0,2,3,5,7,9,10,-1}, {0,3,5,7,10,-1}, {0,3,5,6,7,10,-1}, {0,1,2,3,4,5,6,7,8,9,10,11} };
inline int scaleLen(int s) { int L = 0; while (L < 12 && SCALES[s][L] >= 0) ++L; return L; }

struct Params {
    float tune, cut, res, env, dec, acc, vol; int wave;
    float bpm, swing, evo; int scale, transpose, syncMode; bool run;
    bool dOn, eOn; float drive, tone, dlev, etime, efb, emix, inGain; int midiMode;
};

struct DelayLine {
    std::vector<float> b; int w = 0;
    void init(int n) { b.assign((size_t) juce::jmax(4, n), 0.f); w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); }
    inline void push(float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    inline float read(float d) const {
        const int n = (int) b.size(); d = juce::jlimit(1.f, (float) n - 2.f, d);
        float rp = (float) w - d; while (rp < 0) rp += (float) n;
        const int i0 = (int) rp; const float f = rp - (float) i0; const int i1 = (i0 + 1) % n;
        return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f;
    }
};
struct LP2 { // paso bajo RBJ
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set(float fs, float f, float q = .707f) {
        f = juce::jlimit(10.f, fs * .45f, f); const float w = juce::MathConstants<float>::twoPi * f / fs, c = std::cos(w), al = std::sin(w) / (2 * q), a0 = 1 + al;
        b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0; }
    inline float tick(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
};
struct Smooth { float v = 0, t = 0, c = .001f; void setTau(float fs, float tau) { c = 1.f - std::exp(-1.f / (tau * fs)); } inline float tick() { v += (t - v) * c; return v; } };

class Engine {
public:
    Engine();
    void prepare(double sr, int maxBlock);
    void process(juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>* in, juce::MidiBuffer& midi, const Params& P,
                 bool hostPlaying, double hostPpq, double hostBpm);
    // estado compartido con la interfaz
    Pattern pats[8];
    std::atomic<int> slot { 0 }, pending { -1 }, uiStep { -1 };
    std::atomic<int> previewNote { -1 };         // nota de prueba al escribir desde la interfaz
    std::atomic<bool> patChanged { false };
    std::atomic<double> bpmNow { 125 };
    std::atomic<bool> playingNow { false };
    std::atomic<int> transposeLive { 0 };
    std::atomic<float> inLevel { 0 };
    juce::AbstractFifo scopeFifo { 4096 }; std::vector<float> scopeBuf = std::vector<float>(4096);
    void evolve(const Params& P);
    static void mutate(Pattern& p, int scale, juce::Random& r);
    static void generate(Pattern& p, int scale, float dens, float chaos, juce::Random& r);

private:
    double fs = 48000;
    // voz TB
    double ph = 0; float lf = std::log(65.4f), lt = std::log(65.4f); bool gate = false;
    float amp = 0, vl = 0, meg = 0, megC = .999f, ae = 0, sw = 0, af = 0, s4[4] {}, hp = 0, y = 0, dx = 0, dy = 0;
    void noteOn(int note, bool acc, bool leg, const Params& P);
    void noteOff() { gate = false; }
    // secuenciador
    emu::ClockIn clockIn; double absClock = 0;
    double intPos = 0; long nextIdx = 0; bool wasRunning = false, prevSlide = false; long offAt = -1; long sampleClock = 0;
    void playStep(long absIdx, const Params& P, double stepSamples);
    // en directo
    std::vector<int> held; int previewOffAt = -1;
    // pedales
    Smooth smDry, smWet, smSend, smEWet, smEfb, smDt, smVol, smInG; LP2 dTone, eF1, eF2, inHp;
    DelayLine eL, eR; float envF = 0;
    juce::Random rnd;
};

} // namespace acida
