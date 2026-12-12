#include "Engine.h"

namespace cinta {

// Modelos clásicos de eco de cinta
struct EchoModel { float tMin, tMax; float ratio[4]; int heads; float wow, flut, drive, lpMax; };
static const EchoModel ECHO[4] = {
    { .045f, .32f, { 1.f, 1.96f, 2.92f, 0.f }, 3, 1.0f, 1.0f, 1.3f, 9000.f },  // Roland RE-201 Space Echo
    { .060f, .75f, { 1.f, 0.f, 0.f, 0.f },     1, .6f,  .5f,  1.9f, 7000.f },  // Maestro Echoplex EP-3
    { .075f, .30f, { 1.f, 2.f, 3.f, 4.f },     4, .3f,  1.6f, 1.1f, 6500.f },  // Binson Echorec (tambor)
    { 1.5f,  6.0f, { 1.f, 0.f, 0.f, 0.f },     1, .25f, .3f,  1.0f, 14000.f }, // Revox (Frippertronics)
};
static const int HEAD_MASK[8] = { 1, 2, 4, 3, 6, 5, 7, 15 };
static const float HEAD_PAN[4][2] = { { .95f, .4f }, { .4f, .95f }, { .75f, .75f }, { .6f, .85f } };
// Máquinas de cinta: multiplicadores de wow, flutter, siseo y ancho de banda
struct TapeModel { float wow, flut, hiss, bw, hp; };
static const TapeModel TAPE[3] = { { .6f, .6f, .5f, 20000.f, 20.f }, { 1.2f, 1.3f, 1.6f, 12000.f, 35.f }, { 2.f, 2.2f, 2.2f, 6000.f, 220.f } };

void Engine::prepare(double sr, int) {
    fs = sr; first = true;
    for (auto& d : tapeD) d.init((int) (sr * .1));
    for (auto& d : chD) d.init((int) (sr * .05));
    eD.init((int) (sr * 7.0));
    for (int c = 0; c < 2; ++c) { sD[c].init((int) (sr * .06)); for (int k = 0; k < 8; ++k) sAp[c][k].set(2, (float) sr, k < 4 ? 650.f + 90.f * (float) c : 1700.f + 150.f * (float) c, .55f);
        sHp[c].set(1, (float) sr, 260.f, .7f); hissHp[c].set(1, (float) sr, 1800.f, .7f); }
    cbL.assign((size_t) (sr * 8.0), 0.f); cbR.assign((size_t) (sr * 8.0), 0.f); cw = 0; toNext = 0;
    for (auto& g : grains) g.on = false;
    rev.prepare(sr); rev.clear();
    for (int d = 0; d < 4; ++d) { auto& dk = deck[d]; dk.regInit = false; dk.last = nullptr; dk.lfoPh = d * .25; dk.shCur = rnd.nextFloat() * 2 - 1; dk.shNext = rnd.nextFloat() * 2 - 1; for (auto& g : dk.gr) g.on = false; }
}

inline float Engine::readS(const SampleData* s, int ch, double p) const {
    const int n = s->len(); const float* d = s->buf.getReadPointer(juce::jmin(ch, s->buf.getNumChannels() - 1));
    const double fl = std::floor(p); int i = (int) fl; const float t = (float) (p - fl);
    i %= n; if (i < 0) i += n;
    const int im = i == 0 ? n - 1 : i - 1, i1 = i + 1 >= n ? 0 : i + 1, i2 = i1 + 1 >= n ? 0 : i1 + 1;
    const float y0 = d[im], y1 = d[i], y2 = d[i1], y3 = d[i2]; // Hermite cúbica
    const float c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + y1;
}

void Engine::spawnGrain(const Params& P) {
    for (auto& g : grains) if (!g.on) {
        const float size = em(P.nSize, .02f, .6f) * (.8f + .4f * rnd.nextFloat());
        float semi = 0;
        if (rnd.nextFloat() < P.nPitch) { static const float iv[6] = { 12, -12, 7, -5, 19, -24 }; semi = iv[rnd.nextInt(1 + (int) (P.nPitch * 5.f))]; }
        g.inc = std::exp2(semi / 12.0); g.len = juce::jmax(64, (int) (size * fs));
        const double margin = g.len * g.inc + .005 * fs, spread = em(P.nSpread, .1f, 7.5f) * fs;
        const double back = juce::jlimit(margin, (double) cbL.size() - 2.0, margin + rnd.nextDouble() * juce::jmax(0.0, spread - margin));
        g.pos = cw - back; if (g.pos < 0) g.pos += (double) cbL.size();
        const float pan = .5f + (rnd.nextFloat() - .5f) * .8f;
        g.pl = std::cos(pan * 1.5707963f) * 1.4142f; g.pr = std::sin(pan * 1.5707963f) * 1.4142f; g.age = 0; g.on = true; return;
    }
}

void Engine::process(juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>* in, const juce::MidiBuffer& midi, const Params& P) {
    const int ns = out.getNumSamples(); const float ffs = (float) fs;
    float* oL = out.getWritePointer(0); float* oR = out.getWritePointer(out.getNumChannels() > 1 ? 1 : 0);

    // ---- MIDI (precisión de bloque)
    for (const auto m : midi) { const auto msg = m.getMessage();
        if (msg.isNoteOn()) { if (nHeld == 0 && P.midiMode == 2) restart = true; if (nHeld < 16) held[nHeld++] = msg.getNoteNumber(); transpose = (float) (msg.getNoteNumber() - 60); }
        else if (msg.isNoteOff()) { for (int i = 0; i < nHeld; ++i) if (held[i] == msg.getNoteNumber()) { for (int j = i; j < nHeld - 1; ++j) held[j] = held[j + 1]; --nHeld; break; }
            if (nHeld > 0) transpose = (float) (held[nHeld - 1] - 60); }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) nHeld = 0; }
    heldNote = nHeld > 0 ? held[nHeld - 1] : -1;
    const float tr = P.midiMode == 0 ? 0.f : transpose;
    const float gateT = P.midiMode == 2 ? (nHeld > 0 ? 1.f : 0.f) : 1.f;
    if (resetWear.exchange(false)) for (auto& dk : deck) dk.wear = 0;

