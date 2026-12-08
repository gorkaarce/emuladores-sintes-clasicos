#include "Engine.h"

namespace lira {

static const float PANS[8] = { -.85f, .85f, -.45f, .45f, -.65f, .65f, -.2f, .2f };
static const float APF[6] = { 260, 520, 950, 1600, 2600, 4000 };
static const int SCALES[11][8] = { {0,2,3,5,7,8,10,-1},{0,2,3,5,7,9,10,-1},{0,1,3,5,7,8,10,-1},{0,2,4,6,7,9,11,-1},{0,2,4,5,7,9,11,-1},
    {0,2,4,5,7,9,10,-1},{0,3,5,7,10,-1},{0,2,4,7,9,-1},{0,2,3,7,8,-1},{0,2,4,6,8,10,-1},{0,1,4,5,7,8,10,-1} };
static const double DIVB[5] = { .25, .5, 1, 2, 4 };
static const int LENS[4] = { 4, 8, 12, 16 };
static inline float m2f(float m) { return 440.f * std::exp2((m - 69.f) / 12.f); }
static inline float tanhN(float x, float k) { return std::tanh(k * x) / std::tanh(k); }

void Engine::prepare(double sampleRate, int maxBlock) {
    fs = sampleRate; blk = maxBlock;
    const float f = (float) fs;
    for (int i = 0; i < 8; ++i) { V[(size_t) i] = Voice{}; V[(size_t) i].dHz = .025 + rnd.nextDouble() * .11; V[(size_t) i].dph = rnd.nextDouble(); pads[i] = 0; lit[i] = 0; smTune[i].setTau(f, .02f); }
    for (int v = 0; v < 8; ++v) for (int s = 0; s < 16; ++s) grid[v][s] = 0;
    for (int p = 0; p < 4; ++p) { smSharp[p].setTau(f, .02f); smLfoAmt[p].setTau(f, .03f); smFmAmt[p].setTau(f, .03f); smSrcL[p].setTau(f, .01f); smSrcF[p].setTau(f, .01f); smSrcP[p].setTau(f, .01f); }
    for (auto* s : { &smVib, &smDrift, &smWidth, &smDmA, &smDmB, &smFb, &smDry, &smWet, &smPre, &smPost, &smVol, &smPfb, &smPWet, &smWow, &smChWet,
                     &smPhWet, &smPhDry, &smRWet, &smRk, &smRSize, &smInG, &smInP, &smInL, &smSdL, &smSdS }) s->setTau(f, .03f);
    smDt1.setTau(f, .06f); smDt2.setTau(f, .06f); smPT1.setTau(f, .08f); smPT2.setTau(f, .08f); smFzLen.setTau(f, .3f);
    smFzRec.setTau(f, .05f); smFzFb.setTau(f, .25f); smFzOut.setTau(f, .25f);
    d1.init((int) (fs * 2.1)); d2.init((int) (fs * 2.1)); pL.init((int) (fs * 4.2)); pR.init((int) (fs * 4.2));
    chL.init((int) (fs * .1)); chR.init((int) (fs * .1)); fzL.init((int) (fs * 10.5)); fzR.init((int) (fs * 10.5));
    fbLp[0].set(f, 5200); fbLp[1].set(f, 5200);
    inHp.set(1, f, 90, .707f);
    rev.prepare(fs); rev.clear(); smRSize.setTau(f, .5f);
    work.setSize(2, maxBlock); revBuf.setSize(2, maxBlock);
    curIrSize = -1; first = true; intPos = 0; lastIdx = -1; wasRunning = false; envF = 0;
    for (int i = 0; i < 128; ++i) { noteVoice[i] = -1; susp[i] = false; } for (int i = 0; i < 8; ++i) padState[i] = 0;
}

void Engine::setIR(float) {}

float Engine::degMidi(int d, const Snapshot& P) const {
    const int* sc = SCALES[P.s[S_scale]]; int L = 0; while (L < 8 && sc[L] >= 0) ++L;
    const int oct = 2 + P.s[S_oct];
    return (float) (12 * (oct + 1) + P.s[S_root] + sc[((d % L) + L) % L] + 12 * (int) std::floor((float) d / (float) L));
}

void Engine::pressVoice(int v, bool on) { V[(size_t) v].held = juce::jmax(0, V[(size_t) v].held + (on ? 1 : -1)); }

void Engine::playStep(int s, const Snapshot& P, double stepSamples) {
    const int gl = (int) (stepSamples * juce::jmax(.05f, P.f[F_gate]));
    if (P.s[S_seqMode] == 1) {
        for (int r = 0; r < 8; ++r) if (grid[r][s] && rnd.nextFloat() <= P.f[F_prob]) {
            const bool hi = P.s[S_mPool] == 0; const int n0 = hi ? 4 : 0, n = hi ? 4 : 8; int v = n0 + (rr % n);
            for (int k = 0; k < n; ++k) { const int c = n0 + ((rr + k) % n); if (V[(size_t) c].held == 0) { v = c; rr = (rr + k + 1) % n; break; } }
            auto& vc = V[(size_t) v]; vc.target = juce::jmin(2560.f, m2f(degMidi(7 - r, P)));
            const float tau = juce::jmax(.004f, P.f[F_glide] * P.f[F_glide] * 4.f / 3.f); vc.glideC = 1.f - std::exp(-1.f / (tau * (float) fs));
            vc.seqLeft = gl; }
    } else {
        for (int v = 0; v < 8; ++v) if (grid[v][s] && rnd.nextFloat() <= P.f[F_prob]) V[(size_t) v].seqLeft = gl;
    }
    if (s == LENS[P.s[S_len]] - 1 && rnd.nextFloat() < P.f[F_evo]) evolve(P);
}

void Engine::evolve(const Snapshot& P) {
    const int L = LENS[P.s[S_len]]; int on[128][2]; int n = 0;
    for (int v = 0; v < 8; ++v) for (int s = 0; s < L; ++s) if (grid[v][s] && n < 128) { on[n][0] = v; on[n][1] = s; ++n; }
    if (n == 0) { grid[4 + rnd.nextInt(4)][rnd.nextInt(L)] = 1; gridChanged = true; return; }
    const int i = rnd.nextInt(n), v = on[i][0], s = on[i][1]; const float x = rnd.nextFloat(); grid[v][s] = 0;
    if (x < .6f) { const int nv = juce::jlimit(0, 7, v + (rnd.nextBool() ? -1 : 1)); grid[nv][s] = 1; }
    else if (x < .85f) grid[v][rnd.nextInt(L)] = 1;
    else if (n < 3) grid[v][s] = 1;
    gridChanged = true;
}

void Engine::handleMidi(const juce::MidiMessage& m, const Snapshot& P) {
    if (m.isNoteOn()) {
        const int n = m.getNoteNumber(); int v;
        if (noteVoice[n] >= 0) { pressVoice(noteVoice[n], false); noteVoice[n] = -1; }
        if (P.s[S_midiMode] == 0) v = ((n - 48) % 8 + 8) % 8;
        else { v = rr % 8; for (int k = 0; k < 8; ++k) { const int c = (rr + k) % 8; if (V[(size_t) c].held == 0) { v = c; break; } } rr = v + 1;
               auto& vc = V[(size_t) v]; vc.target = juce::jlimit(20.f, 2560.f, m2f((float) n)); vc.glideC = 1.f - std::exp(-1.f / (.02f * (float) fs)); }
        noteVoice[n] = v; susp[n] = false; pressVoice(v, true);
    } else if (m.isNoteOff()) {
        const int n = m.getNoteNumber(); if (noteVoice[n] < 0) return;
        if (sustain) { susp[n] = true; return; }
        pressVoice(noteVoice[n], false); noteVoice[n] = -1;
    } else if (m.isSustainPedalOn()) sustain = 1;
    else if (m.isSustainPedalOff()) { sustain = 0; for (int n = 0; n < 128; ++n) if (susp[n] && noteVoice[n] >= 0) { pressVoice(noteVoice[n], false); noteVoice[n] = -1; susp[n] = false; } }
    else if (m.isPitchWheel()) bendCents = (float) (m.getPitchWheelValue() - 8192) / 8192.f * 200.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (auto& v : V) v.held = 0; for (int i = 0; i < 128; ++i) noteVoice[i] = -1; }
}

