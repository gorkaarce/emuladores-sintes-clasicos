#include "Engine.h"
#include "Presets.h"

namespace perk {

static const float NaNf = std::numeric_limits<float>::quiet_NaN();
static const int ECHO_DIV[8] = { 1, 2, 3, 4, 6, 8, 12, 16 };
static const float FM_RATIO[11] = { .5f, 1, 1.41f, 1.5f, 2, 2.76f, 3, 3.5f, 4, 5.4f, 7 };
static const float METAL_R[6] = { 2, 3, 4.16f, 5.43f, 6.79f, 8.21f };
static constexpr float TWO_PI = juce::MathConstants<float>::twoPi;

Kit::Kit() {
    for (int t = 0; t < NT; ++t) {
        mach[t] = DEF_MACH[t]; shape[t] = 0; len[t] = 16; mute[t] = false;
        for (int p = 0; p < NP; ++p) P[t][p] = DEF_P[t][p];
        for (int s = 0; s < MAXLEN; ++s) { st[t][s] = 0; for (int p = 0; p < NP; ++p) lk[t][s][p] = NaNf; }
    }
}
void KitData::from(const Kit& k) {
    for (int t = 0; t < NT; ++t) { mach[t] = k.mach[t]; shape[t] = k.shape[t]; len[t] = k.len[t]; mute[t] = k.mute[t];
        for (int p = 0; p < NP; ++p) P[t][p] = k.P[t][p];
        for (int s = 0; s < MAXLEN; ++s) { st[t][s] = k.st[t][s]; for (int p = 0; p < NP; ++p) lk[t][s][p] = k.lk[t][s][p]; } }
}
void KitData::to(Kit& k) const {
    for (int t = 0; t < NT; ++t) { k.mach[t] = mach[t]; k.shape[t] = shape[t]; k.len[t] = len[t]; k.mute[t] = mute[t];
        for (int p = 0; p < NP; ++p) k.P[t][p] = P[t][p];
        for (int s = 0; s < MAXLEN; ++s) { k.st[t][s] = st[t][s]; for (int p = 0; p < NP; ++p) k.lk[t][s][p] = lk[t][s][p]; } }
}

// ---------- osciladores
static inline float polyBlep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}
static inline float sq(double ph, float dt) { const float t = (float) ph; float v = t < .5f ? 1.f : -1.f; v += polyBlep(t, dt); float t2 = t + .5f; if (t2 >= 1.f) t2 -= 1.f; v -= polyBlep(t2, dt); return v; }
static inline float saw(double ph, float dt) { const float t = (float) ph; return 2.f * t - 1.f - polyBlep(t, dt); }
static inline float tri(double ph) { return 1.f - 4.f * std::abs((float) ph - .5f) ; }
static inline float sine(double ph) { return std::sin(TWO_PI * (float) ph); }
static inline void adv(double& ph, float f, double fs) { ph += f / fs; ph -= std::floor(ph); }
// triángulo con la fase de la forma de Web Audio (empieza en 0 subiendo)
static inline float triW(double ph) { float t = (float) ph + .25f; if (t >= 1.f) t -= 1.f; return tri(t); }

void Engine::prepare(double sr, int maxBlock) {
    fs = sr; const float f = (float) fs;
    for (auto& v : V) v.on = false;
    for (auto& s : S) s = Strip {};
    for (int t = 0; t < NT; ++t) { std::array<float, NP> p; for (int i = 0; i < NP; ++i) p[(size_t) i] = kit.P[t][i]; applyStrip(t, p); S[(size_t) t].quiet = (int) (fs * 10); }
    eL.init((int) (fs * 4.1)); eR.init((int) (fs * 4.1)); dtS = dtT = (float) (fs * .25);
    comp.att = .01f; comp.rel = .15f; comp.prepare(f); lim.att = .002f; lim.rel = .1f; lim.prepare(f); lim.setParams(-2.f, 20.f);
    rev.prepare(fs); rev.clear();
    revIn.setSize(2, juce::jmax(64, maxBlock)); dry.setSize(2, juce::jmax(64, maxBlock));
    for (auto& p : pend) p.used = false;
    wasRunning = false; intPos = 0; nextIdx = 0; absClock = 0;
}