    // ---- coeficientes por bloque
    const auto& TM = TAPE[juce::jlimit(0, 2, P.tModel)];
    const auto& EM = ECHO[juce::jlimit(0, 3, P.eModel)];
    for (int c = 0; c < 2; ++c) {
        ageLp[c].set(0, ffs, juce::jmin(TM.bw, em(1.f - P.age, 2500.f, 20000.f)), .6f);
        ageHp[c].set(1, ffs, juce::jmax(TM.hp, em(P.age, 20.f, 180.f)), .6f);
        hissLp[c].set(0, ffs, juce::jmin(TM.bw, 9000.f), .7f);
        sLp[c].set(0, ffs, em(P.mTone, 1800.f, 8000.f), .6f);
    }
    eLp.set(0, ffs, em(P.eTreb, 1200.f, EM.lpMax), .6f);
    eHp.set(1, ffs, em(1.f - P.eBass, 40.f, 700.f), .6f);
    rev.set(P.rSize, 1.2f + P.rSize * 8.f, 5500.f);
    int mask = EM.heads == 1 ? 1 : HEAD_MASK[juce::jlimit(0, 7, P.eHeads)]; if (EM.heads == 3) { mask &= 7; if (!mask) mask = 7; }
    int nh = 0; for (int k = 0; k < 4; ++k) nh += (mask >> k) & 1; const float headNorm = 1.f / std::sqrt((float) nh);
    const float eTarget = em(1.f - P.eRate, EM.tMin, EM.tMax);
    if (eT < 0 || first) eT = eTarget;
    const float eFb = P.eInt * 1.15f, eVolG = P.eVol * P.eVol * 1.6f, eWowA = P.eWow * P.eWow * .004f * EM.wow, eFlA = P.eWow * .0012f * EM.flut;
    const float wowMs = P.wow * P.wow * 6.f * TM.wow, flMs = P.flut * P.flut * .6f * TM.flut, wowHz = .45f;
    const float drive = 1.f + P.sat * P.sat * 10.f, satNorm = std::pow(drive, -.65f), hissA = P.hiss * P.hiss * .02f * TM.hiss;
    const float chHz = em(P.cRate, .08f, 6.f), chDepth = P.cDepth * .005f * ffs;
    const float sFb = .55f + P.mDec * .4f, sLen[2] = { .037f * ffs, .041f * ffs };
    const float dens = em(P.nDens, 1.f, 60.f), gN = 1.f / std::sqrt(juce::jmax(1.f, dens * em(P.nSize, .02f, .6f)));
    const float inG = P.inGain * P.inGain * 4.f, outG = P.out * P.out * 2.f;
    const float wearInc = P.dis * P.dis * .08f;
    const float cMot = 1.f - std::exp(-1.f / ((P.play ? .25f : .5f) * ffs));
    const float cGate = 1.f - std::exp(-1.f / ((gateT > gate ? .01f : .4f) * ffs));
    const float cRatio = 1.f - std::exp(-1.f / (.02f * ffs)), cET = 1.f - std::exp(-1.f / (.25f * ffs)), cFade = 1.f / (.02f * ffs);
    const float cWet = 1.f - std::exp(-1.f / (.03f * ffs));
    const bool onF[6] = { P.tOn, P.cOn, P.eOn, P.mOn, P.nOn, P.rOn };
    if (first) { mot = P.play ? 1.f : 0.f; gate = gateT; for (int k = 0; k < 6; ++k) smWet[k] = onF[k] ? 1.f : 0.f; }

