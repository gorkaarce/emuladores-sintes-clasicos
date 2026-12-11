#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace cristal;
using APF = juce::AudioParameterFloat;
using Attr = juce::AudioParameterFloatAttributes;
static juce::String pct(float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; }
static const char* const NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

juce::AudioProcessorValueTreeState::ParameterLayout CristalProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&](const char* id, const char* name, float def, std::function<juce::String(float, int)> fmt = pct) {
        l.add(std::make_unique<APF>(juce::ParameterID { id, 1 }, juce::String::fromUTF8(name), juce::NormalisableRange<float>(0.f, 1.f), def, Attr().withStringFromValueFunction(fmt))); };
    add("mbr", "Brillo", .5f); add("mdec", "Decay", .5f); add("msus", "Sustain", 0.f); add("vol", "Volumen", .7f);
    juce::NormalisableRange<float> br(10.f, 200.f, [](float a, float b, float v) { return a * std::pow(b / a, v); },
                                       [](float a, float b, float x) { return std::log(x / a) / std::log(b / a); }, [](float, float, float x) { return std::round(x); });
    l.add(std::make_unique<APF>(juce::ParameterID { "bpm", 1 }, "Tempo", br, 96.f, Attr().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v)) + " BPM"; })));
    add("swing", "Swing", 0.f, [](float v, int) { return juce::String(juce::roundToInt(50 + v * 25)) + " %"; });
    add("prob", "Probabilidad", 1.f); add("evo", "Evolución", 0.f); add("hum", "Humanizar", .2f);
    add("chR", "Coro velocidad", .25f); add("chD", "Coro profundidad", .45f); add("chM", "Coro mezcla", .45f);
    add("dlT", "Delay tiempo", .5f, [](float v, int) { static const char* d[6] = { "1/16", "1/8", "3/16", "1/4", "3/8", "1/2" }; return juce::String(d[juce::jlimit(0, 5, (int) (v * 5.99f))]); });
    add("dlF", "Delay repeticiones", .4f); add("dlM", "Delay mezcla", .3f);
    add("rvS", "Reverb tamaño", .6f); add("rvT", "Reverb tono", .55f); add("rvM", "Reverb mezcla", .4f);
    for (auto [id, nm, d] : std::vector<std::tuple<const char*, const char*, bool>> { { "chOn", "Coro", true }, { "dlOn", "Delay", true }, { "rvOn", "Reverb", true },
            { "dac", "DAC 12 bits", false }, { "clockOut", "Enviar reloj MIDI", false }, { "run", "Run", false }, { "follow", "Seguir afinación del Lirio-8", false } })
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, juce::String::fromUTF8(nm), d));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "sync", 1 }, "Reloj", juce::StringArray { "Interno", "Host", "MIDI" }, 0));
    juce::StringArray roots; for (auto* n : NN) roots.add(juce::String::fromUTF8("Tónica ") + n);
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "root", 1 }, juce::String::fromUTF8("Tónica"), roots, 2));
    juce::StringArray scs; for (int i = 0; i < NUM_SCALES; ++i) scs.add(juce::String::fromUTF8(SCALES[i].name));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "scale", 1 }, "Escala", scs, 2));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "oct", 1 }, "Octava", juce::StringArray { "2", "3", "4", "5", "6" }, 2));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "div", 1 }, "Paso", juce::StringArray { "1/8", "1/16", "1/16 tresillo", "1/32" }, 1));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "midiMode", 1 }, "Notas MIDI", juce::StringArray { "Tocar en directo", juce::String::fromUTF8("Transponer patrón") }, 0));
    l.add(std::make_unique<APF>(juce::ParameterID { "fine", 1 }, "Afinación fina", juce::NormalisableRange<float>(-50.f, 50.f, 1.f), 0.f,
                                Attr().withStringFromValueFunction([](float v, int) { return (v >= 0 ? "+" : "") + juce::String(juce::roundToInt(v)) + " ct"; })));
    return l;
}

CristalProcessor::CristalProcessor()
    : AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "CRISTAL", layout()) {
    loadVoice(0); loadPattern(0); undoStack.clear(); startTimerHz(15);
}