void Engine::setIR(float size, float gate) {
    gateOn = gate > .02f;
    if (gateOn) { rev.set(.35f, 2.5f, 20000.f); gateLen = (int) (fs * (.15 + (1.0 - gate) * .6)); }
    else rev.set(size, .94f * (.4f + size * 7.5f), 20000.f);
}

static float hashF(long n) { const double x = std::sin((double) n * 12.9898) * 43758.5453; return (float) ((x - std::floor(x)) * 2.0 - 1.0); }

std::array<float, NP> Engine::effective(int t, int step, long abs, bool jitter) {
    std::array<float, NP> p; for (int i = 0; i < NP; ++i) p[(size_t) i] = kit.P[t][i];
    if (step >= 0) for (int i = 0; i < NP; ++i) { const float l = kit.lk[t][step][i]; if (!isNone(l)) p[(size_t) i] = l; }
    if (jitter) { p[0] = cl01(p[0] + (rnd.nextFloat() - .5f) * .3f); p[1] = cl01(p[1] + (rnd.nextFloat() - .5f) * .3f); }
    if (p[23] > .01f) {
        const long per = juce::jmax(1L, (long) std::round(em(p[21], 64, 1))), a = juce::jmax(0L, abs); const float ph = (float) (a % per) / (float) per; const int sh = kit.shape[t];
        const float w = sh == 0 ? std::sin(ph * TWO_PI) : sh == 1 ? 1.f - 4.f * std::abs(ph - .5f) : sh == 2 ? (ph < .5f ? 1.f : -1.f) : hashF(a / per + t * 97);
        const int d = juce::jlimit(0, 20, (int) std::round(p[22] * 20)); p[(size_t) d] = cl01(p[(size_t) d] + w * p[23] * .5f);
    }
    return p;
}

void Engine::applyStrip(int t, const std::array<float, NP>& p) {
    auto& s = S[(size_t) t]; const float f = (float) fs;
    for (int i = 0; i < NP; ++i) s.P[i] = p[(size_t) i];
    s.amD = p[8] / 2.f; s.amF = em(p[9], .5f, 2000);
    s.eq.set(3, f, em(p[10], 40, 16000), 1.f, (p[11] - .5f) * 36.f);
    const float hf = em(p[12], 20, 16000); s.hp.set(1, f, hf, .7f); s.lp.set(0, f, juce::jmin(20000.f, hf * std::exp2(p[13] * 11.f)), .5f + p[14] * p[14] * 20.f);
    s.srrR = 1 + (int) std::round(p[15] * p[15] * 40.f);
    s.distK = (int) std::round(p[16] * 20.f); s.distN = std::tanh(1.f + (float) (s.distK * s.distK) * .3f);
    s.vol = p[17] * p[17] * 1.4f; const float x = ((p[18] - .5f) * 2.f + 1.f) * .5f;
    s.gL = std::cos(x * juce::MathConstants<float>::halfPi); s.gR = std::sin(x * juce::MathConstants<float>::halfPi);
    s.dS = p[19] * p[19]; s.rS = p[20] * p[20];
}