    // ---- preparar cintas
    struct DeckRun { SampleData* s; double A, L, xf, scanInc; float tRatio, g, pl, pr, fx, gNorm, gLen, dens, spray; bool rev, gran; };
    DeckRun run[4];
    bool anySolo = false; for (int d = 0; d < 4; ++d) anySolo |= P.d[d].solo && P.d[d].on;
    for (int d = 0; d < 4; ++d) {
        auto& dk = deck[d]; auto& R = run[d]; R.s = dk.smp.load();
        if (R.s != dk.last) { dk.last = R.s; dk.regInit = false; dk.fade = 0; dk.wear = 0; dk.ratio = 0; for (int c = 0; c < 2; ++c) { dk.lp[c].reset(); dk.hp[c].reset(); } }
        if (R.s == nullptr || R.s->len() < 256 || !P.d[d].on || (anySolo && !P.d[d].solo)) { R.s = nullptr; dk.uiPos = -1; continue; }
        const double N = R.s->len(), minL = juce::jmax(64.0, .02 * R.s->rate);
        // LFO que mueve el inicio y el final del bucle
        const auto& D = P.d[d]; float v = 0;
        { double ph = dk.lfoPh + em(D.lfoRate, .01f, 8.f) * ns / fs; if (ph >= 1) { ph -= std::floor(ph); dk.shCur = dk.shNext; dk.shNext = rnd.nextFloat() * 2.f - 1.f; } dk.lfoPh = ph;
          const float f = (float) ph;
          switch (D.lfoShape) { case 0: v = std::sin(TWO_PI * f); break; case 1: v = 1.f - 4.f * std::abs(f - .5f); break; case 2: v = 2.f * f - 1.f; break;
              case 3: v = f < .5f ? 1.f : -1.f; break; case 4: v = dk.shCur; break; default: { const float t = f * f * (3.f - 2.f * f); v = dk.shCur + (dk.shNext - dk.shCur) * t; } } }
        double a = D.st, b = D.st + D.ln * (1.f - D.st);
        a = juce::jlimit(0.0, 1.0, a + D.lfoSt * v * .5); b = juce::jlimit(0.0, 1.0, b + D.lfoEn * v * .5); if (b < a) std::swap(a, b);
        const double L = juce::jlimit(minL, N, (b - a) * N); const double A = juce::jlimit(0.0, N - L, a * N);
        if (!dk.regInit) { dk.regA = A; dk.regL = L; dk.pos = P.d[d].rev ? A + L - 1 : A; dk.scan = A; dk.regInit = true; }
        else { const double k = 1.0 - std::exp(-ns / (.02 * fs)); dk.regA += (A - dk.regA) * k; dk.regL += (L - dk.regL) * k; }
        dk.uiA = (float) (dk.regA / N); dk.uiB = (float) ((dk.regA + dk.regL) / N);
        if (restart) { dk.pos = P.d[d].rev ? dk.regA + dk.regL - 1 : dk.regA; dk.scan = dk.regA; }
        R.A = dk.regA; R.L = dk.regL; R.xf = juce::jmin(R.L * .25, .03 * R.s->rate); R.rev = P.d[d].rev;
        R.tRatio = (float) (std::exp2((P.d[d].spd + tr) / 12.0) * R.s->rate / fs);
        if (dk.ratio <= 0) dk.ratio = R.tRatio;
        R.g = P.d[d].vol * P.d[d].vol * 1.4f; R.fx = P.d[d].fx;
        R.gran = D.gran; R.scanInc = R.s->rate / fs * D.scan * (D.rev ? -1.0 : 1.0); R.dens = em(D.gDens, .5f, 80.f); R.gLen = em(D.gSize, .01f, 1.f); R.spray = D.gSpray;
        R.gNorm = 1.5f / std::sqrt(juce::jmax(1.f, R.dens * R.gLen));
        if (!R.gran) for (auto& g : dk.gr) g.on = false;
        const float pan = P.d[d].pan; R.pl = std::cos(pan * 1.5707963f) * 1.4142f; R.pr = std::sin(pan * 1.5707963f) * 1.4142f;
        // filtro del canal + desgaste (la cinta pierde agudos al desintegrarse)
        const float f = P.d[d].flt; float lpF = f < .5f ? em(f / .5f, 200.f, 20000.f) : 20000.f; const float hpF = f > .5f ? em((f - .5f) / .5f, 20.f, 5000.f) : 15.f;
        lpF = juce::jmin(lpF, em(1.f - dk.wear, 500.f, 20000.f));
        for (int c = 0; c < 2; ++c) { dk.lp[c].set(0, ffs, lpF, .707f); dk.hp[c].set(1, ffs, hpF, .707f); }
    }
    restart = false;

