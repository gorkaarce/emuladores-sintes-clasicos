#include "Engine.h"
#include <mutex>

namespace trn {

// ---------------- tablas
static float SINT[4097];
static float WT[3][8][2049];
static float HATF[3][24], HATA[3][24], HATD[3][24];
static const float M808[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.f, 800.f };

static void buildTables() {
    for (int i = 0; i <= 4096; ++i) SINT[i] = (float) std::sin(TWO_PI * (double) i / 4096.0);
    juce::Random r(1977);
    for (int t = 0; t < 3; ++t) for (int f = 0; f < 8; ++f) {
        float amp[48] {}; const float x = (float) f / 7.f;
        for (int h = 1; h <= 48; ++h) {
            if (t == 0) amp[h - 1] = h == 1 ? 1.f : x * x / (float) h * (h <= 24 ? 1.f : .4f);                          // seno → diente de sierra
            else if (t == 1) { const float c = 2.f + x * 18.f, w = 2.5f + x * 2.f; amp[h - 1] = (h == 1 ? .6f : 0.f) + std::exp(-((float) h - c) * ((float) h - c) / (2 * w * w)); } // formante que barre
            else { amp[h - 1] = h == 1 ? 1.f : ((h % 2 == 1 || f > 3) && r.nextFloat() < .35f + x * .4f ? (.25f + r.nextFloat() * .75f) / std::sqrt((float) h) : 0.f); } // espectros "digitales"
        }
        float mx = 0;
        for (int i = 0; i < 2048; ++i) { double s = 0; for (int h = 1; h <= 48; ++h) if (amp[h - 1] != 0.f) s += amp[h - 1] * std::sin(TWO_PI * (double) h * i / 2048.0 + (t == 2 ? h * .7 : 0.0)); WT[t][f][i] = (float) s; mx = juce::jmax(mx, std::abs((float) s)); }
        for (int i = 0; i < 2048; ++i) WT[t][f][i] /= juce::jmax(1e-6f, mx); WT[t][f][2048] = WT[t][f][0];
    }
    // parciales de platillo (modos inarmónicos) para cerrado, abierto y ride
    for (int m = 0; m < 3; ++m) for (int i = 0; i < 24; ++i) {
        const float lo = m == 0 ? 6200.f : (m == 1 ? 4300.f : 2600.f), hi = m == 2 ? 12500.f : 15500.f;
        HATF[m][i] = lo * std::pow(hi / lo, r.nextFloat()); HATA[m][i] = .35f + r.nextFloat() * .65f; HATD[m][i] = .5f + r.nextFloat();
        if (m == 2 && i < 5) { HATF[m][i] = 520.f * std::pow(3.2f, r.nextFloat()); HATA[m][i] = .9f; HATD[m][i] = 2.2f; } // campana del ride
    }
}
static std::once_flag tablesOnce;

inline float fsin(double ph) { const double p = ph - std::floor(ph); const float x = (float) p * 4096.f; const int i = (int) x; const float f = x - (float) i; return SINT[i] + (SINT[i + 1] - SINT[i]) * f; }
inline float wtRead(int tbl, float pos, double ph) {
    pos = cl01(pos) * 6.999f; const int f0 = (int) pos; const float ff = pos - (float) f0;
    const double p = ph - std::floor(ph); const float x = (float) p * 2048.f; const int i = (int) x; const float fr = x - (float) i;
    const float a = WT[tbl][f0][i] + (WT[tbl][f0][i + 1] - WT[tbl][f0][i]) * fr, b = WT[tbl][f0 + 1][i] + (WT[tbl][f0 + 1][i + 1] - WT[tbl][f0 + 1][i]) * fr;
    return a + (b - a) * ff;
}
inline float tri(double ph) { const float p = (float) (ph - std::floor(ph)); return p < .5f ? 4.f * p - 1.f : 3.f - 4.f * p; }
inline float sq(double ph) { return (ph - std::floor(ph)) < .5 ? 1.f : -1.f; }
inline float sinsq(double ph) { return std::tanh(3.f * fsin(ph)) * 1.0037f; }
inline float decMul(float t60, float fs) { return std::exp(-6.9078f / (juce::jmax(.0005f, t60) * fs)); }

// ---------------- kit
Kit::Kit() {
    for (int t = 0; t < NT; ++t) { len[t] = 16; speed[t] = 4; dir[t] = 0; shuf[t] = 0; eucK[t] = 4; eucRot[t] = 0; mute[t] = false; eucOn[t] = false;
        for (int s = 0; s < MAXLEN; ++s) clearStep(t, s); }
    for (auto& s : sl) s = 0;
}
void Kit::applyEuclid(int t) {
    const int n = juce::jlimit(1, MAXLEN, len[t].load()), k = juce::jlimit(0, n, eucK[t].load()), rot = ((eucRot[t] % n) + n) % n;
    for (int i = 0; i < n; ++i) { const bool on = k > 0 && ((i * k) % n) < k; const int j = (i + rot) % n;
        if (on) { if (st[t][j] == 0) st[t][j] = 1; } else st[t][j] = 0; }
}
void KitData::from(const Kit& k) {
    for (int t = 0; t < NT; ++t) { len[t] = k.len[t]; speed[t] = k.speed[t]; dir[t] = k.dir[t]; shuf[t] = k.shuf[t]; eucK[t] = k.eucK[t]; eucRot[t] = k.eucRot[t]; mute[t] = k.mute[t]; eucOn[t] = k.eucOn[t];
        for (int s = 0; s < MAXLEN; ++s) { st[t][s] = k.st[t][s]; rat[t][s] = k.rat[t][s]; cond[t][s] = k.cond[t][s]; for (int p = 0; p < NK; ++p) lk[t][s][p] = k.lk[t][s][p]; } }
}
void KitData::to(Kit& k) const {
    for (int t = 0; t < NT; ++t) { k.len[t] = len[t]; k.speed[t] = speed[t]; k.dir[t] = dir[t]; k.shuf[t] = shuf[t]; k.eucK[t] = eucK[t]; k.eucRot[t] = eucRot[t]; k.mute[t] = mute[t]; k.eucOn[t] = eucOn[t];
        for (int s = 0; s < MAXLEN; ++s) { k.st[t][s] = st[t][s]; k.rat[t][s] = rat[t][s]; k.cond[t][s] = cond[t][s]; for (int p = 0; p < NK; ++p) k.lk[t][s][p] = lk[t][s][p]; } }
}

// ---------------- motor
Engine::Engine(Kit& k) : kit(k) {
    std::call_once(tablesOnce, buildTables);
    for (int t = 0; t < NT; ++t) curIdx[t] = -1;
    for (int i = 0; i < NV; ++i) { V[(size_t) i].track = i; V[(size_t) i].seed = 1234u + 977u * (uint32_t) i; for (auto& l : V[(size_t) i].lock) l = std::numeric_limits<float>::quiet_NaN(); }
    for (auto& l : S.lock) l = std::numeric_limits<float>::quiet_NaN();
}

void Engine::prepare(double sr, int) {
    fs = sr;
    for (auto& v : V) { v.on = false; v.ks.init((int) (sr / 18.0) + 8); for (int i = 0; i < 3; ++i) v.ap[i].init((int) (sr * .06)); v.vcfF.reset(); v.tail = 0; }
    S.on = false;
    bbdL.init((int) (sr * 1.1) + 16);
    bbdPre.reset(); bbdPostL.reset(); bbdPostR.reset(); bwKey = -1;
    recBuf.setSize(2, (int) (sr * 34.0), false, true, false); recState = 0; recLen = 0;
    wasRunning = false; intPos = 0; absClock = 0; nPend = 0; nextG = 0; for (auto& n : nextT) n = 0;
}

void Engine::updateLive(const Params& P) {
    for (int t = 0; t < NT; ++t) for (int k = 0; k < NK; ++k) live[t][k] = P.v[t][k];
    if (P.lDepth > .001f) {
        const float m = lfoVal * P.lDepth * .5f;
        for (int t = 0; t < NT; ++t) if (P.lVoice == 5 || P.lVoice == t) live[t][P.lDest] = cl01(live[t][P.lDest] + m);
    }
}

// valores efectivos y coeficientes a ritmo de control (cada 32 muestras)
void Engine::control(Voice& v, const Params& P, const float* lv) {
    for (int k = 0; k < NK; ++k) v.eff[k] = isNone(v.lock[k]) ? lv[k] : v.lock[k];
    const float* e = v.eff; const float f = (float) fs; const int t = v.track;
    v.vcf = P.vcf[t];
    const float decT = em(e[DECAY], .012f, 5.f);
    v.drone = e[DECAY] >= .985f;
    v.ampMul = v.drone ? 1.f : decMul(decT, f);
    switch (t) {
        case 0: v.f0 = em(e[TUNE], 24.f, 260.f); break;
        case 1: v.f0 = em(e[TUNE], 45.f, 1300.f); break;
        case 2: v.f0 = em(e[TUNE], 40.f, 1200.f); break;
        default: v.f0 = em(e[TUNE], .5f, 2.2f); break; // factor de color para la voz de ruido
    }
    // envolvente de tono
    float peT = t == 0 ? .032f : .022f;
    if ((t == 0 && v.algo == 2)) peT = em(e[P1], .003f, .5f);
    if (t == 3) peT = .035f;
    v.peMul = decMul(peT, f);
    v.ieMul = decMul(juce::jmin(decT * .6f, .25f), f);
    // VCF: LP abierto a tope, HP abierto al mínimo
    const float c = e[CUT];
    if (v.vcf == 0) v.vcfF.set(em(c, 30.f, 20000.f), f, .9f);
    else if (v.vcf == 1) v.vcfF.set(em(c, 60.f, 12000.f), f, 1.6f);
    else v.vcfF.set(em(c, 15.f, 12000.f), f, .9f);
    if (t == 2) {
        if (v.algo == 0) { // resonadores
            static const float R[5] = { 1.f, 1.59f, 2.14f, 2.30f, 2.65f }, D[5] = { 1.f, .7f, .5f, .45f, .4f };
            const float fb = v.f0 * (1.f + (v.mode == 0 ? 1.2f : .35f) * v.pe);
            const int n = v.mode == 1 ? 5 : 1;
            for (int i = 0; i < n; ++i) v.md[i].set(fb * R[i], (v.drone ? 30.f : decT) * D[i], f);
            v.nf.set(v.mode == 1 ? juce::jlimit(1500.f, 9000.f, fb * 9.f) : fb * 3.f, f, .8f);
            v.neMul = decMul(em(e[P2], .015f, .8f), f);
        } else if (v.algo == 1) { v.nf.set(em(e[TUNE], 400.f, 6000.f), f, 1.4f); v.neMul = decMul(.0045f, f); }
        else v.twMul = decMul(.07f, f);
    }
    if (t == 3) {
        const float k = v.f0;
        if (v.algo == 0) { v.nf.set(juce::jlimit(200.f, 18000.f, em(e[TUNE], 600.f, 9000.f) * (1.f + 3.f * e[P1] * v.amp)), f, .75f); }
        else if (v.algo == 1) { v.nf.set(juce::jlimit(2000.f, 16000.f, (v.mode == 2 ? 5200.f : 7600.f) * k), f, .7f); v.holdN = 1 + (int) (e[P1] * e[P1] * 20.f); }
        else { v.nf.set(v.mode == 1 ? 3200.f * k : 6500.f * k, f, v.mode == 1 ? 1.2f : .7f); }
        const float at = em(v.algo < 2 ? e[P2] : 0.f, .0005f, .35f); v.atkInc = 1.f / (at * f);
    } else v.atkInc = 1.f / (.0006f * f);
}

void Engine::startVoice(Voice& v, const Params& P, float vel) {
    const int t = v.track; const float f = (float) fs;
    if (v.on) { v.tail += v.lastOut; v.tailMul = decMul(.004f, f); }
    const bool keepAmp = v.on && v.drone;
    v.algo = P.algo[t]; v.mode = P.mode[t]; v.vel = vel; v.age = 0; v.on = true;
    v.pe = 1.f; v.ie = 1.f; v.tr = 1.f; v.trMul = decMul(.004f, f); v.ne = 1.f; v.tw = 1.f; v.burstE = 1.f;
    control(v, P, live[t]);
    if (!keepAmp) { v.amp = 1.f; v.atk = 0.f; }
    if (t < 2 && v.algo != 1) v.ph = .25; // empezar en el pico del seno da el golpe seco del original
    if (t == 2) {
        if (v.algo == 0) { static const float A[5] = { 1.f, .55f, .42f, .33f, .28f };
            const int n = v.mode == 1 ? 5 : 1; for (int i = 0; i < n; ++i) { v.md[i].y2 = 0; v.md[i].y1 += A[i] * vel * v.md[i].sw; } }
        else if (v.algo == 1) { v.burstN = v.mode == 0 ? 4 : 3; v.burstI = 0; v.burstGap = (long) ((.0065f + v.eff[P1] * .02f) * f); v.burstNext = v.burstGap; }
        else { v.ksExc = (int) (f / juce::jmax(20.f, v.f0)); v.ksX = 0; }
    }
    if (t == 3 && v.algo == 1) {
        const float decT = em(v.eff[DECAY], .012f, 5.f), base = v.mode == 0 ? juce::jmin(decT, .35f) : decT * (v.mode == 2 ? 1.6f : 1.f);
        for (int i = 0; i < 24; ++i) { v.pf[i] = HATF[v.mode][i] * v.f0 * (1.f + (v.white() * .003f)); v.pa[i] = HATA[v.mode][i];
            v.pm[i] = 1.f; v.pd[i] = decMul(base * HATD[v.mode][i] * (v.pf[i] > 9000.f ? .6f : 1.f), f); }
    }
    trigCount[t]++;
}

float Engine::tickVoice(Voice& v) {
    const float f = (float) fs; const float* e = v.eff; const int t = v.track; float y = 0;
    if (v.atk < 1.f) v.atk = juce::jmin(1.f, v.atk + v.atkInc);
    switch (t) {
        case 0: case 1: {
            const float pitch = v.f0 * (1.f + e[P2] * e[P2] * (t == 0 ? 14.f : 8.f) * v.pe);
            v.ph += pitch / f; if (v.ph > 1e6) v.ph -= std::floor(v.ph);
            if (v.algo == 0) {
                const float g = 1.f + e[P1] * e[P1] * 9.f; y = fsin(.25 * g * fsin(v.ph));
                if (v.mode == 1) { const float n = v.white(); v.nhp += .35f * (n - v.nhp); y += (n - v.nhp) * v.tr * 1.1f; }
                else if (v.mode == 2) y += sq((double) v.age * 1400.0 / fs) * v.tr * .8f;
            } else if (v.algo == 1) {
                y = wtRead(v.mode, e[P1] * (.3f + .7f * v.amp), v.ph);
            } else if (t == 0) {
                y = v.mode == 0 ? fsin(v.ph) : (v.mode == 1 ? tri(v.ph) : sinsq(v.ph));
            } else { // complex drum: FM con oscilador modulador
                v.ph2 += pitch * em(e[P1], .5f, 8.f) / f; if (v.ph2 > 1e6) v.ph2 -= std::floor(v.ph2);
                const double cp = v.ph + (double) ((.5f + 2.5f * v.vel) * v.ie * fsin(v.ph2) * .16f);
                y = v.mode == 0 ? fsin(cp) : (v.mode == 1 ? tri(cp) : sinsq(cp));
            }
            v.pe *= v.peMul; v.ie *= v.ieMul; v.tr *= v.trMul;
            break;
        }
        case 2: {
            if (v.algo == 0) { // resonant drums
                const float n = v.white(); float exc = n * v.ne * .9f; if (v.drone) exc += n * .01f;
                float res = 0; const int k = v.mode == 1 ? 5 : 1; for (int i = 0; i < k; ++i) res += v.md[i].tick(exc * .02f);
                float lp, bp, hp; v.nf.tick(n, lp, bp, hp); const float nz = (v.mode == 1 ? bp : lp) * v.ne;
                y = res * (1.3f - e[P1]) + nz * e[P1] * 1.2f;
                v.ne *= v.neMul; v.pe *= v.peMul;
            } else if (v.algo == 1) { // slap: ráfagas de ruido filtrado
                if (v.burstI < v.burstN - 1 && v.age >= v.burstNext) { v.burstE = 1.f; ++v.burstI; v.burstNext += v.burstGap; }
                const float n = v.white(); float lp, bp, hp; v.nf.tick(n, lp, bp, hp);
                float x = (v.mode == 2 ? hp * .8f + bp * .4f : bp * 1.6f) * v.burstE;
                const bool last = v.burstI >= v.burstN - 1;
                v.burstE *= last ? v.ampMul : v.neMul;
                if (v.mode == 2) x += sq((double) v.age * 2600.0 / fs) * v.tr * .5f;
                if (v.mode == 1) { // difusor tipo placa: tres pasatodos con realimentación
                    static const float AL[3] = { .0131f, .0173f, .0237f }; float d = x + v.tailFb * (.45f + e[P1] * .45f);
                    for (int i = 0; i < 3; ++i) { const float z = v.ap[i].read(AL[i] * f * (1.f + e[P1])); const float w = d + .6f * z; v.ap[i].push(w); d = z - .6f * w; }
                    v.tailFb = d; x = x * .6f + d * .9f;
                }
                const float q = std::pow(2.f, 11.f - 9.f * e[P2]); x = std::round(x * q) / q;
                if (e[P2] > .05f) { if (v.holdC++ % (1 + (int) (e[P2] * 6.f)) == 0) v.held = x; x = v.held; }
                v.tr *= v.trMul; y = x; v.amp = 1.f; // el slap lleva su propia envolvente
            } else { // karplus-strong
                const float fq = v.f0 * (1.f + e[P2] * 1.2f * v.tw); v.tw *= v.twMul;
                const float d = juce::jlimit(2.f, (float) v.ks.b.size() - 4.f, f / fq - .5f);
                float in = 0;
                if (v.ksExc > 0) { --v.ksExc; const float n = v.white();
                    if (v.mode == 1) { const float ph = 1.f - (float) v.ksExc * fq / f; in = (.5f - .5f * std::cos(TWO_PI * ph)) * .9f * v.vel; }
                    else in = n * .8f * v.vel; }
                if (v.drone) in += v.white() * .004f;
                const float r = v.ks.read(d);
                const float damp = em(e[P1], .06f, 1.f); v.ksLp += damp * (r - v.ksLp); float z = v.ksLp;
                if (v.mode == 2) { const float a = .55f; const float o = -a * z + v.ksAp; v.ksAp = z + a * o; z = o; }
                const float decT = em(e[DECAY], .05f, 8.f); const float g = v.drone ? .9997f : std::pow(.001f, 1.f / (decT * fq));
                v.ks.push(in + g * z); y = r * 1.4f; v.amp = 1.f;
                if (!v.drone && v.age > (long) (f * .1f) && std::abs(y) < 1e-5f && std::abs(v.ksLp) < 1e-5f) v.on = false;
            }
            break;
        }
        default: {
            float src = 0;
            if (v.algo == 0) {
                if (v.mode == 0) src = v.white();
                else if (v.mode == 1) { for (int i = 0; i < 6; ++i) { v.phs[i] += M808[i] * v.f0 * 1.6 / fs; src += sq(v.phs[i]); } src *= .2f; }
                else { static const float PF[3] = { 317.f, 563.f, 1189.f }; float s = 1.f;
                       for (int i = 0; i < 3; ++i) { v.phs[i] += PF[i] * v.f0 * 1.4 / fs; s *= ((v.phs[i] - std::floor(v.phs[i])) < .3 + .2 * i ? 1.f : -1.f); } src = s * .7f; }
                float lp, bp, hp; v.nf.tick(src, lp, bp, hp); y = (v.mode == 0 ? hp : hp * .7f + bp * .5f);
            } else if (v.algo == 1) {
                float s = 0; for (int i = 0; i < 24; ++i) { v.phs[i] += v.pf[i] / fs; if (v.phs[i] > 1e5) v.phs[i] -= std::floor(v.phs[i]); s += fsin(v.phs[i]) * v.pa[i] * v.pm[i]; v.pm[i] *= v.pd[i]; }
                float lp, bp, hp; v.nf.tick(v.white(), lp, bp, hp);
                y = s * .11f + hp * (v.mode == 2 ? .25f : .55f);
                if (v.holdN > 1) { if (v.holdC++ % v.holdN == 0) v.held = y; y = v.held; }
            } else {
                const float fq = em(e[TUNE], 60.f, 3000.f) * (1.f + 4.f * e[P1] * v.pe); v.ph += fq / f; if (v.ph > 1e6) v.ph -= std::floor(v.ph);
                float tone, nz; float lp, bp, hp;
                if (v.mode == 0) { tone = fsin(v.ph); v.nf.tick(v.white(), lp, bp, hp); nz = hp; }
                else if (v.mode == 1) { tone = sinsq(v.ph); v.nf.tick(v.white(), lp, bp, hp); nz = bp * 1.5f; }
                else { v.ph2 += fq * 1.41 / f; tone = fsin(v.ph + (double) (fsin(v.ph2) * .3f * v.amp));
                       float m = 0; for (int i = 0; i < 6; ++i) { v.phs[i] += M808[i] * 2.2 / fs; m += sq(v.phs[i]); } v.nf.tick(m * .2f, lp, bp, hp); nz = hp; }
                y = tone * (1.f - e[P2]) + nz * e[P2] * 1.3f;
                v.pe *= v.peMul;
            }
            break;
        }
    }
    y *= v.amp * v.atk * v.vel; v.amp *= v.ampMul; ++v.age;
    if (!v.drone && v.amp < 2e-5f && v.age > (long) (f * .005f) && !(t == 2 && v.algo != 0)) v.on = false;
    if (t == 2 && v.algo == 1 && v.burstI >= v.burstN - 1 && v.burstE < 1e-5f && !v.drone && (v.mode != 1 || std::abs(v.tailFb) < 1e-5f)) v.on = false;
    if (t == 2 && v.algo == 1 && v.drone) y += v.white() * .02f * v.vel;
    // VCF analógico
    float lp, bp, hp; const float xin = std::tanh(y * .9f) / .9f;
    v.vcfF.tick(xin, lp, bp, hp);
    if (v.vcf == 0) y = e[CUT] >= .995f ? xin : lp; else if (v.vcf == 1) y = bp * 1.4f; else y = e[CUT] <= .005f ? xin : hp;
    // overdrive analógico mezcla seco/húmedo; a cero está fuera del circuito
    const float d = e[DRV];
    if (d > .003f) { const float g = 1.f + d * d * 28.f; float w = std::tanh(g * y + .2f) - std::tanh(.2f);
        v.drvLp += .45f * (w - v.drvLp); y = y * (1.f - d) + v.drvLp * d * .85f; }
    v.lastOut = y;
    y += v.tail; v.tail *= v.tailMul;
    return y * e[LVL] * e[LVL] * 1.3f;
}

// ---------------- muestras
void Engine::controlS(const Params& P, const float* lv) {
    for (int k = 0; k < NK; ++k) S.eff[k] = isNone(S.lock[k]) ? lv[k] : S.lock[k];
    const float* e = S.eff; const float f = (float) fs;
    S.ampMul = e[DECAY] >= .985f ? 1.f : decMul(em(e[DECAY], .02f, 6.f), f);
    const float c = e[CUT]; const int m = P.vcf[4];
    for (auto* F : { &S.fL, &S.fR }) { if (m == 0) F->set(em(c, 30.f, 20000.f), f, .9f); else if (m == 1) F->set(em(c, 60.f, 12000.f), f, 1.6f); else F->set(em(c, 15.f, 12000.f), f, .9f); }
    if (auto* s = smp.load()) S.inc = s->rate / fs * std::pow(2.0, (double) ((e[TUNE] - .5f) * 48.f) / 12.0);
}

void Engine::startSample(const Params& P, float vel, int idx, int forceSlice) {
    auto* s = smp.load(); if (s == nullptr || s->len() < 16) return;
    for (int k = 0; k < NK; ++k) S.eff[k] = isNone(S.lock[k]) ? live[4][k] : S.lock[k];
    const int n = juce::jmax(1, kit.nsl.load()); const float* e = S.eff;
    int sl = juce::jlimit(0, n - 1, (int) (e[P2] * (float) n * .9999f));
    if (P.algo[4] == 1) sl = (juce::jmax(0, idx) + sl) % n; else if (P.algo[4] == 2) sl = rnd.nextInt(n);
    if (forceSlice >= 0) sl = juce::jlimit(0, n - 1, forceSlice);
    const int L = s->len();
    double a = juce::jlimit(0, L - 2, n <= 1 && kit.nsl == 0 ? 0 : kit.sl[sl].load()), b = sl + 1 < n ? kit.sl[sl + 1].load() : L;
    if (b <= a + 8) b = juce::jmin((double) L, a + 64);
    a += (b - a) * e[P1] * .95;
    if (S.on) { S.tail[0] += S.last[0]; S.tail[1] += S.last[1]; S.tailMul = decMul(.004f, (float) fs); }
    S.a = a; S.b = b; S.rev = P.mode[4] == 1; S.loop = P.mode[4] == 2; S.pos = S.rev ? b - 1 : a; S.amp = 1; S.vel = vel; S.on = true; S.slice = sl;
    controlS(P, live[4]); sSlice = sl; trigCount[4]++;
}

void Engine::tickSample(float& L, float& R) {
    auto* s = smp.load(); L = R = 0;
    if (S.on && s != nullptr) {
        const int n = s->len(); const int i0 = juce::jlimit(0, n - 2, (int) S.pos); const float fr = (float) (S.pos - (double) i0);
        const float* c0 = s->buf.getReadPointer(0); const float* c1 = s->buf.getReadPointer(s->buf.getNumChannels() > 1 ? 1 : 0);
        float l = c0[i0] + (c0[i0 + 1] - c0[i0]) * fr, r = c1[i0] + (c1[i0 + 1] - c1[i0]) * fr;
        // fundido de 2 ms en los bordes del trozo para que no chasque
        const double edge = juce::jmin(S.pos - S.a, S.b - S.pos); const float fadeN = (float) fs * .002f;
        if (!S.loop && edge < fadeN) { const float g = (float) juce::jmax(0.0, edge) / fadeN; l *= g; r *= g; }
        const float g = S.amp * S.vel; L = l * g; R = r * g; S.amp *= S.ampMul;
        S.pos += S.rev ? -S.inc : S.inc;
        if (S.pos >= S.b || S.pos < S.a) { if (S.loop) S.pos = S.rev ? S.b - 1 : S.a; else S.on = false; }
        if (S.amp < 2e-5f) S.on = false;
        sPlayPos = (int) S.pos;
    } else if (!S.on) sPlayPos = -1;
    if (S.tail[0] != 0.f || S.tail[1] != 0.f) { L += S.tail[0]; R += S.tail[1]; S.tail[0] *= S.tailMul; S.tail[1] *= S.tailMul; if (std::abs(S.tail[0]) + std::abs(S.tail[1]) < 1e-6f) S.tail[0] = S.tail[1] = 0; }
    if (!S.on && L == 0.f && R == 0.f && std::abs(S.fL.ic1) + std::abs(S.fL.ic2) < 1e-7f) { S.last[0] = S.last[1] = 0; return; }
    if (S.eff[CUT] >= 0.f) {
        // 12 bits / 26 kHz al estilo de los muestreadores clásicos
        if (lofiOn) { if ((S.holdC++ & 1) == 0) { S.hold[0] = std::round(L * 2048.f) / 2048.f; S.hold[1] = std::round(R * 2048.f) / 2048.f; } L = S.hold[0]; R = S.hold[1]; }
        float lp, bp, hp; const float* e = S.eff; const int m = vcfS;
        S.fL.tick(L, lp, bp, hp); const float l2 = m == 0 ? (e[CUT] >= .995f ? L : lp) : (m == 1 ? bp * 1.4f : (e[CUT] <= .005f ? L : hp));
        S.fR.tick(R, lp, bp, hp); const float r2 = m == 0 ? (e[CUT] >= .995f ? R : lp) : (m == 1 ? bp * 1.4f : (e[CUT] <= .005f ? R : hp));
        L = l2; R = r2;
        const float d = e[DRV]; if (d > .003f) { const float g = 1.f + d * d * 28.f; L = L * (1 - d) + (std::tanh(g * L + .2f) - std::tanh(.2f)) * d * .85f; R = R * (1 - d) + (std::tanh(g * R + .2f) - std::tanh(.2f)) * d * .85f; }
        S.last[0] = L; S.last[1] = R; const float lv = e[LVL] * e[LVL] * 1.3f; L *= lv; R *= lv;
    }
}

// ---------------- secuenciador
void Engine::schedTrack(int t, long c, const Params& P, double stepLen, double at, bool) {
    const int L = juce::jlimit(1, MAXLEN, kit.len[t].load()); const int dir = kit.dir[t];
    int idx; long period = L;
    if (dir == 1) idx = L - 1 - (int) (c % L);
    else if (dir == 2) { if (L < 2) idx = 0; else { period = 2 * L - 2; const int m = (int) (c % period); idx = m < L ? m : (int) period - m; } }
    else if (dir == 3) idx = rnd.nextInt(L);
    else idx = (int) (c % L);
    curIdx[t] = idx;
    if (kit.mute[t]) return;
    const int st = kit.st[t][idx]; if (!st) return;
    const int cd = kit.cond[t][idx];
    if (cd >= 1 && cd <= 4) { static const float PR[5] = { 1, .9f, .5f, .25f, .1f }; if (rnd.nextFloat() > PR[cd]) return; }
    else if (cd >= 5) { static const int A[8] = { 1, 1, 1, 1, 2, 3, 4, 7 }, B[8] = { 2, 3, 4, 8, 3, 4, 5, 8 }; const long cyc = c / period; if ((int) (cyc % B[cd - 5]) >= A[cd - 5]) return; }
    static const float GA[16] = { 1, .72f, .86f, .7f, .95f, .72f, .86f, .68f, 1, .7f, .86f, .72f, .95f, .7f, .84f, .7f },
                       GB[16] = { 1, .6f, .8f, 1, .9f, .6f, .8f, .95f, 1, .62f, .8f, 1, .9f, .6f, .82f, .95f },
                       GC[16] = { 1, .85f, .7f, .85f, 1, .8f, .7f, .92f, 1, .85f, .7f, .85f, 1, .8f, .7f, .92f };
    float g = 1.f; const int ci = (int) (c % 16);
    if (P.groove == 1) g = GA[ci]; else if (P.groove == 2) g = GB[ci]; else if (P.groove == 3) g = GC[ci]; else if (P.groove == 4) g = .72f + .28f * rnd.nextFloat();
    const float vel = (st == 2 ? 1.f : .74f) * g;
    const double T = at + ((c & 1) ? (double) kit.shuf[t] / 15.0 * .5 * stepLen : 0.0);
    const int r = juce::jlimit(1, 5, (int) kit.rat[t][idx]);
    for (int i = 0; i < r && nPend < NPEND; ++i) pend[(size_t) nPend++] = { T + (double) i * stepLen / r, t, vel * (1.f - .1f * (float) i), idx, true };
}

void Engine::applyPattern(const KitData& d) {
    bool mu[NT]; for (int t = 0; t < NT; ++t) mu[t] = kit.mute[t];
    d.to(kit); for (int t = 0; t < NT; ++t) kit.mute[t] = mu[t];
    patChanged = true;
}

void Engine::trig(int t, float vel, int idx, const Params& P, int forceSlice) {
    if (t < 4) {
        auto& v = V[(size_t) t];
        for (int k = 0; k < NK; ++k) v.lock[k] = idx >= 0 ? kit.lk[t][idx][k].load() : std::numeric_limits<float>::quiet_NaN();
        startVoice(v, P, vel);
    } else {
        for (int k = 0; k < NK; ++k) S.lock[k] = idx >= 0 ? kit.lk[4][idx][k].load() : std::numeric_limits<float>::quiet_NaN();
        startSample(P, vel, idx, forceSlice);
    }
}

void Engine::process(juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>* in, juce::MidiBuffer& midi, const Params& P, bool hostPlaying, double hostPpq, double hostBpm) {
    const int N = out.getNumSamples(); const float f = (float) fs;
    const bool useHost = P.syncMode == 1, useMidi = P.syncMode == 2;
    bool running = useMidi ? (clockIn.running && clockIn.ticks >= 0) : (useHost ? hostPlaying : P.run);
    const double bpm = useMidi ? clockIn.bpm : (useHost ? (hostBpm > 0 ? hostBpm : 120.0) : (double) P.bpm);
    bpmNow = bpm; const double sd = 60.0 / bpm / 4.0 * fs, inc = useMidi ? 0.0 : 1.0 / sd;
    double pos = useMidi ? clockIn.beats(absClock) * 4.0 : (useHost ? hostPpq * 4.0 : intPos);
    auto resetSeq = [&](bool fromZero) {
        if (fromZero) { pos = 0; intPos = 0; }
        nextG = (long) std::ceil(pos - 1e-6); for (int t = 0; t < NT; ++t) nextT[t] = (long) std::ceil(pos * SPEEDS[juce::jlimit(0, 8, kit.speed[t].load())] - 1e-6);
        lfoSyncPos = 0;
    };
    if (!useMidi) {
        if (running && !wasRunning) resetSeq(!useHost);
        if (!running && wasRunning) { for (auto& c : curIdx) c = -1; nPend = 0; globalStep = -1; }
        wasRunning = running;
    }
    if (!running) nextPat.pop([this](const KitData& d) { applyPattern(d); });
    lofiOn = P.lofi; vcfS = P.vcf[4];
    // grabación al vuelo
    if (recCancel.exchange(false)) recState = 0;
    if (recState == 0 && recRequest.exchange(false)) {
        recBarsTaken = juce::jlimit(1, 8, P.recBars); recTarget = (int) juce::jmin((double) recBuf.getNumSamples(), recBarsTaken * 16.0 * sd);
        recLen = 0; recState = running ? 1 : 2;
    }
    // BBD: tiempo y ancho de banda según el reloj de un chip de 4096 etapas
    float dTarget;
    if (P.dSync) { static const float DV[12] = { .125f, 1.f / 6.f, .25f, 1.f / 3.f, .375f, .5f, 2.f / 3.f, .75f, 1.f, 4.f / 3.f, 1.5f, 2.f };
        dTarget = (float) (60.0 / bpm) * DV[juce::jlimit(0, 11, (int) (P.dTime * 11.99f))]; }
    else dTarget = em(P.dTime, .02f, .8f);
    dTarget = juce::jlimit(.005f, 1.f, dTarget);
    const float dFb = P.dFb * 1.06f, dSlew = 1.f - std::exp(-1.f / (.12f * f)), ret = P.fxRet * P.fxRet * 1.6f;
    const float hissAmt = P.dVint ? .0035f : .0006f, wowD = P.dVint ? .006f : .0015f;
    // compresor óptico
    const float thr = -40.f + 40.f * P.cThr, ratio = 1.f + P.cRatio * 9.f, mk = juce::Decibels::decibelsToGain(P.cGain * 18.f);
    const float aF = 1.f - std::exp(-1.f / (.006f * f)), rF = 1.f - std::exp(-1.f / (.06f * f)), aS = 1.f - std::exp(-1.f / (.03f * f)), rS = 1.f - std::exp(-1.f / (em(P.cRel, .1f, 3.f) * f));
    const float mv = P.mVol * P.mVol * 1.25f, md = P.mDrive;
    // LFO
    static const float LS[7] = { 1.f / 8.f, .25f, .5f, 1.f, 2.f, 4.f, 8.f }; // ciclos por compás
    const float lHz = P.lSync ? (float) (bpm / 240.0) * LS[juce::jlimit(0, 6, (int) (P.lRate * 6.99f))] : em(P.lRate, .1f, 20.f);
    // pads de la interfaz
    { int s1, z1, s2, z2; padFifo.prepareToRead(padFifo.getNumReady(), s1, z1, s2, z2);
      updateLive(P);
      auto hit = [&](int code) {
          if (code >= 10000) { trig(4, .9f, -1, P, code - 10000); return; }
          const int t = code / 1000; const float vel = (float) (code % 1000) / 100.f; if (t < 0 || t >= NT) return;
          trig(t, vel, -1, P);
          if (P.rec && running) { const int i = juce::jmax(0, curIdx[t].load()); kit.st[t][i] = vel > .95f ? 2 : 1; patChanged = true; } };
      for (int i = 0; i < z1; ++i) hit(padBuf[(size_t) (s1 + i)]); for (int i = 0; i < z2; ++i) hit(padBuf[(size_t) (s2 + i)]); padFifo.finishedRead(z1 + z2); }
    // drones: con DECAY al máximo la voz suena aunque el secuenciador esté parado
    for (auto& v : V) if (!v.on && P.v[v.track][DECAY] >= .985f) { for (auto& l : v.lock) l = std::numeric_limits<float>::quiet_NaN(); startVoice(v, P, .8f); }

    auto mit = midi.cbegin(); const auto mend = midi.cend();
    auto* oL = out.getWritePointer(0); auto* oR = out.getNumChannels() > 1 ? out.getWritePointer(1) : nullptr;
    const float* inL = in != nullptr ? in->getReadPointer(0) : nullptr; const float* inR = in != nullptr ? in->getReadPointer(in->getNumChannels() > 1 ? 1 : 0) : nullptr;
    float peak = 0, grMax = 0;

    for (int n = 0; n < N; ++n) {
        const double now = absClock + n;
        while (mit != mend && (*mit).samplePosition <= n) {
            const auto msg = (*mit).getMessage(); ++mit;
            if (clockIn.handle(msg, now, fs)) { if (useMidi && clockIn.started) { clockIn.started = false; pos = 0; resetSeq(false); for (auto& x : nextT) x = 0; nextG = 0; } continue; }
            if (msg.isNoteOn()) { const int nn = msg.getNoteNumber(); const float vel = .4f + .6f * (float) msg.getVelocity() / 127.f;
                if (nn >= 36 && nn < 36 + NT) { const int t = nn - 36; trig(t, vel, -1, P);
                    if (P.rec && running) { kit.st[t][juce::jmax(0, curIdx[t].load())] = msg.getVelocity() >= 110 ? 2 : 1; patChanged = true; } }
                else if (nn >= 48 && nn < 48 + MAXSL) trig(4, vel, -1, P, nn - 48); }
        }
        if (useMidi) {
            const bool r = clockIn.running && clockIn.ticks >= 0;
            if (!r && wasRunning) { for (auto& c : curIdx) c = -1; nPend = 0; globalStep = -1; }
            running = wasRunning = r; if (r) pos = clockIn.beats(now) * 4.0;
        }
        if ((n & 31) == 0) { // ritmo de control
            const float ph0 = lfoPh; lfoPh += lHz * 32.f / f;
            if (P.lSync && running) { const float cyc = (float) (pos / 16.0) * (lHz / (float) (bpm / 240.0)); lfoPh = cyc - std::floor(cyc); }
            if (lfoPh >= 1.f) lfoPh -= std::floor(lfoPh);
            const float p = lfoPh; float l = 0;
            switch (P.lWave) {
                case 0: l = fsin(p); break;
                case 1: l = 2.f * p - 1.f; break;
                case 2: l = tri(p); break;
                case 3: l = p < .5f ? 1.f : -1.f; break;
                case 4: { const float q = p < .5f ? p * 2.f : p * 2.f - 1.f; l = 2.f * std::exp(-4.f * q) - 1.f; break; }
                case 5: l = 1.f - 2.f * p; break;
                default: if (p < ph0) lfoHeld = rnd.nextFloat() * 2.f - 1.f; l = lfoHeld; break;
            }
            lfoVal = l; lfoNow = l;
            updateLive(P);
            for (auto& v : V) if (v.on) { if (v.drone && (v.algo != P.algo[v.track] || v.mode != P.mode[v.track])) startVoice(v, P, v.vel); control(v, P, live[v.track]); }
            if (S.on) controlS(P, live[4]);
            const float bw = juce::jmin(15000.f, 4096.f / (2.f * dCur) * .38f * (P.dVint ? .7f : 1.f));
            if (std::abs(bw - bwKey) > bwKey * .03f) { bwKey = bw; const auto c = juce::IIRCoefficients::makeLowPass(fs, bw, .7);
                bbdPre.setCoefficients(c); bbdPostL.setCoefficients(c); bbdPostR.setCoefficients(c); }
        }
        if (running) {
            while (pos >= (double) nextG) {
                if (recState == 1 && nextG % 16 == 0) { recState = 2; recLen = 0; }
                if (nextG % 16 == 0) nextPat.pop([this](const KitData& d) { applyPattern(d); });
                globalStep = nextG; ++nextG;
            }
            for (int t = 0; t < NT; ++t) {
                const double r = SPEEDS[juce::jlimit(0, 8, kit.speed[t].load())], tp = pos * r;
                if (tp < (double) nextT[t] - 4.0 || tp > (double) nextT[t] + 4.0) nextT[t] = (long) std::ceil(tp - 1e-6);
                while (tp >= (double) nextT[t]) { schedTrack(t, nextT[t], P, sd / r, now, running); ++nextT[t]; }
            }
            pos += inc;
        }
        for (int i = 0; i < nPend;) { if (pend[(size_t) i].at <= now) { const auto p = pend[(size_t) i]; pend[(size_t) i] = pend[(size_t) --nPend]; trig(p.t, p.vel, p.idx, P); } else ++i; }

        // voces
        float dry = 0, send = 0;
        for (auto& v : V) if (v.on || v.tail != 0.f) { float y = v.on ? tickVoice(v) : 0.f;
            if (!v.on) { y += v.tail; v.tail *= v.tailMul; if (std::abs(v.tail) < 1e-6f) v.tail = 0; }
            dry += y; send += y * v.eff[SEND] * v.eff[SEND]; }
        float sl, sr; tickSample(sl, sr);
        float L = dry + sl, R = dry + sr; send += (sl + sr) * .5f * S.eff[SEND] * S.eff[SEND];
        // compresor óptico sobre la suma de voces
        const float lvl = juce::jmax(std::abs(L), std::abs(R));
        const float over = juce::jmax(0.f, juce::Decibels::gainToDecibels(lvl, -100.f) - thr) * (1.f - 1.f / ratio);
        cFast += (over - cFast) * (over > cFast ? aF : rF); cSlow += (over - cSlow) * (over > cSlow ? aS : rS);
        const float grDb = .55f * cFast + .45f * cSlow; grMax = juce::jmax(grMax, grDb);
        const float cg = juce::Decibels::decibelsToGain(-grDb) * mk; L *= cg; R *= cg;
        // BBD
        dCur += (dTarget - dCur) * dSlew; wowPh += .43f / f; if (wowPh > 1.f) wowPh -= 1.f;
        const float dS = dCur * f * (1.f + wowD * fsin(wowPh));
        const float wl = (float) bbdPostL.processSingleSampleRaw(bbdL.read(dS)), wr = (float) bbdPostR.processSingleSampleRaw(bbdL.read(dS * 1.023f + 11.f));
        hiss = hiss * 1664525u + 1013904223u; const float hn = (float) (int32_t) hiss * (1.f / 2147483648.f) * hissAmt;
        bbdL.push((float) bbdPre.processSingleSampleRaw(std::tanh(send * .8f + dFb * wl)) + hn);
        L += wl * ret; R += wr * ret;
        // overdrive y volumen maestros
        if (md > .003f) { const float g = 1.f + md * 7.f;
            L = L * (1.f - md * .5f) + std::tanh(g * L) * md * .6f; R = R * (1.f - md * .5f) + std::tanh(g * R) * md * .6f; }
        L *= mv; R *= mv;
        auto soft = [](float x) { const float a = std::abs(x); return a <= .9f ? x : std::copysign(.9f + .1f * std::tanh((a - .9f) / .1f), x); };
        L = soft(L); R = soft(R);
        if (!std::isfinite(L) || !std::isfinite(R)) { L = R = 0; bbdL.clear(); for (auto& v : V) { v.on = false; v.vcfF.reset(); v.tail = 0; v.ks.clear(); } S.on = false; S.fL.reset(); S.fR.reset(); }
        oL[n] = L; if (oR) oR[n] = R; peak = juce::jmax(peak, std::abs(L), std::abs(R));
        if (recState == 2) { const int i = recLen.load();
            if (i < recTarget) { const float a = P.recSrc == 0 && inL != nullptr ? inL[n] : L, b = P.recSrc == 0 && inR != nullptr ? inR[n] : R;
                recBuf.setSample(0, i, a); recBuf.setSample(1, i, b); recLen = i + 1; }
            else recState = 3; }
    }
    while (mit != mend) ++mit;
    if (!useHost && !useMidi) intPos = pos;
    absClock += N; playingNow = running;
    gr = grMax; vuEnv = juce::jmax(peak, vuEnv * .8f); outLvl = vuEnv;
}

} // namespace trn
