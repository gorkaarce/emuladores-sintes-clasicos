#include "Engine.h"

namespace acida {

static const int EDIV[6] = { 1, 2, 3, 4, 6, 8 };
static inline float blep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}

Engine::Engine() { for (auto& p : pats) { for (auto& s : p.st) s = 0; p.len = 16; } }

void Engine::prepare(double sr, int) {
    fs = sr; const float f = (float) fs;
    eL.init((int) (fs * 3.0)); eR.init((int) (fs * 3.0));
    for (auto* s : { &smDry, &smWet, &smSend, &smEWet, &smEfb, &smVol, &smInG }) s->setTau(f, .02f);
    smDt.setTau(f, .05f);
    eF1.set(f, 3500); eF2.set(f, 3500); inHp.set(f, 90); // (inHp se reconfigura abajo como paso alto)
    { const float w = juce::MathConstants<float>::twoPi * 90.f / f, c = std::cos(w), al = std::sin(w) / (2 * .707f), a0 = 1 + al;
      inHp.b0 = (1 + c) / 2 / a0; inHp.b1 = -(1 + c) / a0; inHp.b2 = inHp.b0; inHp.a1 = -2 * c / a0; inHp.a2 = (1 - al) / a0; }
    ph = 0; gate = false; amp = vl = meg = ae = sw = af = hp = y = dx = dy = 0; for (auto& z : s4) z = 0;
    wasRunning = false; offAt = -1; sampleClock = 0; held.clear(); previewOffAt = -1; envF = 0;
}

void Engine::noteOn(int note, bool acc, bool leg, const Params& P) {
    const float tuneSt = std::round((P.tune - .5f) * 24.f * 10.f) / 10.f;
    lt = std::log(440.f * std::exp2(((float) note + tuneSt - 69.f) / 12.f));
    if (!leg || !gate) {
        lf = lt; meg = 1.f; const float T60 = acc ? .2f : .2f * std::pow(12.5f, P.dec);
        megC = std::exp(-1.f / ((float) fs * T60 / 6.9f)); vl = 1.f; af = acc ? 1.f : 0.f; if (acc) ae = 1.f;
    } else if (acc) { ae = 1.f; af = 1.f; }
    gate = true;
}

void Engine::playStep(long a, const Params& P, double sd) {
    auto& cur = pats[slot.load()];
    if (a % juce::jmax(1, cur.len.load()) == 0) { const int pd = pending.exchange(-1); if (pd >= 0) { slot = pd; patChanged = true; } }
    auto& pat = pats[slot.load()]; const int L = juce::jmax(1, pat.len.load()); const int i = (int) (a % L);
    const Step st = Step::unpack(pat.st[i]); uiStep = i;
    if (st.t == NOTE) {
        const int note = 36 + P.transpose + transposeLive.load() + st.n + 12 * ((int) st.u - (int) st.d);
        noteOn(note, st.a, prevSlide, P);
        if (!st.s) { int k = 0; while (k < L - 1 && Step::unpack(pat.st[(i + 1 + k) % L]).t == TIE) ++k; offAt = sampleClock + (long) ((k + .55) * sd); }
        else offAt = -1;
        prevSlide = st.s;
    } else if (st.t == REST) { if (prevSlide) noteOff(); prevSlide = false; }
    if (i == L - 1 && P.evo > 0 && rnd.nextFloat() < P.evo) evolve(P);
}

static int pickScale(int sc, juce::Random& r) { return SCALES[sc][r.nextInt(scaleLen(sc))]; }

void Engine::evolve(const Params& P) {
    auto& pat = pats[slot.load()]; const int L = juce::jmax(1, pat.len.load()); const int n = 1 + rnd.nextInt(2);
    for (int j = 0; j < n; ++j) {
        const int idx = rnd.nextInt(L); Step s = Step::unpack(pat.st[idx]); const float r = rnd.nextFloat();
        if (r < .4f) { s.t = NOTE; s.n = pickScale(P.scale, rnd); }
        else if (r < .55f) s.a = !s.a; else if (r < .7f) s.s = !s.s;
        else if (r < .82f) { s.u = s.u ? false : rnd.nextFloat() < .6f; if (s.u) s.d = false; }
        else if (r < .92f) s.t = s.t == NOTE ? REST : NOTE; else s.t = TIE;
        pat.st[idx] = s.pack();
    }
    Step s0 = Step::unpack(pat.st[0]); if (s0.t != NOTE) { s0.t = NOTE; s0.n = 0; pat.st[0] = s0.pack(); }
    patChanged = true;
}

void Engine::mutate(Pattern& pat, int sc, juce::Random& r) {
    const int L = pat.len.load();
    for (int i = 0; i < L; ++i) { Step s = Step::unpack(pat.st[i]); const float x = r.nextFloat();
        if (x < .12f) { s.t = NOTE; s.n = pickScale(sc, r); } else if (x < .2f) s.a = !s.a; else if (x < .27f) s.s = !s.s;
        else if (x < .32f) { s.u = !s.u; s.d = false; } else if (x < .36f) s.t = s.t == REST ? NOTE : REST;
        pat.st[i] = s.pack(); }
}