int CristalProcessor::getNumPrograms() { return NUM_VOICES; }
const juce::String CristalProcessor::getProgramName(int i) { return i >= 0 && i < NUM_VOICES ? juce::String::fromUTF8(VOICES[i].name) : juce::String(); }

void CristalProcessor::prepareToPlay(double s, int bs) { sr = s; engine.setPatch(patch); engine.prepare(s, bs); }

Params CristalProcessor::params() const {
    Params P; P.mbr = param("mbr"); P.mdec = param("mdec"); P.msus = param("msus"); P.vol = param("vol"); P.bpm = param("bpm"); P.swing = param("swing");
    P.prob = param("prob"); P.evo = param("evo"); P.hum = param("hum"); P.chR = param("chR"); P.chD = param("chD"); P.chM = param("chM");
    P.dlT = param("dlT"); P.dlF = param("dlF"); P.dlM = param("dlM"); P.rvS = param("rvS"); P.rvT = param("rvT"); P.rvM = param("rvM"); P.fine = param("fine");
    P.chOn = param("chOn") > .5f; P.dlOn = param("dlOn") > .5f; P.rvOn = param("rvOn") > .5f; P.dac = param("dac") > .5f; P.run = param("run") > .5f;
    P.syncMode = juce::jlimit(0, 2, (int) param("sync")); P.root = juce::jlimit(0, 11, (int) param("root")); P.scale = juce::jlimit(0, NUM_SCALES - 1, (int) param("scale"));
    P.oct = 2 + juce::jlimit(0, 4, (int) param("oct")); P.divIdx = juce::jlimit(0, 3, (int) param("div")); P.midiMode = (int) param("midiMode"); P.follow = param("follow") > .5f;
    return P;
}

void CristalProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd; const Params P = params();
    bool playing = false; double ppq = 0, bpm = 120;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { playing = pos->getIsPlaying(); if (auto p = pos->getPpqPosition()) ppq = *p; if (auto b = pos->getBpm()) bpm = *b; }
    buf.clear(); engine.process(buf, midi, P, playing, ppq, bpm); midi.clear();
    if (param("clockOut") > .5f && P.syncMode != 2) clockOut.process(midi, buf.getNumSamples(), P.syncMode == 1 ? playing : P.run, engine.bpmNow.load(), sr, P.syncMode == 1, ppq);
    else if (clockOut.was) clockOut.process(midi, buf.getNumSamples(), false, 120, sr, false, 0);
}

void CristalProcessor::timerCallback() {
    const int r = engine.reqRoot.exchange(-1); if (r >= 0) { setParam("root", (float) r); status = juce::String::fromUTF8("Tónica ") + NN[r]; uiRefresh = true; }
    const int f = engine.reqFine.exchange(-999); if (f != -999) { setFine(f); status = juce::String::fromUTF8("Afinado al Lirio-8"); uiRefresh = true; }
}

void CristalProcessor::loadVoice(int i) {
    if (i < 0 || i >= NUM_VOICES) return; currentVoice = i; const auto& v = VOICES[i];
    patch.name = juce::String::fromUTF8(v.name); patch.alg = v.alg; patch.fb = v.fb; patch.spd = v.lfo[0]; patch.dly = v.lfo[1]; patch.pmd = v.lfo[2]; patch.amd = v.lfo[3]; patch.wave = v.lfo[4]; patch.pms = v.pms;
    for (int k = 0; k < 6; ++k) { const int* a = v.ops[k]; auto& o = patch.ops[k];
        o.c = a[0]; o.f = a[1]; o.d = a[2]; o.ol = a[3]; for (int j = 0; j < 4; ++j) { o.R[j] = a[4 + j]; o.L[j] = a[8 + j]; } o.vs = a[12]; o.ams = a[13]; o.rs = a[14]; o.fx = a[15]; o.on = 1; }
    patchChanged(); uiRefresh = true; status = patch.name;
}