void Engine::startVoice(Voice& v, int t, int m, const std::array<float, NP>& pp, float vel) {
    const float f = (float) fs; const float* p = pp.data();
    v = Voice {}; v.on = true; v.track = t; v.m = m; v.vel = vel; for (int i = 0; i < 8; ++i) v.P[i] = p[i];
    if (m != FM && m != FB && p[7] > .03f) { const float q = std::round(p[7] * 20.f); v.satK = 1.f + q * q * .35f; v.satN = std::tanh(v.satK); v.sat = 1; }
    auto blip = [&](int i, float amp, float fq, float d) { v.blipOn[i] = true; v.blipE[i].set(amp + .0001f, .0001f, d, f); v.blipF[i].set(1, f, fq, .7f); };
    auto segs = [&](int i, float at, float from, float to, float len) { v.segAt[i] = (long) (at * f); v.segFrom[i] = from; v.segTo[i] = to; v.segLen[i] = len; };
    switch (m) {
        case BD: case TM: {
            const float r0 = m == BD ? 25.f : 60.f, r1 = m == BD ? 300.f : 800.f;
            const float f0 = em(p[0], r0, r1), dec = em(p[1], .03f, 2.2f), rd = em(p[3], .004f, .4f), k = 1.f + p[2] * p[2] * 10.f;
            v.env.set(vel, .001f, dec, f); v.fRamp.set(f0 * k, f0, rd, f); v.gainA = p[6] > .03f ? p[6] * .6f : 0.f;
            if (p[4] > .03f) blip(0, p[4] * vel * .9f, 1800, .015f);
            if (p[5] > .03f) { v.f1.set(0, f, f0 * 8.f, .7f); v.env2.set(p[5] * vel * .5f, .001f, dec * .5f, f); v.gainB = 1; }
            v.endAt = (long) ((dec + .05f) * f); break; }
        case SD: {
            const float fq = em(p[0], 90, 450), k = em(p[1], .35f, 3), bd = em(p[3], .02f, .35f) * k, nd = em(p[5], .03f, .45f) * k;
            v.env.set(p[2] * vel + .0001f, .0001f, bd, f); v.fRamp.set(fq * 1.4f, fq, .03f, f);
            v.f1.set(1, f, em(p[6], 300, 7000), .7f); v.f2.set(3, f, em(p[6], 1500, 9000), 1.f, 6.f); v.env2.set(p[4] * vel + .0001f, .0001f, nd, f);
            v.endAt = (long) ((juce::jmax(bd, nd) + .05f) * f); break; }
        case RS: {
            const float fq = em(p[0], 250, 2500), d = em(p[1], .006f, .2f);
            v.f1.set(2, f, fq * em(p[5], .7f, 1.8f), em(p[6], 1, 18)); v.env.set(vel * 2.f, .001f, d, f);
            v.fr[0] = fq; v.fr[1] = fq * em(p[2], 1.2f, 2.9f); v.gainA = p[2] * .4f;
            if (p[3] > .03f) blip(0, p[3] * vel * .6f, 3000, .004f);
            if (p[4] > .03f) blip(1, p[4] * vel * .4f, fq, d);
            v.endAt = (long) ((d + .05f) * f); break; }
        case CP: {
            const float fq = em(p[0], 600, 3500), tail = em(p[1], .05f, 1), sp = em(p[3], .004f, .025f); const int n = 2 + (int) std::round(p[2] * 4);
            v.f1.set(1, f, em(p[6], 100, 2500), .7f); v.f2.set(2, f, fq, em(p[5], .6f, 6));
            for (int i = 0; i < n; ++i) segs(i, (float) i * sp, vel * 1.6f, vel * .12f, sp * .9f);
            segs(n, (float) n * sp, vel * 1.6f * (.25f + p[4] * .75f), .001f, tail); v.gN = n + 1; v.env.hold(0);
            v.endAt = (long) (((float) n * sp + tail + .05f) * f); break; }
        case HC: case HO: case CY: {
            const float b = em(p[0], 30, 500), d = em(p[1], .012f, 2.5f), spr = em(p[5], .75f, 1.35f);
            for (int i = 0; i < 6; ++i) v.fr[i] = b * (1.f + (METAL_R[i] - 1.f) * spr);
            v.gainA = p[2] * .3f; v.gainB = p[4] > .03f ? p[4] * .9f : 0.f;
            v.f1.set(2, f, em(p[3], 2500, 12000), .8f); v.f2.set(1, f, em(p[6], 1500, 11000), .7f); v.env.set(vel, .001f, d, f);
            v.endAt = (long) ((d + .05f) * f); break; }
        case CB: {
            const float fq = em(p[0], 250, 1300), d = em(p[1], .04f, 1.2f);
            v.fr[0] = fq; v.fr[1] = fq * em(p[2], 1.25f, 1.8f);
            v.f1.set(2, f, fq * 1.5f, em(p[5], 1, 12)); v.f2.set(0, f, em(p[3], 1500, 14000), .7f); v.f3.set(1, f, em(p[6], 20, 3000), .7f);
            segs(0, 0, vel * 1.3f, vel * .4f + .001f, .02f); segs(1, .02f, vel * .4f + .001f, .001f, juce::jmax(.005f, d - .02f)); v.gN = 2; v.env.hold(0);
            if (p[4] > .03f) blip(0, p[4] * vel * .4f, 2500, .006f);
            v.endAt = (long) ((d + .05f) * f); break; }
        case FM: case FB: {
            const float fq = em(p[0], 30, 2000), R2 = FM_RATIO[juce::jlimit(0, 10, (int) (p[2] * 10.99f))], d = em(p[1], .02f, 3), id = em(p[4], .005f, 1.5f);
            const float rp = 1.f + p[6] * p[6] * 8.f, rd = em(p[7], .003f, .3f);
            v.fRamp.set(fq * rp, fq, rd, f); v.fRamp2.set(fq * R2 * rp, fq * R2, rd, f);
            v.dev.set(fq * R2 * p[3] * p[3] * 14.f + .001f, fq * .01f + .001f, id, f);
            if (p[5] > .03f) { v.dev2.set(fq * R2 * p[5] * 8.f + .001f, fq * .01f + .001f, id, f); v.fr[2] = fq * R2 * 2.13f; v.gainB = 1; }
            v.env.set(vel, .001f, d, f); v.endAt = (long) ((d + .05f) * f); break; }
        case NS: {
            const float fq = em(p[0], 60, 16000), d = em(p[1], .01f, 3), a = em(p[2], .001f, .4f);
            v.gW = p[3] < .33f ? 0 : p[3] < .66f ? 2 : 1; v.gainA = em(p[4], .3f, 25);
            v.fRamp.set(juce::jmin(20000.f, fq * (1.f + p[5] * p[5] * 8.f)), fq, em(p[6], .005f, 1), f);
            segs(0, 0, .0001f, vel, a); segs(1, a, vel, .001f, d); v.gN = 2; v.env.hold(0);
            v.f1.set(v.gW, f, v.fRamp.v, v.gainA); v.endAt = (long) ((a + d + .05f) * f); break; }
        case GL: default: {
            const int n = 1 + (int) std::round(p[2] * 7); const float dur = em(p[1], .02f, .7f), sl = dur / (float) n;
            v.gW = juce::jlimit(0, 3, (int) (p[6] * 3.99f)); v.f1.set(1, f, em(p[0], 200, 8000), 1.f); int k = 0;
            for (int i = 0; i < n; ++i) { if (rnd.nextFloat() < .15f) continue;
                v.gStart[k] = (long) ((float) i * sl * f); v.gLen[k] = (long) (sl * em(p[5], .15f, 1) * f); v.gNoise[k] = rnd.nextFloat() < p[4];
                v.gF[k] = em(p[0], 60, 4000) * std::exp2((rnd.nextFloat() * 2.f - 1.f) * p[3] * 3.f); ++k; }
            v.gN = k; v.seg = 0; v.env.hold(0); v.endAt = (long) ((dur + .05f) * f); break; }
    }
}

