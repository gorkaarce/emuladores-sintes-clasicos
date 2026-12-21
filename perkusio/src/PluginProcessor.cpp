#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "Kits.h"

using namespace perk;
using APF = juce::AudioParameterFloat;
using Attr = juce::AudioParameterFloatAttributes;
static const float NaNf = std::numeric_limits<float>::quiet_NaN();
static juce::String pct(float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; }

juce::AudioProcessorValueTreeState::ParameterLayout PerkProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&](const char* id, const char* name, float def, std::function<juce::String(float, int)> fmt = pct) {
        l.add(std::make_unique<APF>(juce::ParameterID { id, 1 }, juce::String::fromUTF8(name), juce::NormalisableRange<float>(0.f, 1.f), def, Attr().withStringFromValueFunction(fmt))); };
    l.add(std::make_unique<APF>(juce::ParameterID { "bpm", 1 }, "Tempo", juce::NormalisableRange<float>(40.f, 220.f, 1.f), 120.f,
                                Attr().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v)) + " BPM"; })));
    add("swing", "Swing", 0.f, [](float v, int) { return juce::String(juce::roundToInt(50 + v * 25)) + " %"; });
    add("acc", "Acento", .5f, [](float v, int) { return juce::String(juce::roundToInt(v * 127)); });
    add("comp", "Compresor", .3f, [](float v, int) { return juce::String(juce::roundToInt(v * 127)); });
    add("vol", "Volumen", .7f);
    static const char* MN[8] = { "Eco tiempo", "Eco realim.", "Eco filtro", "Eco nivel", "Rev tamaño", "Rev puerta", "Rev tono", "Rev nivel" };
    static const float MD[8] = { .35f, .4f, .55f, .25f, .45f, 0, .5f, .25f };
    for (int i = 0; i < 8; ++i) add(("mas" + std::to_string(i)).c_str(), MN[i], MD[i]);
    add("prob", "Probabilidad", 1.f); add("rat", "Redoble", 0.f); add("mut", "Evolución", 0.f); add("rlk", "Locks al azar", 0.f);
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "sync", 1 }, "Reloj", juce::StringArray { "Interno", "Host", "MIDI" }, 0));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "midiBase", 1 }, "Pads MIDI desde", juce::StringArray { "C1 (36)", "C2 (48)", "C3 (60)" }, 0));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "clockOut", 1 }, "Enviar reloj MIDI", false));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "run", 1 }, "Play", false));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "keepKit", 1 }, "Mantener kit", false));
    for (int t = 0; t < NT; ++t) l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "mute" + juce::String(t + 1), 1 }, "Mute pista " + juce::String(t + 1), false));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "pcMode", 1 }, "Program Change", juce::StringArray { juce::String::fromUTF8("Patrón de mis kits"), juce::String::fromUTF8("Patrón de presets"), "Preset completo" }, 0));
    return l;
}

PerkProcessor::PerkProcessor()
    : AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "PERKUSIO", layout()) {
    for (int t = 0; t < NT; ++t) names[t] = DEF_NAME[t];
    for (int t = 0; t < NT; ++t) pMute[t] = apvts.getRawParameterValue("mute" + juce::String(t + 1));
    loadPreset(0); undoStack.clear();
    startTimerHz(15);
}

int PerkProcessor::getNumPrograms() { return NUM_PRESETS; }
const juce::String PerkProcessor::getProgramName(int i) { return i >= 0 && i < NUM_PRESETS ? juce::String::fromUTF8(PRESETS[i].name) : juce::String(); }

void PerkProcessor::prepareToPlay(double s, int bs) { sr = s; engine.prepare(s, bs); irKey = -1; timerCallback(); }