void CristalProcessor::loadPattern(int i) {
    if (i < 0 || i >= NUM_PATTERNS) return; snapshot(); const auto& p = PATTERNS[i];
    auto tk = juce::StringArray::fromTokens(p.s, " ", ""); tk.removeEmptyStrings(); engine.seq.len = p.len;
    for (int k = 0; k < MAXSTEPS; ++k) { const auto x = k < tk.size() ? tk[k] : juce::String(".");
        if (x == ".") { engine.seq.d[k] = -1; engine.seq.v[k] = .75f; engine.seq.g[k] = .6f; }
        else { engine.seq.d[k] = x.getIntValue(); engine.seq.v[k] = x.containsChar('!') ? 1.f : .75f; engine.seq.g[k] = x.containsChar('~') ? 1.6f : .6f; } }
    const int di = p.div > .4f ? 0 : p.div > .2f ? 1 : p.div > .15f ? 2 : 3; setParam("div", (float) di);
    uiRefresh = true; status = juce::String::fromUTF8("Patrón: ") + juce::String::fromUTF8(p.name);
}

void CristalProcessor::generate(int style) { // 0 arpegio 1 cascada 2 ostinato 3 destellos 4 aleatorio
    snapshot(); auto& S = engine.seq; const int top = SCALES[(int) param("scale")].n * 2, L = S.len; const int base = rnd.nextInt(3) * 2;
    auto pickF = [this](std::initializer_list<float> v) { return *(v.begin() + rnd.nextInt((int) v.size())); };
    for (int i = 0; i < MAXSTEPS; ++i) { S.d[i] = -1; S.v[i] = .75f; S.g[i] = .6f; }
    if (style == 0) { std::vector<int> ch; for (int x : { 0, 2, 4, 7, 9, 11, 14 }) if (x <= top) ch.push_back(x); bool up = true; int k = 0;
        for (int i = 0; i < L; ++i) { S.d[i] = ch[(size_t) k]; k += up ? 1 : -1; if (k >= (int) ch.size() - 1) up = false; if (k <= 0) up = true; } }
    else if (style == 1) { for (int i = 0; i < L; ++i) S.d[i] = juce::jmax(0, top - (i % 8) * 2 - (i / 8) * 2 - (i % 2)); }
    else if (style == 2) { const int cl = 3 + rnd.nextInt(3); int cell[5]; for (int k = 0; k < cl; ++k) cell[k] = base + rnd.nextInt(7);
        static const int lens[6] = { 5, 6, 7, 9, 12, 16 }; S.len = lens[rnd.nextInt(6)]; for (int i = 0; i < S.len; ++i) S.d[i] = cell[i % cl]; }
    else if (style == 3) { for (int i = 0; i < L; ++i) if (rnd.nextFloat() < .35f) { S.d[i] = 7 + rnd.nextInt(juce::jmax(1, top - 6)); S.v[i] = rnd.nextFloat() < .3f ? 1.f : .6f; S.g[i] = pickF({ .6f, 1, 1.6f }); } }
    else { static const int mv[8] = { -2, -1, -1, 1, 1, 2, 3, -3 }; int d = base + 4;
        for (int i = 0; i < L; ++i) if (rnd.nextFloat() < .8f) { d = juce::jlimit(0, top, d + mv[rnd.nextInt(8)]); S.d[i] = d; S.v[i] = pickF({ .55f, .75f, .75f, 1 }); S.g[i] = pickF({ .4f, .6f, .6f, 1 }); } }
    uiRefresh = true;
}

void CristalProcessor::snapshot() {
    SeqSnap s; for (int i = 0; i < MAXSTEPS; ++i) { s.d[i] = engine.seq.d[i]; s.v[i] = engine.seq.v[i]; s.g[i] = engine.seq.g[i]; } s.len = engine.seq.len;
    undoStack.push_back(s); if (undoStack.size() > 30) undoStack.erase(undoStack.begin());
}
void CristalProcessor::undo() {
    if (undoStack.empty()) return; const auto s = undoStack.back(); undoStack.pop_back();
    for (int i = 0; i < MAXSTEPS; ++i) { engine.seq.d[i] = s.d[i]; engine.seq.v[i] = s.v[i]; engine.seq.g[i] = s.g[i]; } engine.seq.len = s.len; uiRefresh = true;
}
void CristalProcessor::tuneToHz(double hz) {
    if (!(hz > 0)) return; const double m = 69 + 12 * std::log2(hz / 440.0); const int n = (int) std::round(m);
    setParam("root", (float) (((n % 12) + 12) % 12)); setFine((int) std::round((m - n) * 100)); status = "Afinado a " + juce::String(hz, 1) + " Hz"; uiRefresh = true;
}