float Engine::tickVoice(Voice& v) {
    const float f = (float) fs; float y = 0;
    // segmentos de envolvente programados
    if (v.m == CP || v.m == CB || v.m == NS) while (v.seg < v.gN && v.age >= v.segAt[v.seg]) { v.env.set(v.segFrom[v.seg], v.segTo[v.seg], v.segLen[v.seg], f); ++v.seg; }
    switch (v.m) {
        case BD: case TM: {
            const float fr = v.fRamp.tick(); float o = sine(v.ph[0]); adv(v.ph[0], fr, fs);
            if (v.gainA > 0) { o += v.gainA * triW(v.ph[1]); adv(v.ph[1], fr * 2.f, fs); }
            y = o * v.env.tick(); if (v.gainB > 0) y += v.f1.tick(noise()) * v.env2.tick(); break; }
        case SD: {
            const float fr = v.fRamp.tick(); const float body = (triW(v.ph[0]) + .5f * triW(v.ph[1])) * v.env.tick();
            adv(v.ph[0], fr, fs); adv(v.ph[1], fr * 1.62f, fs);
            y = body + v.f2.tick(v.f1.tick(noise())) * v.env2.tick(); break; }
        case RS: {
            const float x = triW(v.ph[0]) + v.gainA * sq(v.ph[1], v.fr[1] / f); adv(v.ph[0], v.fr[0], fs); adv(v.ph[1], v.fr[1], fs);
            y = v.f1.tick(x) * v.env.tick(); break; }
        case CP: y = v.f2.tick(v.f1.tick(noise())) * v.env.tick(); break;
        case HC: case HO: case CY: {
            float s = 0; for (int i = 0; i < 6; ++i) { s += sq(v.ph[i], v.fr[i] / f); adv(v.ph[i], v.fr[i], fs); }
            s = s * v.gainA + (v.gainB > 0 ? noise() * v.gainB : 0.f);
            y = v.f2.tick(v.f1.tick(s)) * v.env.tick(); break; }
        case CB: {
            const float x = (sq(v.ph[0], v.fr[0] / f) + sq(v.ph[1], v.fr[1] / f)) * .5f; adv(v.ph[0], v.fr[0], fs); adv(v.ph[1], v.fr[1], fs);
            y = v.f3.tick(v.f2.tick(v.f1.tick(x))) * v.env.tick(); break; }
        case FM: case FB: {
            float m2 = 0; if (v.gainB > 0) { m2 = sine(v.ph[2]) * v.dev2.tick(); adv(v.ph[2], v.fr[2], fs); }
            const float mo = sine(v.ph[1]); v.ph[1] += (v.fRamp2.tick() + m2) / fs; v.ph[1] -= std::floor(v.ph[1]);
            y = sine(v.ph[0]) * v.env.tick(); v.ph[0] += (v.fRamp.tick() + mo * v.dev.tick()) / fs; v.ph[0] -= std::floor(v.ph[0]); break; }
        case NS: {
            const float fr = v.fRamp.tick(); if ((v.age & 15) == 0) { const float z1 = v.f1.z1, z2 = v.f1.z2; v.f1.set(v.gW, f, fr, v.gainA); v.f1.z1 = z1; v.f1.z2 = z2; }
            y = v.f1.tick(noise()) * v.env.tick(); break; }
        case GL: default: {
            if (v.seg < v.gN && v.age >= v.gStart[v.seg]) { v.env.set(v.vel * .8f, .001f, (float) v.gLen[v.seg] / f, f); v.gW2 = v.seg; v.ph[0] = 0; ++v.seg; }
            const int c = v.gW2;
            if (c >= 0 && c < v.gN && v.age < v.gStart[c] + v.gLen[c] + (long) (.01f * f)) {
                float x; if (v.gNoise[c]) x = v.f1.tick(noise());
                else { const float dt = v.gF[c] / f; x = v.gW == 0 ? sq(v.ph[0], dt) : v.gW == 1 ? saw(v.ph[0], dt) : v.gW == 2 ? triW(v.ph[0]) : sine(v.ph[0]); adv(v.ph[0], v.gF[c], fs); }
                y = x * v.env.tick();
            }
            break; }
    }
    for (int i = 0; i < 2; ++i) if (v.blipOn[i]) y += v.blipF[i].tick(noise()) * v.blipE[i].tick();
    if (v.sat > 0) y = std::tanh(v.satK * juce::jlimit(-1.f, 1.f, y)) / v.satN;
    if (v.choke) { v.fade *= std::exp(-1.f / (.004f * f)); if (v.fade < 1e-4f) v.on = false; y *= v.fade; }
    if (++v.age >= v.endAt) v.on = false;
    return y;
}