void Engine::process(juce::AudioBuffer<float>& outBuf, const juce::AudioBuffer<float>* inBuf, juce::MidiBuffer& midi,
                     const Snapshot& P, bool hostPlaying, double hostPpq, double hostBpm) {
    const int N = outBuf.getNumSamples(); const float f = (float) fs; const float* F = P.f;
    if (work.getNumSamples() < N) { work.setSize(2, N, false, false, true); revBuf.setSize(2, N, false, false, true); }
    // ---- objetivos de los parámetros (equivalen a los setTargetAtTime de la versión web)
    for (int p = 0; p < 4; ++p) {
        smSharp[p].t = 1.f + F[F_sharp0 + p * 2] * F[F_sharp0 + p * 2] * 40.f;
        const float md = F[F_mod0 + p * 2]; smLfoAmt[p].t = md * md * 2400.f; smFmAmt[p].t = md * md * 900.f;
        const int src = P.s[S_src0 + p]; smSrcL[p].t = src == 0 ? 1.f : 0.f; smSrcF[p].t = src == 1 ? 3.f : 0.f; smSrcP[p].t = src == 2 ? 4.f : 0.f;
    }
    smVib.t = F[F_vib] * F[F_vib] * 70.f; smDrift.t = F[F_drift] * F[F_drift] * 30.f; smWidth.t = F[F_width];
    const float t1 = em(F[F_dtA], .005f, 1.5f), t2 = em(F[F_dtB], .005f, 1.5f);
    smDt1.t = t1; smDt2.t = t2; smDmA.t = F[F_dmodA] * F[F_dmodA] * juce::jmin(.03f, t1 * .9f); smDmB.t = F[F_dmodB] * F[F_dmodB] * juce::jmin(.03f, t2 * .9f);
    smSdL.t = P.s[S_dSrc] == 0 ? 1.f : 0.f; smSdS.t = P.s[S_dSrc] == 1 ? 2.f : 0.f;
    smFb.t = F[F_fb] * 1.15f; smDry.t = std::cos(F[F_dmix] * juce::MathConstants<float>::halfPi); smWet.t = std::sin(F[F_dmix] * juce::MathConstants<float>::halfPi) * 1.1f;
    smPre.t = 1.f + F[F_drive] * F[F_drive] * 30.f; smPost.t = 1.f / (1.f + F[F_drive] * 2.2f); smVol.t = F[F_vol] * F[F_vol] * 1.1f;
    const float pt = em(F[F_pTime], .04f, 2.f); smPT1.t = pt; smPT2.t = pt * (1.f + F[F_pSpread] * .5f); smPfb.t = F[F_pFb] * .93f;
    smPWet.t = P.eOn ? F[F_pMix] * 1.2f : 0.f; smWow.t = F[F_pWow] * F[F_pWow];
    smChWet.t = P.chOn ? F[F_chMix] * 1.2f : 0.f; smPhWet.t = P.phOn ? F[F_phMix] : 0.f; smPhDry.t = P.phOn ? 1.f - F[F_phMix] * .5f : 1.f;
    if (P.fzOn) { smFzRec.t = 0; smFzFb.t = 1.f - F[F_fzFade] * .25f; smFzOut.t = F[F_fzLvl] * 1.3f; smFzRec.setTau(f, .005f); smFzFb.setTau(f, .005f); smFzOut.setTau(f, .05f); }
    else { smFzRec.t = 1; smFzFb.t = 0; smFzOut.t = 0; smFzRec.setTau(f, .05f); smFzFb.setTau(f, .25f); smFzOut.setTau(f, .25f); }
    smFzLen.t = 1.f + F[F_fzLen] * 9.f;
    const float rk = 1.f + F[F_rDrive] * F[F_rDrive] * 25.f; smRk.t = rk; smRWet.t = P.rvOn ? F[F_rMix] * 1.5f / (1.f + F[F_rDrive] * 1.2f) : 0.f;
    smRSize.t = F[F_rSize]; smInG.t = F[F_inGain] * F[F_inGain] * 4.f; smInP.t = P.s[S_inDest] == 0 ? 1.f : 0.f; smInL.t = P.s[S_inDest] == 1 ? 1.5f : 0.f;
    if (first) {
        first = false;
        for (auto* s : { &smVib, &smDrift, &smWidth, &smDmA, &smDmB, &smDt1, &smDt2, &smFb, &smDry, &smWet, &smPre, &smPost, &smVol, &smPT1, &smPT2,
                         &smPfb, &smPWet, &smWow, &smChWet, &smPhWet, &smPhDry, &smFzRec, &smFzFb, &smFzOut, &smFzLen, &smRWet, &smRk, &smRSize, &smInG, &smInP, &smInL, &smSdL, &smSdS }) s->v = s->t;
        for (int p = 0; p < 4; ++p) { smSharp[p].v = smSharp[p].t; smLfoAmt[p].v = smLfoAmt[p].t; smFmAmt[p].v = smFmAmt[p].t; smSrcL[p].v = smSrcL[p].t; smSrcF[p].v = smSrcF[p].t; smSrcP[p].v = smSrcP[p].t; }
    }
    const float holdLv[2] = { F[F_hold0] * F[F_hold0] * .9f, F[F_hold1] * F[F_hold1] * .9f };
    const float envA[2] = { P.s[S_env0] == 0 ? .004f : .55f, P.s[S_env1] == 0 ? .004f : .55f };
    const float envR[2] = { P.s[S_env0] == 0 ? .09f : 1.6f, P.s[S_env1] == 0 ? .09f : 1.6f };
    float cA[2], cR[2], cH = 1.f - std::exp(-1.f / (.08f * f));
    for (int g = 0; g < 2; ++g) { cA[g] = 1.f - std::exp(-1.f / (envA[g] * f)); cR[g] = 1.f - std::exp(-1.f / (envR[g] * f)); }
    // afinación desde los mandos
    for (int i = 0; i < 8; ++i) { auto& v = V[(size_t) i]; const float pv = F[F_tune0 + i];
        if (std::abs(pv - v.lastParam) > 1e-6f) { if (v.lastParam < 0) v.freq = em(pv, 20, 2560); v.lastParam = pv; v.target = em(pv, 20, 2560); v.glideC = 1.f - std::exp(-1.f / (.02f * f)); } }
    // pads de la interfaz
    for (int i = 0; i < 8; ++i) { const int want = pads[i].load() != 0 ? 1 : 0; if (want != padState[i]) { pressVoice(i, want != 0); padState[i] = want; } }
    // LFOs
    float la = em(F[F_lfoA], .02f, 60.f), lb = em(F[F_lfoB], .02f, 60.f); if (P.s[S_lfoSync] == 1) lb = la * juce::jmax(1.f, std::round(lb / la));
    const bool lfoMul = P.s[S_lfoMode] == 1;
    const float lpBase = em(F[F_lpF], 40, 20000), hpF = em(F[F_hpF], 20, 8000), lpQ = .5f + F[F_lpQ] * F[F_lpQ] * 17.5f, hpQ = .5f + F[F_hpQ] * F[F_hpQ] * 17.5f;
    const bool slope24 = P.s[S_fSlope] == 1; const float fModC = F[F_fMod] * F[F_fMod] * 4800.f, brF = em(F[F_bright], 300, 18000);
    const float phRate = em(F[F_phRate], .02f, 8.f), phDep = F[F_phDepth] * F[F_phDepth] * 2400.f, phQ = .5f + F[F_phRes] * F[F_phRes] * 9.f;
    const float chRate = em(F[F_chRate], .03f, 6.f), chDep = F[F_chDepth] * F[F_chDepth] * .006f;
    const float pTone = em(F[F_pTone], 400, 14000), rDamp = em(F[F_rDamp], 800, 16000);
    for (int c = 0; c < 2; ++c) { tone[c].set(0, f, pTone, .707f); rLp[c].set(0, f, rDamp, .707f); br[c].set(0, f, brF, .5f); }
    float gL[8], gR[8];
    // ---- secuenciador
    const double stepBeats = DIVB[P.s[S_div]]; const int L = LENS[P.s[S_len]];
    const int syncMode = P.s[S_seqSync]; const bool useHost = syncMode == 1, useMidi = syncMode == 2;
    bool running = useMidi ? (clockIn.running && clockIn.ticks >= 0) : (useHost ? hostPlaying : P.run);
    const double bpm = useMidi ? clockIn.bpm : (useHost ? (hostBpm > 0 ? hostBpm : 120.0) : (10.0 + F[F_bpm] * 170.0));
    const double stepSamples = stepBeats * 60.0 / bpm * fs; bpmNow = bpm; clockMode = syncMode;
    if (mutateReq.exchange(false)) { evolve(P); evolve(P); }
    const double seqInc = useMidi ? 0.0 : 1.0 / stepSamples;
    if (running && !wasRunning && !useMidi) { intPos = 0; lastIdx = -1000000; }
    if (!running && wasRunning) { uiStep = -1; for (auto& v : V) v.seqLeft = 0; }
    wasRunning = running;
    double seqPos = useMidi ? clockIn.beats(absClock) / stepBeats : (useHost ? hostPpq / stepBeats : intPos);

    auto mit = midi.cbegin(); const auto mend = midi.cend();
    auto* outL = work.getWritePointer(0); auto* outR = work.getWritePointer(1);
    const float* inL = inBuf && inBuf->getNumChannels() > 0 ? inBuf->getReadPointer(0) : nullptr;
    const float* inR = inBuf && inBuf->getNumChannels() > 1 ? inBuf->getReadPointer(1) : inL;
    float inPeak = 0; const float twoPi = juce::MathConstants<float>::twoPi;

    for (int n = 0; n < N; ++n) {
        while (mit != mend && (*mit).samplePosition <= n) {
            const auto msg = (*mit).getMessage(); ++mit;
            if (clockIn.handle(msg, absClock + n, fs)) {
                if (useMidi) {
                    if (clockIn.started) { clockIn.started = false; lastIdx = -1000000; }
                    const bool r = clockIn.running && clockIn.ticks >= 0;
                    if (!r && running) { uiStep = -1; for (auto& v : V) v.seqLeft = 0; }
                    running = r; wasRunning = r;
                    if (r) seqPos = (double) clockIn.ticks / 24.0 / stepBeats;
                }
                continue;
            }
            handleMidi(msg, P);
        }
        if (running) {
            const long idx = (long) std::floor(seqPos);
            if (idx != lastIdx && seqPos >= 0) { lastIdx = idx; const int s = (int) (((idx % L) + L) % L); uiStep = s; playStep(s, P, stepSamples); }
            seqPos += seqInc;
        }
        if ((n & 15) == 0) {
            const float w = smWidth.v;
            for (int i = 0; i < 8; ++i) { const float x = (w * PANS[i] + 1.f) * .5f; gL[i] = std::cos(x * juce::MathConstants<float>::halfPi); gR[i] = std::sin(x * juce::MathConstants<float>::halfPi); }
        }
        // hyper LFO
        lfoPhA += la / fs; if (lfoPhA >= 1) lfoPhA -= 1; lfoPhB += lb / fs; if (lfoPhB >= 1) lfoPhB -= 1;
        const float ta = 1.f - 4.f * std::abs((float) lfoPhA - .5f), tb = 1.f - 4.f * std::abs((float) lfoPhB - .5f);
        const float lout = lfoMul ? ta * tb : .5f * ta + .5f * tb;
        vibPh += 5.4 / fs; if (vibPh >= 1) vibPh -= 1; const float vib = std::sin(twoPi * (float) vibPh) * smVib.tick();
        const float drift = smDrift.tick();
        // filtros que modula el LFO (cada 16 muestras)
        if ((n & 15) == 0) {
            const float lf = lpBase * std::exp2(lout * fModC / 1200.f);
            const float phm = std::exp2(phDep * std::sin(twoPi * (float) phPh) / 1200.f);
            for (int c = 0; c < 2; ++c) { lp1[c].set(0, f, lf, lpQ); lp2[c].set(0, f, slope24 ? lf : 20000.f, .5f); hp1[c].set(1, f, hpF, hpQ); hp2[c].set(1, f, slope24 ? hpF : 10.f, .5f);
                for (int a = 0; a < 6; ++a) aps[c][a].set(2, f, APF[a] * phm, phQ); }
        }
        // voces
        float sL = 0, sR = 0, newPair[4] = { 0, 0, 0, 0 };
        for (int i = 0; i < 8; ++i) {
            auto& v = V[(size_t) i]; const int p = i >> 1, g = i >> 2;
            const float lfoAmt = smLfoAmt[p].v * smSrcL[p].v, fmAmt = smFmAmt[p].v;
            v.freq += (v.target - v.freq) * v.glideC;
            v.dph += v.dHz / fs; if (v.dph >= 1) v.dph -= 1;
            const float cents = vib + drift * std::sin(twoPi * (float) v.dph) + bendCents + lfoAmt * lout;
            float hz = v.freq * std::exp2(cents / 1200.f) + fmAmt * (smSrcF[p].v * prevTap + smSrcP[p].v * pairOut[p ^ 1]);
            hz = juce::jlimit(-20000.f, 20000.f, hz);
            v.ph += hz / fs; v.ph -= std::floor(v.ph);
            const float tri = 1.f - 4.f * std::abs((float) v.ph - .5f);
            const float k = juce::jmax(.05f, smSharp[p].v); const float sh = std::tanh(k * tri) / std::tanh(k);
            const bool on = v.held > 0 || v.seqLeft > 0; if (v.seqLeft > 0) --v.seqLeft;
            const float tgt = on ? 1.f : holdLv[g]; v.amp += (tgt - v.amp) * (on ? cA[g] : (v.amp > tgt ? cR[g] : cH));
            const float o = sh * v.amp; v.out = o; newPair[p] += o;
            sL += o * gL[i] * .13f; sR += o * gR[i] * .13f;
        }
        for (int p = 0; p < 4; ++p) { pairOut[p] = newPair[p]; smSharp[p].tick(); smLfoAmt[p].tick(); smFmAmt[p].tick(); smSrcL[p].tick(); smSrcF[p].tick(); smSrcP[p].tick(); }
        // brillo + filtros
        sL = hp2[0].tick(hp1[0].tick(lp2[0].tick(lp1[0].tick(br[0].tick(sL)))));
        sR = hp2[1].tick(hp1[1].tick(lp2[1].tick(lp1[1].tick(br[1].tick(sR)))));
        // entrada de audio
        float xin = 0; if (inL) { const float a = (inL[n] + inR[n]) * .5f; inPeak = juce::jmax(inPeak, std::abs(a)); xin = inHp.tick(a * smInG.tick()); }
        const float inLira = xin * smInL.tick(), inPed = xin * smInP.tick(); sL += inLira; sR += inLira;
        // retardo modulado
        const float msrc = lout * smSdL.tick() + prevTap * smSdS.tick();
        const float dt1 = (smDt1.tick() + smDmA.tick() * msrc) * f, dt2 = (smDt2.tick() + smDmB.tick() * msrc) * f;
        const float r1 = d1.read(dt1), r2 = d2.read(dt2), fbg = smFb.tick();
        const float f1 = tanhN(fbLp[0].tick(r1), 1.6f) * fbg, f2 = tanhN(fbLp[1].tick(r2), 1.6f) * fbg;
        const float mono = (sL + sR) * .5f; d1.push(mono + f2); d2.push(mono + f1); prevTap = .5f * (r1 + r2);
        const float dry = smDry.tick(), wet = smWet.tick();
        float L1 = sL * dry + r1 * wet, R1 = sR * dry + r2 * wet;
        // distorsión
        const float pre = smPre.tick(), post = smPost.tick(), t1n = std::tanh(1.f);
        L1 = std::tanh(juce::jlimit(-1.f, 1.f, L1 * pre)) / t1n * post; R1 = std::tanh(juce::jlimit(-1.f, 1.f, R1 * pre)) / t1n * post;
        L1 += inPed; R1 += inPed;
        // coro
        chPh += chRate / fs; if (chPh >= 1) chPh -= 1; const float cl = std::sin(twoPi * (float) chPh) * chDep, chw = smChWet.tick();
        const float cLr = chL.read((.012f + cl) * f), cRr = chR.read((.018f - cl) * f); chL.push(L1); chR.push(R1);
        L1 += cLr * chw; R1 += cRr * chw;
        // phaser
        phPh += phRate / fs; if (phPh >= 1) phPh -= 1; const float phw = smPhWet.tick(), phd = smPhDry.tick();
        { float a = L1, b = R1; for (int k = 0; k < 6; ++k) { a = aps[0][k].tick(a); b = aps[1][k].tick(b); } L1 = L1 * phd + a * phw; R1 = R1 * phd + b * phw; }
        // eco (ping-pong con wow)
        wowPh += .37 / fs; if (wowPh >= 1) wowPh -= 1; fltPh += 5.7 / fs; if (fltPh >= 1) fltPh -= 1;
        const float wv = smWow.tick(), wow = wv * .006f * std::sin(twoPi * (float) wowPh) + wv * .0006f * std::sin(twoPi * (float) fltPh);
        const float ea = pL.read((smPT1.tick() + wow) * f), eb = pR.read((smPT2.tick() + wow) * f), efb = smPfb.tick(), ew = smPWet.tick();
        pL.push((L1 + R1) * .5f * (P.eOn ? 1.f : 0.f) + tone[1].tick(eb) * efb); pR.push(tone[0].tick(ea) * efb);
        L1 += ea * ew; R1 += eb * ew;
        // congelador
        const float flen = smFzLen.tick() * f, fa = fzL.read(flen), fb2 = fzR.read(flen), rec = smFzRec.tick(), ffb = smFzFb.tick(), fo = smFzOut.tick();
        fzL.push(L1 * rec + fa * ffb); fzR.push(R1 * rec + fb2 * ffb); L1 += fa * fo; R1 += fb2 * fo;
        outL[n] = L1; outR[n] = R1;
        if (!inL) smInG.tick();
    }
    if (!useHost && !useMidi) intPos = seqPos;
    absClock += N; runningNow = running;
    while (mit != mend) { handleMidi((*mit).getMessage(), P); ++mit; }
    inLevel = inPeak;
    rev.set(smRSize.v, 1.f + smRSize.v * 7.f, 20000.f); for (int i = 0; i < 16 && i < N; ++i) smRSize.tick();
    auto* oL = outBuf.getWritePointer(0); auto* oR = outBuf.getNumChannels() > 1 ? outBuf.getWritePointer(1) : nullptr;
    const float att = 1.f - std::exp(-1.f / (.003f * f)), rel = 1.f - std::exp(-1.f / (.25f * f));
    const float thr = juce::Decibels::decibelsToGain(-12.f), mk = juce::Decibels::decibelsToGain(6.f);
    int sc = 0;
    for (int n = 0; n < N; ++n) {
        const float k = juce::jmax(.05f, smRk.tick()), rw = smRWet.tick(), vol = smVol.tick(), tk = std::tanh(k);
        float rl, rr2; rev.tick(outL[n], outR[n], rl, rr2);
        float L1 = outL[n] + rLp[0].tick(std::tanh(k * rl) / tk) * rw, R1 = outR[n] + rLp[1].tick(std::tanh(k * rr2) / tk) * rw;
        L1 *= vol; R1 *= vol;
        const float lv = juce::jmax(std::abs(L1), std::abs(R1)); envF += (lv - envF) * (lv > envF ? att : rel);
        float gr = 1.f; if (envF > thr) { const float over = envF / thr; gr = std::pow(over, 1.f / 14.f - 1.f); }
        L1 = std::tanh(L1 * gr * mk); R1 = std::tanh(R1 * gr * mk);
        if (!std::isfinite(L1) || !std::isfinite(R1)) { L1 = R1 = 0; d1.clear(); d2.clear(); pL.clear(); pR.clear(); fzL.clear(); fzR.clear(); rev.clear(); chL.clear(); chR.clear(); for (int c2 = 0; c2 < 2; ++c2) { br[c2].reset(); lp1[c2].reset(); lp2[c2].reset(); hp1[c2].reset(); hp2[c2].reset(); tone[c2].reset(); rLp[c2].reset(); for (auto& a : aps[c2]) a.reset(); fbLp[c2].z = 0; } inHp.reset(); for (auto& v : V) if (!std::isfinite(v.freq)) v.freq = v.target; }
        oL[n] = L1; if (oR) oR[n] = R1;
        if ((n & 1) == 0) { int s1, z1, s2, z2; scopeFifo.prepareToWrite(1, s1, z1, s2, z2); if (z1 > 0) { scopeBuf[(size_t) s1] = (L1 + R1) * .5f; scopeFifo.finishedWrite(1); } ++sc; }
    }
    for (int i = 0; i < 8; ++i) lit[i] = (V[(size_t) i].held > 0 || V[(size_t) i].seqLeft > 0) ? 1 : 0;
}

} // namespace lira