// ---------- estado
void CristalProcessor::getStateInformation(juce::MemoryBlock& d) {
    auto st = apvts.copyState(); juce::ValueTree p("PATCH");
    p.setProperty("name", patch.name, nullptr);
    juce::String hdr; hdr << patch.alg << "," << patch.fb << "," << patch.spd << "," << patch.dly << "," << patch.pmd << "," << patch.amd << "," << patch.wave << "," << patch.pms; p.setProperty("h", hdr, nullptr);
    for (int k = 0; k < 6; ++k) { const auto& o = patch.ops[k]; juce::String s; s << o.c << "," << o.f << "," << o.d << "," << o.ol;
        for (int j = 0; j < 4; ++j) s << "," << o.R[j]; for (int j = 0; j < 4; ++j) s << "," << o.L[j]; s << "," << o.vs << "," << o.ams << "," << o.rs << "," << o.fx << "," << o.on; p.setProperty("op" + juce::String(k), s, nullptr); }
    juce::String q; q << engine.seq.len.load(); for (int i = 0; i < MAXSTEPS; ++i) q << ";" << engine.seq.d[i].load() << ":" << engine.seq.v[i].load() << ":" << engine.seq.g[i].load();
    p.setProperty("seq", q, nullptr); p.setProperty("voice", currentVoice, nullptr); p.setProperty("kOct", kOct, nullptr);
    st.removeChild(st.getChildWithName("PATCH"), nullptr); st.appendChild(p, nullptr);
    if (auto x = st.createXml()) copyXmlToBinary(*x, d);
}
void CristalProcessor::setStateInformation(const void* data, int size) {
    auto x = getXmlFromBinary(data, size); if (!x) return; auto st = juce::ValueTree::fromXml(*x); if (!st.isValid()) return;
    const auto p = st.getChildWithName("PATCH");
    if (p.isValid()) {
        patch.name = p.getProperty("name").toString(); auto h = juce::StringArray::fromTokens(p.getProperty("h").toString(), ",", "");
        if (h.size() == 8) { patch.alg = juce::jlimit(1, 32, h[0].getIntValue()); patch.fb = h[1].getIntValue(); patch.spd = h[2].getIntValue(); patch.dly = h[3].getIntValue(); patch.pmd = h[4].getIntValue(); patch.amd = h[5].getIntValue(); patch.wave = h[6].getIntValue(); patch.pms = h[7].getIntValue(); }
        for (int k = 0; k < 6; ++k) { auto a = juce::StringArray::fromTokens(p.getProperty("op" + juce::String(k)).toString(), ",", ""); if (a.size() < 17) continue; auto& o = patch.ops[k];
            o.c = a[0].getIntValue(); o.f = a[1].getIntValue(); o.d = a[2].getIntValue(); o.ol = a[3].getIntValue(); for (int j = 0; j < 4; ++j) { o.R[j] = a[4 + j].getIntValue(); o.L[j] = a[8 + j].getIntValue(); }
            o.vs = a[12].getIntValue(); o.ams = a[13].getIntValue(); o.rs = a[14].getIntValue(); o.fx = a[15].getIntValue(); o.on = a[16].getIntValue(); }
        auto q = juce::StringArray::fromTokens(p.getProperty("seq").toString(), ";", "");
        if (q.size() > 1) { engine.seq.len = juce::jlimit(1, MAXSTEPS, q[0].getIntValue());
            for (int i = 0; i < MAXSTEPS && i + 1 < q.size(); ++i) { auto f = juce::StringArray::fromTokens(q[i + 1], ":", ""); if (f.size() == 3) { engine.seq.d[i] = f[0].getIntValue(); engine.seq.v[i] = f[1].getFloatValue(); engine.seq.g[i] = f[2].getFloatValue(); } } }
        currentVoice = p.getProperty("voice", 0); kOct = p.getProperty("kOct", 4);
    }
    apvts.replaceState(st); patchChanged(); uiRefresh = true;
}

juce::AudioProcessorEditor* CristalProcessor::createEditor() { return new CristalEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CristalProcessor(); }