void PerkProcessor::timerCallback() {
    for (int t = 0; t < NT; ++t) { const bool m = kit.mute[t]; if (m != lastMute[t].load()) { lastMute[t] = m; if (auto* p = apvts.getParameter("mute" + juce::String(t + 1))) { p->beginChangeGesture(); p->setValueNotifyingHost(m ? 1.f : 0.f); p->endChangeGesture(); } } }
    if (const int a = engine.nextPat.applied.load(); a != patSeen) { patSeen = a; if (queuedName.isNotEmpty()) status = juce::String::fromUTF8("Patrón: ") + queuedName; queuedName.clear(); presetChanged = true; }
    const int key = juce::roundToInt(param("mas4") * 20) * 100 + juce::roundToInt(param("mas5") * 20);
    if (key != irKey) { irKey = key; engine.setIR(param("mas4"), param("mas5")); }
}

void PerkProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd;
    Params P; P.bpm = param("bpm"); P.swing = param("swing"); P.acc = param("acc"); P.comp = param("comp"); P.vol = param("vol");
    for (int i = 0; i < 8; ++i) P.mas[i] = param(("mas" + std::to_string(i)).c_str());
    P.prob = param("prob"); P.rat = param("rat"); P.mut = param("mut"); P.rlk = param("rlk");
    P.syncMode = juce::jlimit(0, 2, (int) param("sync")); P.midiBase = 36 + 12 * juce::jlimit(0, 2, (int) param("midiBase"));
    P.run = param("run") > .5f; P.rec = rec;
    bool playing = false; double ppq = 0, bpm = 120;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { playing = pos->getIsPlaying(); if (auto p = pos->getPpqPosition()) ppq = *p; if (auto b = pos->getBpm()) bpm = *b; }
    // cambio de programa por MIDI
    for (int t = 0; t < NT; ++t) { const bool b = pMute[t]->load() > .5f; if (b != lastMute[t].load()) { lastMute[t] = b; kit.mute[t] = b; } }
    const int pcMode = juce::roundToInt(param("pcMode"));
    for (const auto ev : midi) { const auto m = ev.getMessage(); if (m.isProgramChange()) { const int pr = m.getProgramChangeNumber();
        juce::MessageManager::callAsync([this, pr, pcMode] { if (pcMode == 0) queueUserPattern(pr); else if (pr < NUM_PRESETS) { if (pcMode == 1) queuePresetPattern(pr); else loadPreset(pr); } }); } }
    buf.clear();
    engine.process(buf, midi, P, playing, ppq, bpm);
    midi.clear();
    if (param("clockOut") > .5f && P.syncMode != 2) clockOut.process(midi, buf.getNumSamples(), P.syncMode == 1 ? playing : P.run, engine.bpmNow.load(), sr, P.syncMode == 1, ppq);
    else if (clockOut.was) clockOut.process(midi, buf.getNumSamples(), false, 120, sr, false, 0);
}

// ---------- presets y kits
void PerkProcessor::loadPreset(int i) {
    if (i < 0 || i >= NUM_PRESETS) return;
    snapshot(); currentPreset = i; userKitName.clear(); const auto& pr = PRESETS[i];
    const bool keep = param("keepKit") > .5f;
    for (int t = 0; t < NT; ++t) {
        if (!keep) { kit.mach[t] = pr.mach[t]; kit.shape[t] = pr.shape[t]; for (int p = 0; p < NP; ++p) kit.P[t][p] = pr.P[t][p]; names[t] = DEF_NAME[t]; }
        kit.len[t] = pr.len[t]; kit.mute[t] = false;
        for (int s = 0; s < MAXLEN; ++s) { kit.st[t][s] = (uint8_t) (pr.st[t][s] - '0'); kit.clearLocks(t, s); }
    }
    for (int k = 0; k < pr.numLocks; ++k) { const auto& L = pr.locks[k]; kit.lk[L.t][L.step][L.p] = L.v; }
    setParam("bpm", pr.bpm); setParam("swing", pr.swing); setParam("acc", pr.acc);
    for (int m = 0; m < 8; ++m) setParam(("mas" + std::to_string(m)).c_str(), pr.mas[m]);
    setParam("prob", pr.R[0]); setParam("rat", pr.R[1]); setParam("mut", pr.R[2]); setParam("rlk", pr.R[3]);
    if (!keep) currentKit = -1;
    engine.patChanged = true; presetChanged = true; status = juce::String::fromUTF8(pr.name);
}

