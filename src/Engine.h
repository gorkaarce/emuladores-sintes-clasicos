#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>
#include "Params.h"

namespace lira {

inline float em(float n, float a, float b) { return a * std::pow(b / a, n); }
inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

// Biquad RBJ en forma transpuesta II
struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set(int type, float fs, float f, float q) {
        f = juce::jlimit(5.f, fs * 0.49f, f); q = juce::jmax(0.05f, q);
        const float w = juce::MathConstants<float>::twoPi * f / fs, c = std::cos(w), s = std::sin(w), al = s / (2.f * q);
        float B0, B1, B2, A0 = 1 + al, A1 = -2 * c, A2 = 1 - al;
        if (type == 0) { B0 = (1 - c) / 2; B1 = 1 - c; B2 = (1 - c) / 2; }          // paso bajo
        else if (type == 1) { B0 = (1 + c) / 2; B1 = -(1 + c); B2 = (1 + c) / 2; }  // paso alto
        else { B0 = 1 - al; B1 = -2 * c; B2 = 1 + al; }                             // paso todo
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    inline float tick(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
};

struct OnePoleLP { // filtro de un polo para el lazo de realimentación
    float a = 1, z = 0;
    void set(float fs, float f) { a = 1.f - std::exp(-juce::MathConstants<float>::twoPi * f / fs); }
    inline float tick(float x) { z += (x - z) * a; return z; }
};

struct Smooth { // equivalente a setTargetAtTime
    float v = 0, t = 0, c = 0.001f;
    void setTau(float fs, float tau) { c = tau <= 0 ? 1.f : 1.f - std::exp(-1.f / (tau * fs)); }
    inline float tick() { v += (t - v) * c; return v; }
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

struct Snapshot { float f[NUM_F]; int s[NUM_S]; bool chOn, phOn, fzOn, eOn, rvOn, run; };

struct Voice {
    double ph = 0; float freq = 110, target = 110, lastParam = -1, glideC = 1;
    float amp = 0, out = 0, k = 1, kInv = 1; int held = 0, seqLeft = 0; double dph = 0, dHz = 0.05;
};

class Engine {
public:
    void prepare(double sampleRate, int maxBlock);
    void process(juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>* in, juce::MidiBuffer& midi,
                 const Snapshot& P, bool hostPlaying, double hostPpq, double hostBpm);
    void setIR(float sizeNorm);
    // estado compartido con la interfaz
    std::atomic<uint8_t> grid[8][16];
    std::atomic<int> pads[8];          // pulsaciones desde la interfaz
    std::atomic<int> uiStep { -1 };
    std::atomic<int> lit[8];
    std::atomic<bool> gridChanged { false };
    juce::AbstractFifo scopeFifo { 4096 }; std::vector<float> scopeBuf = std::vector<float>(4096);
    std::atomic<float> inLevel { 0 };
    void resetSeq() { intPos = 0; lastIdx = -1; }

private:
    double fs = 48000; int blk = 512;
    std::array<Voice, 8> V;
    float pairOut[4] {}, prevTap = 0;
    double lfoPhA = 0, lfoPhB = 0, vibPh = 0, chPh = 0, phPh = 0, wowPh = 0, fltPh = 0;
    Smooth smTune[8], smSharp[4], smLfoAmt[4], smFmAmt[4], smVib, smDrift, smWidth, smDmA, smDmB, smDt1, smDt2, smFb, smDry, smWet,
           smPre, smPost, smVol, smPT1, smPT2, smPfb, smPWet, smWow, smChWet, smPhWet, smPhDry, smFzRec, smFzFb, smFzOut, smFzLen,
           smRWet, smRk, smInG, smInP, smInL, smSrcL[4], smSrcF[4], smSrcP[4], smSdL, smSdS;
    Biquad br[2], lp1[2], lp2[2], hp1[2], hp2[2], tone[2], aps[2][6], rLp[2], inHp;
    OnePoleLP fbLp[2];
    DelayLine d1, d2, pL, pR, chL, chR, fzL, fzR;
    juce::dsp::Convolution conv { juce::dsp::Convolution::NonUniform { 512 } };
    juce::AudioBuffer<float> work, revBuf;
    bool first = true; float curIrSize = -1; int sustain = 0, rr = 0; float bendCents = 0;
    // secuenciador
    double intPos = 0; long lastIdx = -1; bool wasRunning = false; juce::Random rnd;
    int noteVoice[128]; bool susp[128]; int padState[8] {}; float envF = 0;
    void pressVoice(int v, bool on);
    void playStep(int s, const Snapshot& P, double stepSamples);
    void evolve(const Snapshot& P);
    void handleMidi(const juce::MidiMessage& m, const Snapshot& P);
    float degMidi(int d, const Snapshot& P) const;
};

} // namespace lira
