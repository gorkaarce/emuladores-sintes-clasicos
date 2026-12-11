#include "Engine.h"
#include "Presets.h"

namespace cristal {

static float SIN[4097];
static bool sinInit = [] { for (int i = 0; i <= 4096; ++i) SIN[i] = (float) std::sin((double) i / 4096.0 * juce::MathConstants<double>::twoPi); return true; }();
static inline double sn(double p) { p -= std::floor(p); const double x = p * 4096.0; const int i = (int) x; return SIN[i] + (SIN[i + 1] - SIN[i]) * (x - i); }
static const double PMS[8] = { 0, .07, .14, .25, .45, .8, 1.4, 3 };
static const double AMS[4] = { 0, 6, 14, 30 };
static const int DIVS[6] = { 1, 2, 3, 4, 6, 8 };
enum { EV_ON = 1, EV_OFF = 2 };

void Engine::prepare(double sr, int) {
    fs = sr; const float f = (float) fs;
    for (auto& v : V) v = Voice {};
    cL.init((int) (fs * .1)); cR.init((int) (fs * .1)); dL.init((int) (fs * 3.1)); dR.init((int) (fs * 3.1));
    dF1.set(f, 4500, .7f); dF2.set(f, 4500, .7f); rev.prepare(fs); rev.clear(); irKey = -1;
    for (auto* s : { &smChW, &smDS, &smDfb, &smRS, &smVol }) s->setTau(f, .03f); smDt.setTau(f, .03f);
    lim.prepare(f, .002f, .15f); lim.setParams(-4.f, 20.f);
    for (auto& e : ev) e.used = false; nEv = 0; for (auto& h : held) h = 0; susQ.clear(); susSeq.clear();
    wasRunning = false; intPos = 0; nextIdx = 0; absClock = 0;
    { const juce::SpinLock::ScopedLockType l(lock); if (hasPending) { P0 = pending; hasPending = false; } } prepPatch();
}

void Engine::prepPatch() {
    const auto& a = ALGS[juce::jlimit(1, 32, P0.alg) - 1];
    for (int i = 0; i < 7; ++i) { nm[i] = a.nm[i]; for (int k = 0; k < 6; ++k) mods[i][k] = a.mods[i][k]; isCar[i] = false; }
    nc = a.nc; for (int k = 0; k < nc; ++k) { car[k] = a.car[k]; isCar[car[k]] = true; }
    fbT = a.fbT; fbF = a.fbF; fbA = P0.fb ? std::pow(2.0, P0.fb - 7) * .55 : 0.0; norm = 1.0 / std::sqrt((double) nc);
}

int Engine::degNote(int d, const Params& P) const {
    const auto& s = SCALES[juce::jlimit(0, NUM_SCALES - 1, P.scale)]; const int L = s.n;
    return 12 * (P.oct + 1) + P.root + s.deg[((d % L) + L) % L] + 12 * (int) std::floor((double) d / L);
}

static double opInc(const Op& op, double base, double fs) {
    return (op.fx ? std::pow(10.0, op.c % 4) * std::pow(10.0, op.f / 100.0) : base * (op.c == 0 ? .5 : op.c) * (1 + op.f / 100.0) * std::pow(2.0, op.d * .0011)) / fs;
}

void Engine::on(int id, int note, float vel) {
    Voice* v = nullptr; for (auto& x : V) if (!x.act) { v = &x; break; }
    if (!v) { v = &V[0]; for (auto& x : V) if (x.age < v->age) v = &x; }
    const bool fresh = !v->act; v->act = true; v->id = id; v->note = note; v->vel = vel; v->gate = true; v->age = ++ageC; v->t = 0; v->lfoD = P0.dly ? 0.f : 1.f;
    for (int i = 1; i <= 6; ++i) { v->st[i] = 0; if (fresh) { v->lv[i] = P0.ops[i - 1].L[3]; v->am[i] = 0; v->ph[i] = 0; } }
    v->fb0 = v->fb1 = 0;
}
void Engine::off(int id) { for (auto& v : V) if (v.act && v.gate && v.id == id) { v.gate = false; for (int i = 1; i <= 6; ++i) v.st[i] = 4; } }

void Engine::env(Voice& v, double dt, const Params& P) {
    bool alive = false; const double dm = (P.mdec - .5) * 30;
    auto spd = [](double R, bool up) { return 3.2 * std::pow(2.0, R * .145) * (up ? 4 : 1); };
    for (int i = 1; i <= 6; ++i) {
        const auto& op = P0.ops[i - 1]; int st = v.st[i]; const double rs = op.rs * juce::jmax(0, v.note - 36) / 12.0 * 2.2;
        if (st < 3 || st == 4) {
            const int idx = st == 4 ? 3 : st; double R = op.R[idx] + rs + (idx > 0 ? -dm : 0); R = juce::jlimit(0.0, 99.0, R);
            const double T = idx == 2 ? op.L[2] + juce::jmax(0, op.L[1] - op.L[2]) * P.msus : op.L[idx]; const bool up = T > v.lv[i]; const double sp = spd(R, up) * dt;
            if (up) { v.lv[i] = juce::jmin(T, v.lv[i] + sp); if (v.lv[i] >= T && st < 3) st++; }
            else { v.lv[i] = juce::jmax(T, v.lv[i] - sp); if (v.lv[i] <= T) { if (st < 3) st++; else st = 5; } }
            v.st[i] = st;
        }
        double ol = op.on ? op.ol : 0; if (!isCar[i]) ol += (P.mbr - .5) * 28; ol = juce::jlimit(0.0, 99.0, ol);
        const double lfoA = (1 - lu) * (P0.amd / 99.0) * AMS[juce::jlimit(0, 3, op.ams)];
        const double db = (99 - v.lv[i]) * .75 + (99 - ol) * .75 + op.vs / 7.0 * (1 - v.vel) * 26 + lfoA * v.lfoD;
        v.at[i] = ol <= 0 || v.lv[i] <= 0 ? 0 : std::pow(10.0, -db / 20);
        if (isCar[i] && v.st[i] < 5 && v.at[i] > .0003) alive = true;
    }
    if (!v.gate && !alive) v.act = false;
}

void Engine::addEv(double at, int type, int id, int note, float vel) {
    for (auto& e : ev) if (!e.used) { e = { at, type, id, note, vel, true }; ++nEv; return; }
}

void Engine::evolve(const Params& P, juce::Random& r) {
    const int L = seq.len, top = SCALES[juce::jlimit(0, NUM_SCALES - 1, P.scale)].n * 2; const int n = 1 + r.nextInt(2);
    static const int steps[4] = { -2, -1, 1, 2 }; static const float vs[3] = { .5f, .75f, 1 }; static const float gs[4] = { .3f, .6f, 1, 1.6f };
    for (int j = 0; j < n; ++j) { const int i = r.nextInt(juce::jmax(1, L)); const float x = r.nextFloat();
        if (x < .5f) { if (seq.d[i] < 0) seq.d[i] = r.nextInt(top); else seq.d[i] = juce::jlimit(0, top, seq.d[i] + steps[r.nextInt(4)]); }
        else if (x < .65f) seq.d[i] = seq.d[i] < 0 ? r.nextInt(top) : -1;
        else if (x < .82f) seq.v[i] = vs[r.nextInt(3)]; else seq.g[i] = gs[r.nextInt(4)]; }
    seqChanged = true;
}

void Engine::schedStep(long a, const Params& P, double sd, double at) {
    const int L = juce::jmax(1, seq.len.load()), i = (int) (a % L), d = seq.d[i];
    const double T = at + ((a & 1) ? P.swing * .5 * sd : 0.0) + (rnd.nextDouble() - .5) * P.hum * .012 * fs;
    if (d >= 0 && rnd.nextFloat() <= P.prob) {
        const int id = nid++; const float vel = cl01(seq.v[i] + (rnd.nextFloat() - .5f) * P.hum * .5f);
        addEv(juce::jmax(at, T), EV_ON, id, degNote(d, P), vel);
        if (sustain) susSeq.push_back(id); else addEv(T + sd * seq.g[i], EV_OFF, id, 0, 0);
    }
    uiStep = i;
    if (i == L - 1 && P.evo > 0 && rnd.nextFloat() < P.evo) evolve(P, rnd);
}

void Engine::process(juce::AudioBuffer<float>& out, juce::MidiBuffer& midi, const Params& P, bool hostPlaying, double hostPpq, double hostBpm) {
    const int N = out.getNumSamples(); const float f = (float) fs; const double dt = 1.0 / fs;
    { const juce::SpinLock::ScopedTryLockType l(lock); if (l.isLocked() && hasPending) { P0 = pending; hasPending = false; prepPatch(); } }
    if (panicReq.exchange(false)) { for (auto& v : V) v.act = false; for (auto& e : ev) e.used = false; nEv = 0; for (auto& h : held) h = 0; susQ.clear(); susSeq.clear(); }
    // secuenciador
    const bool useHost = P.syncMode == 1, useMidi = P.syncMode == 2; const double div = DIVS_B[juce::jlimit(0, 3, P.divIdx)];
    bool running = useMidi ? (clockIn.running && clockIn.ticks >= 0) : (useHost ? hostPlaying : P.run);
    const double bpm = useMidi ? clockIn.bpm : (useHost ? (hostBpm > 0 ? hostBpm : 120.0) : (double) P.bpm);
    bpmNow = bpm; const double sd = 60.0 / bpm * div * fs, inc = useMidi ? 0.0 : 1.0 / sd;
    double pos = useMidi ? clockIn.beats(absClock) / div : (useHost ? hostPpq / div : intPos);
    auto stopAll = [&] { uiStep = -1; for (auto& e : ev) if (e.used && e.type == EV_ON) e.used = false; for (auto& v : V) if (v.gate) off(v.id); };
    if (!useMidi) {
        if (running && !wasRunning) { if (useHost) nextIdx = (long) std::ceil(pos - 1e-6); else { intPos = pos = 0; nextIdx = 0; } }
        if (!running && wasRunning) stopAll();
        if (running && useHost && (pos < (double) nextIdx - 2.0 || pos > (double) nextIdx + 2.0)) nextIdx = (long) std::ceil(pos - 1e-6);
        wasRunning = running;
    }
    // notas desde la interfaz
    auto liveOn = [&](int m, float vel) { m = juce::jlimit(0, 127, m); if (held[(size_t) m]) { off(held[(size_t) m]); held[(size_t) m] = 0; }
        const int id = nid++; held[(size_t) m] = id; on(id, m, vel); heldMask[m / 32] |= (1 << (m % 32)); };
    auto liveOff = [&](int m, bool force) { m = juce::jlimit(0, 127, m); const int id = held[(size_t) m]; if (!id) return;
        if (sustain && !force) { susQ.push_back(m); return; } held[(size_t) m] = 0; off(id); heldMask[m / 32] &= ~(1 << (m % 32)); };
    auto setSus = [&](bool s) { if (s == sustain) return; sustain = s; if (!s) { for (int m : susQ) liveOff(m, true); susQ.clear(); for (int id : susSeq) off(id); susSeq.clear(); } };
    { int s1, z1, s2, z2; noteFifo.prepareToRead(noteFifo.getNumReady(), s1, z1, s2, z2);
      auto h = [&](int c) { const int m = c / 1000; const int v = c % 1000; if (v > 0) liveOn(m, (float) v / 100.f); else liveOff(m, false); };
      for (int i = 0; i < z1; ++i) h(noteBuf[(size_t) (s1 + i)]); for (int i = 0; i < z2; ++i) h(noteBuf[(size_t) (s2 + i)]); noteFifo.finishedRead(z1 + z2); }
    setSus(midiSus || sustainUi.load()); susNow = sustain;
    // efectos: objetivos
    smChW.t = P.chOn ? P.chM : 0.f; smDS.t = P.dlOn ? P.dlM : 0.f; smDfb.t = P.dlF * .85f; smRS.t = P.rvOn ? P.rvM * 1.2f : 0.f; smVol.t = P.vol * P.vol * 1.4f;
    smDt.t = (float) juce::jmin(2.9, DIVS[juce::jlimit(0, 5, (int) (P.dlT * 5.99f))] * 60.0 / bpm / 4.0) * f;
    const float chHz = em(P.chR, .08f, 3), chDep = P.chD * P.chD * .006f;
    if (std::abs(P.rvS - irKey) > .02f) { irKey = P.rvS; rev.set(P.rvS, .93f * (.6f + P.rvS * 7.4f)); }
    for (auto& r : rT) r.set(f, em(P.rvT, 1500, 14000), 1.f);
    const double lfHz = .06 * std::pow(800.0, P0.spd / 99.0), dly = P0.dly ? .05 * std::pow(120.0, P0.dly / 99.0) : 0.0, trans = P.fine / 100.0;
    auto* oL = out.getWritePointer(0); auto* oR = out.getNumChannels() > 1 ? out.getWritePointer(1) : nullptr;
    auto mit = midi.cbegin(); const auto mend = midi.cend();

    for (int n = 0; n < N; ++n) {
        const double now = absClock + n;
        while (mit != mend && (*mit).samplePosition <= n) {
            const auto m = (*mit).getMessage(); ++mit;
            if (clockIn.handle(m, now, fs)) { if (useMidi && clockIn.started) { clockIn.started = false; nextIdx = 0; } continue; }
            if (m.isController() && m.getChannel() == 16 && (m.getControllerNumber() == 102 || m.getControllerNumber() == 103)) {
                if (P.follow) { if (m.getControllerNumber() == 102) reqRoot = m.getControllerValue() % 12; else reqFine = m.getControllerValue() - 64; } continue; }
            if (m.isNoteOn()) { if (P.midiMode == 1) reqRoot = ((m.getNoteNumber() - 48) % 12 + 12) % 12; else liveOn(m.getNoteNumber(), m.getFloatVelocity()); }
            else if (m.isNoteOff()) { if (P.midiMode != 1) liveOff(m.getNoteNumber(), false); }
            else if (m.isSustainPedalOn()) { midiSus = true; setSus(true); }
            else if (m.isSustainPedalOff()) { midiSus = false; setSus(sustainUi.load()); }
            else if (m.isController() && m.getControllerNumber() == 1) mw = m.getControllerValue() / 127.0 * 2.0;
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (int k = 0; k < 128; ++k) liveOff(k, true); }
        }
        if (useMidi) { const bool r = clockIn.running && clockIn.ticks >= 0; if (!r && wasRunning) stopAll(); running = wasRunning = r; if (r) pos = clockIn.beats(now) / div; }
        if (running) { while (pos >= (double) nextIdx) { schedStep(nextIdx, P, sd, now); ++nextIdx; } pos += inc; }
        if (nEv > 0) { // eventos en orden de llegada
            for (auto& e : ev) if (e.used && e.at <= now) { e.used = false; --nEv; if (e.type == EV_ON) on(e.id, e.note, e.vel); else off(e.id); } }
        // LFO global
        const double lph = lp; lp += lfHz * dt; if (lp >= 1) { lp -= 1; sh = rnd.nextDouble() * 2 - 1; }
        const int w = P0.wave; lb = w == 0 ? 1 - 4 * std::abs(lph - .5) : w == 1 ? 1 - 2 * lph : w == 2 ? 2 * lph - 1 : w == 3 ? (lph < .5 ? 1 : -1) : w == 4 ? std::sin(lph * juce::MathConstants<double>::twoPi) : sh;
        lu = (lb + 1) / 2;
        if (bc == 0) {
            for (auto& v : V) if (v.act) { v.t += dt * 16; v.lfoD = dly > 0 ? (float) juce::jmin(1.0, v.t / dly) : 1.f; env(v, dt * 16, P); }
            for (auto& v : V) { if (!v.act) continue; const double pm = (lb * (P0.pmd / 99.0) * v.lfoD + mw * lb) * PMS[juce::jlimit(0, 7, P0.pms)] + trans;
                const double base = 440.0 * std::pow(2.0, (v.note + pm - 69) / 12.0); for (int i = 1; i <= 6; ++i) v.inc[i] = opInc(P0.ops[i - 1], base, fs); }
        }
        double sum = 0;
        for (auto& v : V) { if (!v.act) continue;
            for (int i = 6; i >= 1; --i) { v.am[i] += (v.at[i] - v.am[i]) * .06; if (v.am[i] < 1e-5 && v.at[i] == 0) { v.o[i] = 0; continue; }
                v.ph[i] += v.inc[i]; if (v.ph[i] > 1e6) v.ph[i] -= 1e6; double m = 0; for (int k = 0; k < nm[i]; ++k) m += v.o[mods[i][k]]; m *= 1.5;
                if (i == fbT) m += fbA * (v.fb0 + v.fb1);
                v.o[i] = sn(v.ph[i] + m) * v.am[i]; if (i == fbF) { v.fb1 = v.fb0; v.fb0 = v.o[i]; } }
            double s = 0; for (int k = 0; k < nc; ++k) s += v.o[car[k]]; sum += s * norm; }
        bc = (bc + 1) % 16;
        if (!(sum < 1e3 && sum > -1e3)) { sum = 0; for (auto& v : V) { v.act = false; for (int i = 0; i < 7; ++i) { v.ph[i] = 0; v.o[i] = 0; } } }
        float x = (float) (sum * .5);
        if (P.dac) x = std::round(juce::jlimit(-1.f, 1.f, x) * 2047.f) / 2047.f;
        // coro
        chPh += chHz / fs; if (chPh >= 1) chPh -= 1; const float md = std::sin(juce::MathConstants<float>::twoPi * (float) chPh) * chDep, cw = smChW.tick();
        const float wl = cL.read((.011f + md) * f), wr = cR.read((.017f - md) * f); cL.push(x); cR.push(x);
        const float cOL = x + wl * cw, cOR = x + wr * cw;
        // delay ping-pong
        const float dts = smDt.tick(), a1 = dL.read(dts), a2 = dR.read(dts), fb = smDfb.tick();
        dL.push((cOL + cOR) * .5f * smDS.tick() + dF2.tick(a2) * fb); dR.push(dF1.tick(a1) * fb);
        // reverb
        const float rs = smRS.tick(); float rl, rr; rev.tick(cOL * rs, cOR * rs, rl, rr);
        float L = cOL + a1 + rT[0].tick(rl * .34f), R = cOR + a2 + rT[1].tick(rr * .34f);
        const float vol = smVol.tick(); L *= vol; R *= vol;
        const float g = lim.gain(juce::jmax(std::abs(L), std::abs(R))); L *= g; R *= g;
        auto soft = [](float y) { const float a = std::abs(y); return a <= .85f ? y : std::copysign(.85f + .15f * std::tanh((a - .85f) / .15f), y); };
        L = soft(L); R = soft(R); if (!std::isfinite(L) || !std::isfinite(R)) { L = R = 0; dL.clear(); dR.clear(); rev.clear(); }
        oL[n] = L; if (oR) oR[n] = R;
        if ((n & 1) == 0) { int s1, z1, s2, z2; scopeFifo.prepareToWrite(1, s1, z1, s2, z2); if (z1 > 0) { scopeBuf[(size_t) s1] = (L + R) * .5f; scopeFifo.finishedWrite(1); } }
    }
    while (mit != mend) ++mit;
    if (!useHost && !useMidi) intPos = pos;
    absClock += N; playingNow = running;
}

} // namespace cristal
