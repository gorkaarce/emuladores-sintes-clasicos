#pragma once
#include <JuceHeader.h>
#include <vector>

namespace cinta {

inline float em(float n, float a, float b) { return a * std::pow(b / a, n); }
constexpr float TWO_PI = juce::MathConstants<float>::twoPi;

struct Biquad { // RBJ, forma transpuesta II
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set(int type, float fs, float f, float q) {
        f = juce::jlimit(5.f, fs * 0.49f, f); q = juce::jmax(0.05f, q);
        const float w = TWO_PI * f / fs, c = std::cos(w), s = std::sin(w), al = s / (2.f * q);
        float B0, B1, B2; const float A0 = 1 + al, A1 = -2 * c, A2 = 1 - al;
        if (type == 0) { B0 = (1 - c) / 2; B1 = 1 - c; B2 = (1 - c) / 2; }          // paso bajo
        else if (type == 1) { B0 = (1 + c) / 2; B1 = -(1 + c); B2 = (1 + c) / 2; }  // paso alto
        else { B0 = 1 - al; B1 = -2 * c; B2 = 1 + al; }                             // paso todo
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    inline float tick(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
};

struct DelayLine {
    std::vector<float> b; int w = 0;
    void init(int n) { b.assign((size_t) juce::jmax(8, n), 0.f); w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); }
    inline void push(float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    inline float read(float d) const {
        const int n = (int) b.size(); d = juce::jlimit(1.f, (float) n - 3.f, d);
        float rp = (float) w - d; if (rp < 0) rp += (float) n;
        const int i0 = (int) rp; const float f = rp - (float) i0; const int i1 = (i0 + 1 >= n) ? 0 : i0 + 1;
        return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f;
    }
};

// Reverb algorítmica: 8 líneas realimentadas con matriz de Hadamard
struct FDN {
    DelayLine line[8]; DelayLine ap[4]; float lp[8] {}; float apG = .6f; double fs = 48000;
    static constexpr float BASE[8] = { .0297f, .0371f, .0411f, .0437f, .0533f, .0599f, .0677f, .0733f };
    static constexpr float APL[4] = { .0047f, .0036f, .0127f, .0093f };
    float scale = 1, gain[8] {}, damp = .5f; double modPh = 0;
    void prepare(double sr) { fs = sr; for (auto& l : line) l.init((int) (sr * .25)); for (auto& a : ap) a.init((int) (sr * .02)); }
    void clear() { for (auto& l : line) l.clear(); for (auto& a : ap) a.clear(); for (auto& z : lp) z = 0; }
    void set(float sizeNorm, float t60, float dampHz) {
        scale = .5f + sizeNorm * 2.f;
        for (int i = 0; i < 8; ++i) gain[i] = std::pow(10.f, -3.f * BASE[i] * scale / t60);
        damp = 1.f - std::exp(-TWO_PI * dampHz / (float) fs);
    }
    inline void tick(float inL, float inR, float& outL, float& outR) {
        float x = (inL + inR) * .5f;
        for (int i = 0; i < 4; ++i) { const float d = ap[i].read(APL[i] * (float) fs); const float v = x + apG * d; ap[i].push(v); x = d - apG * v; }
        modPh += .3 / fs; if (modPh >= 1) modPh -= 1; const float md = std::sin(TWO_PI * (float) modPh) * .0008f * (float) fs;
        float y[8];
        for (int i = 0; i < 8; ++i) { const float len = BASE[i] * scale * (float) fs + (i & 1 ? md : -md);
            const float v = line[i].read(len); lp[i] += (v - lp[i]) * damp; y[i] = lp[i] * gain[i]; }
        float a[8]; for (int i = 0; i < 8; ++i) a[i] = y[i];
        for (int h = 1; h < 8; h <<= 1) for (int i = 0; i < 8; i += h * 2) for (int j = i; j < i + h; ++j) { const float u = a[j], v = a[j + h]; a[j] = u + v; a[j + h] = u - v; }
        for (int i = 0; i < 8; ++i) line[i].push(a[i] * 0.35355339f + (i & 1 ? inR : inL) * .5f + x * .3f);
        outL = (y[0] + y[2] + y[4] + y[6]) * .5f; outR = (y[1] + y[3] + y[5] + y[7]) * .5f;
    }
};

} // namespace cinta