// Program Change n → patrón del preset n (pasos, longitudes y locks); el sonido, el tempo y los mutes siguen. Entra al empezar el compás.
void PerkProcessor::queuePresetPattern(int i) {
    if (i < 0 || i >= NUM_PRESETS) return;
    const auto& pr = PRESETS[i];
    auto d = std::make_unique<KitData>(); d->from(kit);
    for (int t = 0; t < NT; ++t) { d->len[t] = pr.len[t];
        for (int s = 0; s < MAXLEN; ++s) { d->st[t][s] = (uint8_t) (pr.st[t][s] - '0'); for (int p = 0; p < NP; ++p) d->lk[t][s][p] = NaNf; } }
    for (int k = 0; k < pr.numLocks; ++k) { const auto& L = pr.locks[k]; d->lk[L.t][L.step][L.p] = L.v; }
    snapshot(); queuedName = juce::String::fromUTF8(pr.name);
    engine.nextPat.push(*d);
    status = juce::String::fromUTF8("Siguiente patrón: ") + queuedName;
}

juce::StringArray PerkProcessor::kitNames() {
    juce::StringArray a; for (int i = 0; i < NUM_CLASSIC; ++i) a.add(juce::String::fromUTF8(CLASSIC_KITS[i].name));
    a.add("PERKUSIO por defecto");
    for (int i = 0; i < NUM_PRESETS; ++i) a.add("Kit de " + juce::String::fromUTF8(PRESETS[i].name));
    return a;
}

void PerkProcessor::loadKit(int i) {
    snapshot(); currentKit = i;
    if (i < NUM_CLASSIC) { const auto& K = CLASSIC_KITS[i];
        for (int t = 0; t < NT; ++t) { const auto& tr = K.t[t]; kit.mach[t] = tr.mach; kit.shape[t] = 0; names[t] = tr.name;
            for (int p = 0; p < 8; ++p) kit.P[t][p] = tr.p[p]; for (int p = 0; p < 16; ++p) kit.P[t][8 + p] = FX_DEF[p]; kit.P[t][15] = tr.srr; } }
    else if (i == NUM_CLASSIC) { for (int t = 0; t < NT; ++t) { kit.mach[t] = DEF_MACH[t]; kit.shape[t] = 0; names[t] = DEF_NAME[t]; for (int p = 0; p < NP; ++p) kit.P[t][p] = DEF_P[t][p]; } }
    else { const int pi = i - NUM_CLASSIC - 1; if (pi < 0 || pi >= NUM_PRESETS) return; const auto& pr = PRESETS[pi];
        for (int t = 0; t < NT; ++t) { kit.mach[t] = pr.mach[t]; kit.shape[t] = pr.shape[t]; names[t] = DEF_NAME[t]; for (int p = 0; p < NP; ++p) kit.P[t][p] = pr.P[t][p]; } }
    engine.patChanged = true; presetChanged = true; status = "Kit: " + kitNames()[i];
}

void PerkProcessor::setMachine(int t, int m) {
    snapshot(); kit.mach[t] = m; for (int p = 0; p < 8; ++p) kit.P[t][p] = MACH_DEF[m][p]; names[t] = MACH_ID[m];
}

void PerkProcessor::snapshot() {
    auto d = std::make_unique<KitData>(); d->from(kit); undoStack.push_back(std::move(d)); if (undoStack.size() > 20) undoStack.erase(undoStack.begin());
}
void PerkProcessor::undo() {
    if (undoStack.empty()) { status = "Nada que deshacer"; return; }
    undoStack.back()->to(kit); undoStack.pop_back(); engine.patChanged = true; status = "Deshecho";
}

// ---------- generador
static int role(int m) { // 0 kick 1 snare 2 clap 3 rim 4 ch 5 oh 6 cy 7 tom 8 perc 9 bass
    switch (m) { case BD: return 0; case SD: return 1; case CP: return 2; case RS: return 3; case HC: return 4; case HO: return 5; case CY: return 6; case TM: return 7; case FB: return 9; default: return 8; } }