void Engine::trig(int t, float vel, int step, long abs, const Params& P) {
    const bool jit = step >= 0 && P.rlk > 0 && rnd.nextFloat() < P.rlk * .5f;
    const auto p = effective(t, step, abs, jit); applyStrip(t, p);
    const int m = kit.mach[t];
    if (m == HC || m == HO) for (auto& v : V) if (v.on && (v.m == HC || v.m == HO)) v.choke = true;
    Voice* slot = nullptr; long oldest = -1;
    for (auto& v : V) { if (!v.on) { slot = &v; break; } if (v.age > oldest) { oldest = v.age; slot = &v; } }
    startVoice(*slot, t, m, p, vel); S[(size_t) t].quiet = 0; trigCount[t]++;
}

void Engine::applyPattern(const KitData& d) {
    for (int t = 0; t < NT; ++t) { kit.len[t] = d.len[t];
        for (int s = 0; s < MAXLEN; ++s) { kit.st[t][s] = d.st[t][s]; for (int p = 0; p < NP; ++p) kit.lk[t][s][p] = d.lk[t][s][p]; } }
    patChanged = true;
}

void Engine::schedStep(long a, const Params& P, double sd, double at) {
    const double T = at + ((a & 1) ? P.swing * .5 * sd : 0.0);
    for (int t = 0; t < NT; ++t) {
        if (kit.mute[t]) continue; const int L = juce::jmax(1, kit.len[t].load()); const int idx = (int) (a % L); const int st = kit.st[t][idx];
        if (!st || rnd.nextFloat() > P.prob) continue;
        const float vel = st == 2 ? .7f + .6f * P.acc : .7f - .25f * P.acc;
        auto q = [&](double when, float vl) { for (auto& p : pend) if (!p.used) { p = { when, t, vl, idx, a, true }; return; } };
        if (P.rat > 0 && rnd.nextFloat() < P.rat * .45f) { const int n = 2 + rnd.nextInt(3); for (int r = 0; r < n; ++r) q(T + r * sd / n, vel * (1.f - (float) r * .15f)); }
        else q(T, vel);
    }
    curAbs = a;
    if ((a + 1) % 16 == 0 && P.mut > 0 && rnd.nextFloat() < P.mut) mutate(.5f, rnd);
}