    const float* iL = in && in->getNumChannels() > 0 ? in->getReadPointer(0) : nullptr;
    const float* iR = in && in->getNumChannels() > 1 ? in->getReadPointer(1) : iL;
    float peak = 0;

    for (int i = 0; i < ns; ++i) {
        mot += ((P.play ? 1.f : 0.f) - mot) * cMot; gate += (gateT - gate) * cGate;
        for (int k = 0; k < 6; ++k) smWet[k] += ((onF[k] ? 1.f : 0.f) - smWet[k]) * cWet;
        float L = 0, R = 0, dL = 0, dR = 0; // bus de efectos y bus limpio
        const float motAmp = juce::jmin(1.f, mot * 3.f);

        // ---- bucles de cinta
        for (int d = 0; d < 4; ++d) {
            auto& Rn = run[d]; if (Rn.s == nullptr) continue; auto& dk = deck[d];
            dk.ratio += (Rn.tRatio - dk.ratio) * cRatio;
            const double B = Rn.A + Rn.L; bool wrapped = false;
            auto wrapIn = [&](double& p) { if (p >= B || p < Rn.A) {
                if (p >= B && p < B + Rn.L) p -= Rn.L; else if (p < Rn.A && p >= Rn.A - Rn.L) p += Rn.L;
                else { p = Rn.A + std::fmod(p - Rn.A, Rn.L); if (p < Rn.A) p += Rn.L; } return true; } return false; };
            if (Rn.gran) { dk.scan += Rn.scanInc * mot; wrapped = wrapIn(dk.scan); dk.pos = dk.scan; }
            else { dk.pos += (double) dk.ratio * mot * (Rn.rev ? -1.0 : 1.0); wrapped = wrapIn(dk.pos); }
            if (wrapped && wearInc > 0) dk.wear = juce::jmin(1.f, dk.wear + wearInc);
            // cortes de señal por cinta gastada
            if (dk.dropLeft > 0) --dk.dropLeft;
            else if (dk.wear > .02f && rnd.nextFloat() < dk.wear * dk.wear * 2.f / ffs) { dk.dropLeft = (int) ((.03f + .22f * rnd.nextFloat()) * ffs); dk.dropT = 1.f - dk.wear * (.5f + .5f * rnd.nextFloat()); }
            dk.drop += ((dk.dropLeft > 0 ? dk.dropT : 1.f) - dk.drop) * .003f;
            dk.fade = juce::jmin(1.f, dk.fade + cFade);
            float sL = 0, sR = 0;
            if (Rn.gran) { // granos dentro de la zona del bucle
                if (--dk.gNext <= 0 && mot > .02f) {
                    dk.gNext = (int) (ffs / Rn.dens * (.5f + rnd.nextFloat()));
                    for (auto& g : dk.gr) if (!g.on) {
                        g.len = juce::jmax(32, (int) (Rn.gLen * ffs * (.8f + .4f * rnd.nextFloat()))); g.age = 0;
                        g.pos = dk.scan + (rnd.nextDouble() - .5) * Rn.spray * Rn.L; wrapIn(g.pos);
                        const float pj = .5f + (rnd.nextFloat() - .5f) * Rn.spray * .7f; g.pl = std::cos(pj * 1.5707963f) * 1.4142f; g.pr = std::sin(pj * 1.5707963f) * 1.4142f;
                        g.on = true; break; }
                }
                const double ginc = (double) dk.ratio * mot * (Rn.rev ? -1.0 : 1.0);
                for (auto& g : dk.gr) if (g.on) {
                    const float win = .5f - .5f * std::cos(TWO_PI * (float) g.age / (float) g.len);
                    sL += readS(Rn.s, 0, g.pos) * win * g.pl; sR += readS(Rn.s, 1, g.pos) * win * g.pr;
                    g.pos += ginc; wrapIn(g.pos); if (++g.age >= g.len) g.on = false; }
                sL *= Rn.gNorm; sR *= Rn.gNorm;
            } else {
            sL = readS(Rn.s, 0, dk.pos); sR = readS(Rn.s, 1, dk.pos);
            if (dk.pos > B - Rn.xf) { // fundido de igual potencia en el empalme del bucle
                const float t = (float) ((dk.pos - (B - Rn.xf)) / Rn.xf), a = std::cos(t * 1.5707963f), b = std::sin(t * 1.5707963f);
                sL = sL * a + readS(Rn.s, 0, dk.pos - Rn.L) * b; sR = sR * a + readS(Rn.s, 1, dk.pos - Rn.L) * b; }
            }
            const float g = Rn.g * dk.fade * gate * motAmp * (1.f - .45f * dk.wear) * dk.drop;
            sL = dk.hp[0].tick(dk.lp[0].tick(sL)); sR = dk.hp[1].tick(dk.lp[1].tick(sR));
            sL *= g * Rn.pl; sR *= g * Rn.pr;
            L += sL * Rn.fx; R += sR * Rn.fx; dL += sL * (1.f - Rn.fx); dR += sR * (1.f - Rn.fx);
        }
        if (iL) { L += iL[i] * inG; R += iR[i] * inG; }

        // ---- CINTA: wow/flutter, saturación, siseo, edad
        {
            wowPh += wowHz / fs; if (wowPh >= 1) wowPh -= 1; flPh += 6.3 / fs; if (flPh >= 1) flPh -= 1;
            if (--driftN <= 0) { driftT = rnd.nextFloat() * 2.f - 1.f; driftN = (int) (fs * .3); } drift += (driftT - drift) * .00005f;
            const float dms = 12.f + wowMs * std::sin(TWO_PI * (float) wowPh) + flMs * std::sin(TWO_PI * (float) flPh) + drift * wowMs * .5f;
            tapeD[0].push(L); tapeD[1].push(R);
            const float d = dms * ffs * .001f;
            float tL = tapeD[0].read(d), tR = tapeD[1].read(d);
            tL = std::tanh(drive * tL) * satNorm; tR = std::tanh(drive * tR) * satNorm;
            tL += hissLp[0].tick(hissHp[0].tick(rnd.nextFloat() * 2.f - 1.f)) * hissA; tR += hissLp[1].tick(hissHp[1].tick(rnd.nextFloat() * 2.f - 1.f)) * hissA;
            tL = ageHp[0].tick(ageLp[0].tick(tL)); tR = ageHp[1].tick(ageLp[1].tick(tR));
            const float w = smWet[0]; L += (tL - L) * w; R += (tR - R) * w;
        }
        // ---- CORO
        {
            chPh += chHz / fs; if (chPh >= 1) chPh -= 1;
            chD[0].push(L); chD[1].push(R);
            const float s = std::sin(TWO_PI * (float) chPh);
            const float wL = chD[0].read(.008f * ffs + chDepth * s), wR = chD[1].read(.008f * ffs - chDepth * s);
            const float w = smWet[1] * P.cMix * .6f; L = L * (1.f - w * .5f) + wL * w; R = R * (1.f - w * .5f) + wR * w;
        }
        // ---- ECO de cinta
        {
            eT += (eTarget - eT) * cET;
            ewPh += .55 / fs; if (ewPh >= 1) ewPh -= 1; efPh += 4.7 / fs; if (efPh >= 1) efPh -= 1;
            const float mod = 1.f + eWowA * std::sin(TWO_PI * (float) ewPh) + eFlA * std::sin(TWO_PI * (float) efPh);
            float hs = 0, wL = 0, wR = 0;
            for (int k = 0; k < 4; ++k) if ((mask >> k) & 1) {
                const float h = eD.read(eT * EM.ratio[k] * mod * ffs); hs += h; wL += h * HEAD_PAN[k][0]; wR += h * HEAD_PAN[k][1]; }
            float wv = (L + R) * .5f * smWet[2] + hs * headNorm * eFb;
            wv = eHp.tick(eLp.tick(wv));
            wv = std::tanh(wv * EM.drive) / EM.drive;
            eD.push(wv);
            const float g = eVolG * headNorm * smWet[2]; L += wL * g; R += wR * g;
        }
        // ---- MUELLE
        {
            float wet[2]; const float x[2] = { L, R };
            for (int c = 0; c < 2; ++c) {
                const float y = sD[c].read(sLen[c]); float v = sHp[c].tick(x[c]) * .6f + y * sFb;
                for (int k = 0; k < 8; ++k) v = sAp[c][k].tick(v);
                v = sLp[c].tick(v); sD[c].push(std::tanh(v)); wet[c] = y; }
            const float w = smWet[3] * P.mMix; L = L * (1.f - w * .4f) + wet[0] * w * 1.3f; R = R * (1.f - w * .4f) + wet[1] * w * 1.3f;
        }
        // ---- NUBE granular
        {
            if (!P.nFrz) { cbL[(size_t) cw] = L; cbR[(size_t) cw] = R; if (++cw >= (int) cbL.size()) cw = 0; }
            float gl = 0, gr = 0;
            if (smWet[4] > .0005f) {
                if (--toNext <= 0) { spawnGrain(P); toNext = (int) (ffs / dens * (.5f + rnd.nextFloat())); }
                const int n = (int) cbL.size();
                for (auto& g : grains) if (g.on) {
                    const int i0 = (int) g.pos; const float f = (float) (g.pos - i0); const int i1 = i0 + 1 >= n ? 0 : i0 + 1;
                    const float win = .5f - .5f * std::cos(TWO_PI * (float) g.age / (float) g.len);
                    gl += (cbL[(size_t) i0] + (cbL[(size_t) i1] - cbL[(size_t) i0]) * f) * win * g.pl;
                    gr += (cbR[(size_t) i0] + (cbR[(size_t) i1] - cbR[(size_t) i0]) * f) * win * g.pr;
                    g.pos += g.inc; if (g.pos >= n) g.pos -= n; if (++g.age >= g.len) g.on = false; }
            }
            const float w = smWet[4] * P.nMix; L = L * (1.f - w) + gl * gN * w * 1.3f; R = R * (1.f - w) + gr * gN * w * 1.3f;
        }
        // ---- REVERB
        {
            float wl, wr; rev.tick(L, R, wl, wr);
            const float w = smWet[5] * P.rMix; L = L * (1.f - w * .5f) + wl * .34f * w * 1.8f; R = R * (1.f - w * .5f) + wr * .34f * w * 1.8f;
        }
        // ---- salida con limitador suave
        L = (L + dL) * outG; R = (R + dR) * outG;
        auto soft = [](float x) { const float a = std::abs(x); return a < .9f ? x : std::copysign(.9f + .1f * std::tanh((a - .9f) * 10.f), x); };
        L = soft(L); R = soft(R);
        if (!std::isfinite(L) || !std::isfinite(R)) { L = R = 0; }
        oL[i] = L; if (oR != oL) oR[i] = R;
        peak = juce::jmax(peak, std::abs(L), std::abs(R));
    }
    for (int d = 0; d < 4; ++d) { auto& dk = deck[d]; if (run[d].s) { dk.uiPos = (float) (dk.pos / run[d].s->len()); } dk.uiWear = dk.wear; }
    outLevel = juce::jmax(peak, outLevel.load() * .85f);
    first = false;
}

} // namespace cinta