static std::vector<int> euc(int k, int n, int rot) {
    std::vector<int> a; int b = n - k; for (int i = 0; i < n; ++i) { b += k; if (b >= n) { b -= n; a.push_back(1); } else a.push_back(0); }
    std::vector<int> o((size_t) n); for (int i = 0; i < n; ++i) o[(size_t) i] = a[(size_t) ((i + rot) % n)]; return o;
}
static float nF(int note) { return std::log(440.f * std::exp2(((float) note - 69.f) / 12.f) / 30.f) / std::log(2000.f / 30.f); }

void PerkProcessor::putPattern(int t, const juce::String& s) {
    kit.len[t] = s.length(); for (int i = 0; i < MAXLEN; ++i) kit.st[t][i] = 0;
    for (int i = 0; i < s.length(); ++i) kit.st[t][i] = s[i] == 'X' ? 2 : (s[i] == 'x' ? 1 : 0);
}

void PerkProcessor::generate(int style) { // 0 IDM 1 Electro 2 Techno 3 Minimal 4 Breakbeat
    snapshot(); int used[10] = { 0 };
    auto pick = [this](std::initializer_list<int> v) { return *(v.begin() + rnd.nextInt((int) v.size())); };
    auto pickS = [this](std::initializer_list<const char*> v) { return juce::String(*(v.begin() + rnd.nextInt((int) v.size()))); };
    auto arr = [this](int t, const std::vector<int>& a, float acc) { kit.len[t] = (int) a.size(); for (int i = 0; i < MAXLEN; ++i) kit.st[t][i] = 0;
        for (size_t i = 0; i < a.size(); ++i) kit.st[t][i] = a[i] ? (rnd.nextFloat() < acc ? 2 : 1) : 0; };
    const int root = pick({ 28, 29, 31, 33, 34, 36 }); const int sc[7] = { 0, 3, 5, 7, 10, 12, 15 };
    const float DEN[10] = { .25f, .15f, .12f, .3f, .6f, .15f, .06f, .15f, .3f, .3f };
    for (int t = 0; t < NT; ++t) {
        for (int s = 0; s < MAXLEN; ++s) { kit.st[t][s] = 0; kit.clearLocks(t, s); } kit.len[t] = 16;
        const int r = role(kit.mach[t]); used[r]++; const bool first = used[r] == 1;
        if (style == 2) { // techno
            if (r == 0) { if (first) putPattern(t, "X...X...X...X..."); else if (rnd.nextBool()) arr(t, euc(pick({ 3, 5, 6 }), 16, 2), 0); }
            else if (r == 2) putPattern(t, "....x.......x...");
            else if (r == 4) arr(t, euc(pick({ 10, 12, 14 }), 16, 0), .3f);
            else if (r == 5) { if (first) putPattern(t, "..x...x...x...x."); }
            else if (r == 7 || r == 8 || r == 3) { if (rnd.nextFloat() < .45f) arr(t, euc(pick({ 3, 4, 5, 7 }), 16, rnd.nextInt(16)), .2f); }
            else if (r == 9) putPattern(t, pickS({ "..x...x...x...x.", "x..x..x...x..x..", "..xx..x...xx..x." }));
        } else if (style == 1) { // electro
            if (r == 0) { if (first) putPattern(t, pickS({ "X......x..x.....", "X..x..X.....x...", "X.....x...x..x.." })); }
            else if (r == 1 || r == 2) { if (first) putPattern(t, "....X.......X..."); }
            else if (r == 4) putPattern(t, pickS({ "x.X.x.X.x.X.x.Xx", "xxXxxxXxxxXxxxXx" }));
            else if (r == 8 || r == 3) { if (rnd.nextBool()) arr(t, euc(pick({ 3, 5 }), 16, rnd.nextInt(16)), .15f); }
            else if (r == 7) { if (rnd.nextFloat() < .4f) arr(t, euc(3, 16, rnd.nextInt(16)), .15f); }
            else if (r == 9) arr(t, euc(pick({ 5, 6, 7 }), 16, rnd.nextInt(16)), .2f);
        } else if (style == 4) { // breakbeat
            if (r == 0) { if (first) putPattern(t, pickS({ "X.x.......xX....", "X.........X.x...", "X.x.......x....." })); }
            else if (r == 1) { if (first) putPattern(t, pickS({ "....X..x.x..X..x", "....X.......X..x", "....X..x....X.x." })); }
            else if (r == 4) putPattern(t, pickS({ "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx" }));
            else if (r == 5) { if (first && rnd.nextFloat() < .6f) putPattern(t, ".............x.."); }
            else if (r == 9) putPattern(t, "x.........x.....x.....x.........");
            else if (r == 8 && rnd.nextFloat() < .3f) arr(t, euc(3, 16, rnd.nextInt(16)), .15f);
        } else if (style == 3) { // minimal
            if (r == 0) { if (first) putPattern(t, "X...X...X...X..."); }
            else if (r == 3) arr(t, euc(pick({ 5, 7 }), pick({ 15, 16, 13 }), rnd.nextInt(8)), .2f);
            else if (r == 4) { if (first) putPattern(t, "..x...x...x...x."); }
            else if (r == 8) { if (rnd.nextBool()) arr(t, euc(pick({ 3, 5 }), pick({ 13, 15, 17 }), rnd.nextInt(8)), .1f); }
            else if (r == 9) arr(t, euc(3, 16, 2), 0);
        } else { // IDM
            if (rnd.nextFloat() < .8f || r == 0 || r == 1 || r == 4) {
                const int L = pick({ 16, 16, 12, 13, 15, 7, 9, 11, 20, 24 }); const int k = juce::jmax(1, juce::roundToInt((float) L * DEN[r] * (.5f + rnd.nextFloat())));
                arr(t, euc(k, L, rnd.nextInt(L)), .25f);
                if (r == 8 || r == 7) for (int i = 0; i < L; ++i) if (kit.st[t][i] && rnd.nextBool()) kit.lk[t][i][0] = cl01(kit.P[t][0] + (rnd.nextFloat() - .5f) * .4f);
            }
        }
        if (r == 9) for (int i = 0; i < kit.len[t]; ++i) if (kit.st[t][i]) kit.lk[t][i][0] = nF(root + sc[rnd.nextInt(7)]);
    }
    static const char* SN[5] = { "IDM", "Electro", "Techno", "Minimal", "Breakbeat" };
    engine.patChanged = true; status = juce::String("Generado: ") + SN[juce::jlimit(0, 4, style)];
}