void Engine::mutate(float str, juce::Random& r) {
    for (int t = 0; t < NT; ++t) {
        const int L = kit.len[t]; bool any = false; for (int i = 0; i < L; ++i) if (kit.st[t][i]) { any = true; break; } if (!any) continue;
        const bool bass = kit.mach[t] == FB;
        for (int i = 0; i < L; ++i) {
            if (kit.st[t][i]) { const float x = r.nextFloat();
                if (x < .1f * str) { const int j = (i + (r.nextBool() ? -1 : 1) + L) % L;
                    if (!kit.st[t][j]) { kit.st[t][j] = kit.st[t][i].load(); kit.st[t][i] = 0; for (int p = 0; p < NP; ++p) { kit.lk[t][j][p] = kit.lk[t][i][p].load(); kit.lk[t][i][p] = NaNf; } } }
                else if (x < .15f * str) kit.st[t][i] = kit.st[t][i] == 2 ? 1 : 2;
                else if (x < .18f * str) { kit.st[t][i] = 0; kit.clearLocks(t, i); }
                else if (!isNone(kit.lk[t][i][0]) && x < .3f * str && !bass) kit.lk[t][i][0] = cl01(kit.lk[t][i][0] + (r.nextFloat() - .5f) * .2f); }
            else if (r.nextFloat() < .03f * str) kit.st[t][i] = 1;
        }
    }
    patChanged = true;
}