void Engine::generate(Pattern& pat, int sc, float d, float c, juce::Random& r) {
    for (int i = 0; i < 16; ++i) { Step s; const float x = r.nextFloat();
        if (i == 0 || x < d) { s.t = NOTE; s.n = r.nextFloat() < .35f ? 0 : pickScale(sc, r);
            if (r.nextFloat() < c * .35f) s.u = true; else if (r.nextFloat() < c * .2f) s.d = true;
            s.a = r.nextFloat() < c * .45f; s.s = r.nextFloat() < c * .35f; }
        else if (x < d + .12f) s.t = TIE;
        pat.st[i] = s.pack(); }
}

void Engine::process(juce::AudioBuffer<float>& outBuf, const juce::AudioBuffer<float>* inBuf, juce::MidiBuffer& midi, const Params& P,
                     bool hostPlaying, double hostPpq, double hostBpm) {
    const int N = outBuf.getNumSamples(); const float f = (float) fs, dt = 1.f / f;
    // coeficientes de la voz
    const float k = juce::jmin(3.92f, std::pow(P.res, .85f) * 4.05f), tauS = .004f + P.res * .07f;
    const float base = 55.f * std::exp2(P.cut * 6.3f) * std::exp2(-P.env * 1.3f), eo = P.env * 4.8f;
    const float glC = std::exp(-dt / .022f), atC = std::exp(-dt / .0012f), vegC = std::exp(-dt / 1.4f), relC = std::exp(-dt / .006f);
    const float aeC = std::exp(-dt / (.2f / 6.9f)), hpA = 1.f - std::exp(-juce::MathConstants<float>::twoPi * 150.f * dt), swA = dt / tauS;
    // secuenciador
    const bool useHost = P.syncMode == 1, useMidi = P.syncMode == 2;
    bool running = useMidi ? (clockIn.running && clockIn.ticks >= 0) : (useHost ? hostPlaying : P.run);
    const double bpm = useMidi ? clockIn.bpm : (useHost ? (hostBpm > 0 ? hostBpm : 120.0) : (double) P.bpm);
    bpmNow = bpm;
    const double sd = 60.0 / bpm / 4.0 * fs, inc = useMidi ? 0.0 : 1.0 / sd;
    double pos = useMidi ? clockIn.beats(absClock) * 4.0 : (useHost ? hostPpq * 4.0 : intPos);
    if (!useMidi) {
        if (running && !wasRunning) { if (useHost) nextIdx = (long) std::ceil(pos - 1e-6); else { intPos = pos = 0; nextIdx = 0; } prevSlide = false; }
        if (!running && wasRunning) { noteOff(); offAt = -1; uiStep = -1; }
        if (running && useHost && (pos < (double) nextIdx - 2.0 || pos > (double) nextIdx + 2.0)) nextIdx = (long) std::ceil(pos - 1e-6);
        wasRunning = running;
    }
    // pedales: objetivos
    const float kD = 1.f + P.drive * P.drive * 30.f, o = .25f, tO = std::tanh(o), nD = std::tanh(kD + o) - tO, mD = std::tanh(-kD + o) - tO;
    dTone.set(f, em(P.tone, 700, 9000));
    smWet.t = P.dOn ? P.dlev * 1.2f : 0.f; smDry.t = P.dOn ? 0.f : 1.f;
    smDt.t = (float) juce::jmin(2.9, EDIV[juce::jlimit(0, 5, (int) (P.etime * 5.99f))] * sd / fs) * f;
    smEfb.t = P.efb * .85f; smSend.t = P.eOn ? 1.f : 0.f; smEWet.t = P.emix * 1.2f; smVol.t = P.vol * P.vol * 1.4f; smInG.t = P.inGain * P.inGain * 4.f;
    const float att = 1.f - std::exp(-1.f / (.002f * f)), rel = 1.f - std::exp(-1.f / (.12f * f)), thr = juce::Decibels::decibelsToGain(-3.f);
    const float* inL = inBuf && inBuf->getNumChannels() > 0 ? inBuf->getReadPointer(0) : nullptr;
    const float* inR = inBuf && inBuf->getNumChannels() > 1 ? inBuf->getReadPointer(1) : inL;
    auto* oL = outBuf.getWritePointer(0); auto* oR = outBuf.getNumChannels() > 1 ? outBuf.getWritePointer(1) : nullptr;
    auto mit = midi.cbegin(); const auto mend = midi.cend(); float inPeak = 0;
    { const int pn = previewNote.exchange(-1); if (pn >= 0) { noteOn(pn, false, false, P); previewOffAt = (int) (fs * .18); } }

    for (int n = 0; n < N; ++n) {
        while (mit != mend && (*mit).samplePosition <= n) {
            const auto m = (*mit).getMessage(); ++mit;
            if (clockIn.handle(m, absClock + n, fs)) {
                if (useMidi && clockIn.started) { clockIn.started = false; nextIdx = 0; prevSlide = false; }
                continue;
            }
            if (m.isNoteOn()) {
                if (P.midiMode == 1) { transposeLive = juce::jlimit(-12, 12, m.getNoteNumber() - 48); continue; }
                const bool leg = !held.empty(); held.push_back(m.getNoteNumber()); noteOn(m.getNoteNumber(), m.getVelocity() >= 100, leg, P);
            } else if (m.isNoteOff()) {
                if (P.midiMode == 1) continue;
                auto it = std::find(held.begin(), held.end(), m.getNoteNumber()); if (it == held.end()) continue; held.erase(it);
                if (!held.empty()) noteOn(held.back(), false, true, P); else noteOff();
            } else if (m.isAllNotesOff() || m.isAllSoundOff()) { held.clear(); noteOff(); }
        }
        if (useMidi) {
            const bool r = clockIn.running && clockIn.ticks >= 0;
            if (!r && wasRunning) { noteOff(); offAt = -1; uiStep = -1; }
            running = wasRunning = r;
            if (r) pos = clockIn.beats(absClock + n) * 4.0;
        }
        if (running) {
            while (true) { const double trig = (double) nextIdx + ((nextIdx & 1) ? P.swing * .5 : 0.0); if (pos < trig) break; playStep(nextIdx, P, sd); ++nextIdx; }
            pos += inc;
        }
        if (offAt >= 0 && sampleClock >= offAt) { noteOff(); offAt = -1; }
        if (previewOffAt >= 0 && --previewOffAt < 0 && held.empty() && !running) noteOff();
        ++sampleClock;
        // ---- voz (diente de sierra con BLEP, filtro escalera de 4 polos con paso alto en el lazo)
        lf = lt + (lf - lt) * glC; const float fr = std::exp(lf), pinc = fr * dt;
        ph += pinc; if (ph >= 1.0) ph -= 1.0;
        const float sv = 2.f * (float) ph - 1.f - blep((float) ph, pinc);
        const float x = P.wave ? std::tanh(5.f * (sv + .12f)) : sv;
        meg *= megC; ae *= aeC; sw += (ae * P.acc - sw) * swA;
        if (gate) { vl *= vegC; amp = vl + (amp - vl) * atC; } else amp *= relC;
        float fc = base * std::exp2(eo * meg * (1.f + af * P.acc * .3f) + sw * 2.6f); fc = juce::jlimit(15.f, f * .42f, fc);
        const float g = std::tan(juce::MathConstants<float>::pi * fc / f), G = g / (1.f + g);
        hp += (y - hp) * hpA; const float fb = y - hp;
        float u = std::tanh(x * (1.f + k * .55f) - k * fb), y3 = 0;
        for (int j = 0; j < 4; ++j) { const float v = (u - s4[j]) * G, yy = v + s4[j]; s4[j] = yy + v; u = j == 0 ? std::tanh(yy) : yy; if (j == 2) y3 = yy; }
        y = .72f * u + .28f * y3;
        const float vo = y * amp * (1.f + af * P.acc * .9f); const float dc = vo - dx + .995f * dy; dx = vo; dy = dc;
        float sig = dc * .42f;
        if (!std::isfinite(sig)) { sig = 0; y = hp = 0; for (auto& z : s4) z = 0; dx = dy = 0; }
        // entrada de audio
        if (inL) { const float a = (inL[n] + inR[n]) * .5f; inPeak = juce::jmax(inPeak, std::abs(a)); sig += inHp.tick(a * smInG.tick()); }
        // distorsión
        const float xs = juce::jlimit(-1.f, 1.f, sig), yS = std::tanh(kD * xs + o) - tO, shp = yS > 0 ? yS / nD : -yS / mD;
        const float dOut = sig * smDry.tick() + dTone.tick(shp) * smWet.tick();
        // delay ping-pong
        const float dtS = smDt.tick(), a1 = eL.read(dtS), a2 = eR.read(dtS), efb = smEfb.tick();
        eL.push(dOut * smSend.tick() + eF2.tick(a2) * efb); eR.push(eF1.tick(a1) * efb);
        const float ew = smEWet.tick(), vol = smVol.tick();
        float L = (dOut + a1 * ew) * vol, R = (dOut + a2 * ew) * vol;
        // limitador
        const float lv = juce::jmax(std::abs(L), std::abs(R)); envF += (lv - envF) * (lv > envF ? att : rel);
        if (envF > thr) { const float gr = std::pow(envF / thr, 1.f / 20.f - 1.f); L *= gr; R *= gr; }
        L = juce::jlimit(-1.f, 1.f, L); R = juce::jlimit(-1.f, 1.f, R);
        if (!std::isfinite(L) || !std::isfinite(R)) { L = R = 0; eL.clear(); eR.clear(); }
        oL[n] = L; if (oR) oR[n] = R;
        if ((n & 1) == 0) { int s1, z1, s2, z2; scopeFifo.prepareToWrite(1, s1, z1, s2, z2); if (z1 > 0) { scopeBuf[(size_t) s1] = (L + R) * .5f; scopeFifo.finishedWrite(1); } }
    }
    while (mit != mend) ++mit;
    if (!useHost && !useMidi) intPos = pos;
    absClock += N; playingNow = running;
    inLevel = inPeak;
}

} // namespace acida