void PerkProcessor::randLocks(int t) {
    snapshot(); static const int PI[7] = { 0, 1, 2, 3, 12, 15, 18 };
    for (int i = 0; i < kit.len[t]; ++i) if (kit.st[t][i] && rnd.nextFloat() < .6f) kit.lk[t][i][PI[rnd.nextInt(7)]] = rnd.nextFloat();
    engine.patChanged = true;
}
void PerkProcessor::randSound(int t, float str) {
    const int m = kit.mach[t];
    for (int i = 0; i < 8; ++i) kit.P[t][i] = cl01(MACH_DEF[m][i] + (rnd.nextFloat() - .5f) * str * .9f);
    if (rnd.nextFloat() < .3f * str) kit.P[t][15] = rnd.nextFloat() * .5f;
    if (rnd.nextFloat() < .3f * str) { kit.P[t][10] = rnd.nextFloat(); kit.P[t][11] = .3f + rnd.nextFloat() * .5f; }
    if (rnd.nextFloat() < .2f * str) kit.P[t][16] = rnd.nextFloat() * .4f;
}

// ---------- estado
// ---------- estado y MIS KITS
juce::ValueTree PerkProcessor::makeState() {
    auto st = apvts.copyState(); juce::ValueTree k("KIT");
    for (int t = 0; t < NT; ++t) {
        juce::ValueTree tr("T"); tr.setProperty("m", kit.mach[t].load(), nullptr); tr.setProperty("sh", kit.shape[t].load(), nullptr);
        tr.setProperty("len", kit.len[t].load(), nullptr); tr.setProperty("mute", kit.mute[t].load(), nullptr); tr.setProperty("name", names[t], nullptr);
        juce::String p, s, l; for (int i = 0; i < NP; ++i) p << juce::String(kit.P[t][i].load(), 5) << (i < NP - 1 ? "," : "");
        for (int i = 0; i < MAXLEN; ++i) s << (int) kit.st[t][i].load();
        for (int i = 0; i < MAXLEN; ++i) for (int q = 0; q < NP; ++q) { const float v = kit.lk[t][i][q]; if (!isNone(v)) l << i << ":" << q << ":" << juce::String(v, 5) << ";"; }
        tr.setProperty("P", p, nullptr); tr.setProperty("st", s, nullptr); tr.setProperty("lk", l, nullptr); k.appendChild(tr, nullptr);
    }
    st.removeChild(st.getChildWithName("KIT"), nullptr); st.appendChild(k, nullptr); st.setProperty("preset", currentPreset, nullptr);
    st.setProperty("userKit", userKitName, nullptr);
    return st;
}
// pattern: pasos, longitudes, locks y mutes · sound: máquinas, formas, mandos y nombres
static void readKitTree(Kit& kit, juce::String* names, const juce::ValueTree& k, bool pattern, bool sound) {
    if (!k.isValid()) return;
    for (int t = 0; t < juce::jmin(NT, k.getNumChildren()); ++t) {
        const auto tr = k.getChild(t);
        if (sound) { kit.mach[t] = juce::jlimit(0, NUM_MACH - 1, (int) tr.getProperty("m")); kit.shape[t] = (int) tr.getProperty("sh");
            if (names != nullptr) names[t] = tr.getProperty("name", DEF_NAME[t]).toString();
            auto P = juce::StringArray::fromTokens(tr.getProperty("P").toString(), ",", ""); for (int i = 0; i < juce::jmin(NP, P.size()); ++i) kit.P[t][i] = P[i].getFloatValue(); }
        if (pattern) { kit.len[t] = juce::jlimit(1, MAXLEN, (int) tr.getProperty("len", 16)); kit.mute[t] = (bool) tr.getProperty("mute");
            const auto s = tr.getProperty("st").toString(); for (int i = 0; i < MAXLEN; ++i) { kit.st[t][i] = i < s.length() ? (uint8_t) juce::jlimit(0, 2, (int) s[i] - (int) '0') : 0; kit.clearLocks(t, i); }
            for (auto& e : juce::StringArray::fromTokens(tr.getProperty("lk").toString(), ";", "")) { auto f = juce::StringArray::fromTokens(e, ":", "");
                if (f.size() == 3) { const int i = f[0].getIntValue(), q = f[1].getIntValue(); if (i >= 0 && i < MAXLEN && q >= 0 && q < NP) kit.lk[t][i][q] = f[2].getFloatValue(); } } }
    }
}
void PerkProcessor::getStateInformation(juce::MemoryBlock& d) { if (auto x = makeState().createXml()) copyXmlToBinary(*x, d); }
void PerkProcessor::setStateInformation(const void* data, int size) {
    auto x = getXmlFromBinary(data, size); if (!x) return; auto st = juce::ValueTree::fromXml(*x); if (!st.isValid()) return;
    readKitTree(kit, names, st.getChildWithName("KIT"), true, true);
    currentPreset = st.getProperty("preset", 0); userKitName = st.getProperty("userKit", "").toString();
    apvts.replaceState(st); engine.patChanged = true; presetChanged = true;
}