void Engine::process(juce::AudioBuffer<float>& out, juce::MidiBuffer& midi, const Params& P, bool hostPlaying, double hostPpq, double hostBpm) {
    const int N = out.getNumSamples(); const float f = (float) fs;
    if (revIn.getNumSamples() < N) { revIn.setSize(2, N, false, false, true); dry.setSize(2, N, false, false, true); }
    revIn.clear(); dry.clear();
    const bool useHost = P.syncMode == 1, useMidi = P.syncMode == 2;
    bool running = useMidi ? (clockIn.running && clockIn.ticks >= 0) : (useHost ? hostPlaying : P.run);
    const double bpm = useMidi ? clockIn.bpm : (useHost ? (hostBpm > 0 ? hostBpm : 120.0) : (double) P.bpm);
    bpmNow = bpm; const double sd = 60.0 / bpm / 4.0 * fs, inc = useMidi ? 0.0 : 1.0 / sd;
    double pos = useMidi ? clockIn.beats(absClock) * 4.0 : (useHost ? hostPpq * 4.0 : intPos);
    if (!useMidi) {
        if (running && !wasRunning) { if (useHost) nextIdx = (long) std::ceil(pos - 1e-6); else { intPos = pos = 0; nextIdx = 0; } }
        if (!running && wasRunning) { curAbs = -1; for (auto& p : pend) p.used = false; }
        if (running && useHost && (pos < (double) nextIdx - 2.0 || pos > (double) nextIdx + 2.0)) nextIdx = (long) std::ceil(pos - 1e-6);
        wasRunning = running;
    }
    // master: objetivos
    const float* m = P.mas;
    dtT = (float) juce::jmin(3.9, ECHO_DIV[juce::jlimit(0, 7, (int) (m[0] * 7.99f))] * sd / fs) * f;
    const float efb = m[1] * .9f, eOut = m[3] * m[3] * 1.4f, rOut = m[7] * m[7] * 1.6f, dtC = 1.f - std::exp(-1.f / (.03f * f));
    eLp.set(0, f, em(m[2], 500, 12000), .7f); eLp2.set(0, f, em(m[2], 500, 12000), .7f);
    for (auto& r : rTone) r.set(0, f, em(m[6], 1500, 16000), .5f);
    comp.setParams(-P.comp * 30.f, 1.f + P.comp * 7.f);
    if (!running) nextPat.pop([this](const KitData& d) { applyPattern(d); });
    // pads de la interfaz
    { int s1, z1, s2, z2; padFifo.prepareToRead(padFifo.getNumReady(), s1, z1, s2, z2);
      auto hit = [&](int code) { const int t = code / 1000; const float vel = (float) (code % 1000) / 100.f;
          if (t >= 0 && t < NT) { trig(t, vel, -1, juce::jmax(0L, curAbs.load()), P);
              if (P.rec && running) { const double fr = pos - std::floor(pos); const long a = (long) std::floor(pos) + (fr > .5 ? 1 : 0); const int L = kit.len[t]; kit.st[t][(int) (a % L)] = vel > 1.f ? 2 : 1; patChanged = true; } } };
      for (int i = 0; i < z1; ++i) hit(padBuf[(size_t) (s1 + i)]); for (int i = 0; i < z2; ++i) hit(padBuf[(size_t) (s2 + i)]); padFifo.finishedRead(z1 + z2); }

    auto mit = midi.cbegin(); const auto mend = midi.cend();
    auto* dL = dry.getWritePointer(0); auto* dR = dry.getWritePointer(1); auto* rL = revIn.getWritePointer(0); auto* rR = revIn.getWritePointer(1);
    int nPend = 0; for (auto& p : pend) if (p.used) ++nPend;

    for (int n = 0; n < N; ++n) {
        const double now = absClock + n;
        while (mit != mend && (*mit).samplePosition <= n) {
            const auto msg = (*mit).getMessage(); ++mit;
            if (clockIn.handle(msg, now, fs)) { if (useMidi && clockIn.started) { clockIn.started = false; nextIdx = 0; } continue; }
            if (msg.isNoteOn()) { const int t = msg.getNoteNumber() - P.midiBase; if (t >= 0 && t < NT) { lastMidiNote = msg.getNoteNumber();
                    const float vel = .35f + .75f * (float) msg.getVelocity() / 127.f; trig(t, vel, -1, juce::jmax(0L, curAbs.load()), P);
                    if (P.rec && running) { const double fr = pos - std::floor(pos); const long a = (long) std::floor(pos) + (fr > .5 ? 1 : 0); kit.st[t][(int) (a % kit.len[t])] = msg.getVelocity() >= 110 ? 2 : 1; patChanged = true; } } }
        }
        if (useMidi) {
            const bool r = clockIn.running && clockIn.ticks >= 0;
            if (!r && wasRunning) { curAbs = -1; for (auto& p : pend) p.used = false; nPend = 0; }
            running = wasRunning = r; if (r) pos = clockIn.beats(now) * 4.0;
        }
        if (running) {
            while (pos >= (double) nextIdx) { if (nextIdx % 16 == 0) nextPat.pop([this](const KitData& d) { applyPattern(d); });
                schedStep(nextIdx, P, sd, now); ++nextIdx; nPend = 1; }
            pos += inc;
        }
        if (nPend > 0) { nPend = 0; for (auto& p : pend) if (p.used) { if (p.at <= now) { p.used = false; trig(p.t, p.vel, p.step, p.abs, P); } else ++nPend; } }
        // voces
        for (auto& a : tAcc) a = 0;
        for (auto& v : V) if (v.on) tAcc[(size_t) v.track] += tickVoice(v);
        // pistas
        float L = 0, R = 0, eIn = 0;
        for (int t = 0; t < NT; ++t) {
            auto& s = S[(size_t) t]; s.amPh += s.amF / fs; if (s.amPh >= 1) s.amPh -= std::floor(s.amPh);
            const float x0 = tAcc[(size_t) t]; if (x0 != 0.f) s.quiet = 0; else if (s.quiet > (int) (fs * 3)) continue; else ++s.quiet;
            float x = x0 * (1.f - s.amD + s.amD * std::sin(TWO_PI * (float) s.amPh));
            x = s.lp.tick(s.hp.tick(s.eq.tick(x)));
            if (s.srrR > 1) { if (s.srrC % s.srrR == 0) s.srrH = x; x = s.srrH; s.srrC = (s.srrC + 1) % 3600; }
            if (s.distK > 0) x = std::tanh((1.f + (float) (s.distK * s.distK) * .3f) * juce::jlimit(-1.f, 1.f, x)) / s.distN;
            x *= s.vol; const float l = x * s.gL, r = x * s.gR;
            L += l; R += r; eIn += .5f * (l + r) * s.dS; rL[n] += l * s.rS; rR[n] += r * s.rS;
        }
        // eco ping-pong
        dtS += (dtT - dtS) * dtC;
        const float a1 = eL.read(dtS), a2 = eR.read(dtS);
        eL.push(eIn + eLp2.tick(a2) * efb); eR.push(eLp.tick(a1) * efb);
        dL[n] = L + a1 * eOut; dR[n] = R + a2 * eOut;
    }
    while (mit != mend) ++mit;
    if (!useHost && !useMidi) intPos = pos;
    absClock += N; playingNow = running;
    // reverb
    auto* oL = out.getWritePointer(0); auto* oR = out.getNumChannels() > 1 ? out.getWritePointer(1) : nullptr;
    const float mv = P.vol * P.vol * 1.3f, gRel = std::exp(-1.f / (.03f * f)), gA = 1.f - std::exp(-1.f / (.001f * f)), gR = 1.f - std::exp(-1.f / (.008f * f));
    for (int n = 0; n < N; ++n) {
        float wl, wr; rev.tick(rL[n], rR[n], wl, wr);
        if (gateOn) { const float lv = juce::jmax(std::abs(rL[n]), std::abs(rR[n])); gateEnv = juce::jmax(lv, gateEnv * gRel);
            if (gateEnv > .003f) gateHold = gateLen; else if (gateHold > 0) --gateHold;
            gateG += ((gateHold > 0 ? 1.f : 0.f) - gateG) * (gateHold > 0 ? gA : gR); wl *= gateG; wr *= gateG; }
        float L = dL[n] + rTone[0].tick(wl * .34f) * rOut, R = dR[n] + rTone[1].tick(wr * .34f) * rOut;
        const float g1 = comp.gain(juce::jmax(std::abs(L), std::abs(R))); L *= g1 * mv; R *= g1 * mv;
        const float g2 = lim.gain(juce::jmax(std::abs(L), std::abs(R))); L *= g2; R *= g2;
        auto soft = [](float x) { const float a = std::abs(x); return a <= .85f ? x : std::copysign(.85f + .15f * std::tanh((a - .85f) / .15f), x); };
        L = soft(L); R = soft(R);
        if (!std::isfinite(L) || !std::isfinite(R)) { L = R = 0; eL.clear(); eR.clear(); rev.clear(); for (auto& s : S) { s.eq.reset(); s.hp.reset(); s.lp.reset(); } for (auto& v : V) v.on = false; }
        oL[n] = L; if (oR) oR[n] = R;
        if ((n & 1) == 0) { int s1, z1, s2, z2; scopeFifo.prepareToWrite(1, s1, z1, s2, z2); if (z1 > 0) { scopeBuf[(size_t) s1] = (L + R) * .5f; scopeFifo.finishedWrite(1); } }
    }
}

} // namespace perk