juce::File PerkProcessor::kitsDir() const {
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Emuladores").getChildFile("Perkusio").getChildFile("Kits");
}
juce::Array<juce::File> PerkProcessor::userKits() const {
    auto a = kitsDir().findChildFiles(juce::File::findFiles, false, "*.perkusio");
    struct Cmp { int compareElements(const juce::File& x, const juce::File& y) const { return x.getFileNameWithoutExtension().compareNatural(y.getFileNameWithoutExtension()); } } cmp;
    a.sort(cmp); return a;
}
bool PerkProcessor::saveUserKit(const juce::String& rawName) {
    const auto name = juce::File::createLegalFileName(rawName.trim()); if (name.isEmpty()) return false;
    auto dir = kitsDir(); if (!dir.createDirectory()) { status = juce::String::fromUTF8("No puedo crear la carpeta de kits"); return false; }
    auto st = makeState(); st.setProperty("userKit", name, nullptr); st.setProperty("perkusio", 1, nullptr);
    auto xml = st.createXml(); if (!xml || !xml->writeTo(dir.getChildFile(name + ".perkusio"))) { status = juce::String::fromUTF8("No he podido guardar el kit"); return false; }
    userKitName = name; status = juce::String::fromUTF8("Kit guardado: ") + name; presetChanged = true;
    return true;
}
bool PerkProcessor::renameUserKit(const juce::String& rawName) {
    if (userKitName.isEmpty()) return false;
    const auto name = juce::File::createLegalFileName(rawName.trim()); if (name.isEmpty() || name == userKitName) return false;
    auto from = kitsDir().getChildFile(userKitName + ".perkusio"), to = kitsDir().getChildFile(name + ".perkusio");
    if (!from.existsAsFile() || to.existsAsFile()) return false;
    if (!from.moveFileTo(to)) { status = juce::String::fromUTF8("No he podido renombrar el kit"); return false; }
    if (auto xml = juce::XmlDocument::parse(to)) { xml->setAttribute("userKit", name); xml->writeTo(to); }
    status = juce::String::fromUTF8("Kit renombrado: ") + userKitName + juce::String::fromUTF8(" → ") + name; userKitName = name; presetChanged = true;
    return true;
}
// Con "Mantener kit" encendido se carga solo el patrón (y su tempo, swing y ajustes de ritmo); el sonido sigue.
bool PerkProcessor::loadUserKit(const juce::File& f) {
    auto xml = juce::XmlDocument::parse(f); if (!xml) return false;
    auto st = juce::ValueTree::fromXml(*xml); if (!st.isValid()) return false;
    snapshot(); const bool snd = param("keepKit") < .5f;
    static const juce::StringArray soundIds { "comp", "vol", "mas0", "mas1", "mas2", "mas3", "mas4", "mas5", "mas6", "mas7" };
    for (int i = 0; i < st.getNumChildren(); ++i) { auto c = st.getChild(i); if (!c.hasProperty("id")) continue;
        const auto id = c.getProperty("id").toString();
        if (id == "run" || id == "sync" || id == "midiBase" || id == "clockOut" || id == "keepKit" || id == "pcMode") continue;
        if (!snd && soundIds.contains(id)) continue;
        if (auto* p = apvts.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float) c.getProperty("value"))); p->endChangeGesture(); } }
    readKitTree(kit, names, st.getChildWithName("KIT"), true, snd);
    if (snd) currentKit = -1;
    userKitName = f.getFileNameWithoutExtension(); engine.patChanged = true; presetChanged = true;
    status = juce::String::fromUTF8("Kit: ") + userKitName + (snd ? juce::String() : juce::String::fromUTF8(" (sonido mantenido)"));
    return true;
}
// Program Change n → patrón del kit n de MIS KITS (el primero es 0). Entra al empezar el compás; sonido, tempo y mutes siguen.
bool PerkProcessor::queueUserPattern(int n) {
    const auto kits = userKits();
    if (n < 0 || n >= kits.size()) { status = juce::String::fromUTF8("Program Change ") + juce::String(n) + juce::String::fromUTF8(": no hay kit ") + juce::String(n + 1) + juce::String::fromUTF8(" en MIS KITS"); presetChanged = true; return false; }
    auto xml = juce::XmlDocument::parse(kits[n]); if (!xml) return false;
    auto st = juce::ValueTree::fromXml(*xml); auto k = st.getChildWithName("KIT"); if (!k.isValid()) return false;
    auto tmp = std::make_unique<Kit>(); readKitTree(*tmp, nullptr, k, true, false);
    auto d = std::make_unique<KitData>(); d->from(*tmp);
    snapshot(); queuedName = kits[n].getFileNameWithoutExtension();
    engine.nextPat.push(*d);
    status = juce::String::fromUTF8("Siguiente patrón: ") + queuedName; presetChanged = true;
    return true;
}

juce::AudioProcessorEditor* PerkProcessor::createEditor() { return new PerkEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PerkProcessor(); }
