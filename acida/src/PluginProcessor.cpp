#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace acida;
using APF = juce::AudioParameterFloat;
using Attr = juce::AudioParameterFloatAttributes;

static juce::String pct(float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; }

juce::AudioProcessorValueTreeState::ParameterLayout AcidaProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&](const char* id, const char* name, float def, std::function<juce::String(float, int)> fmt = pct) {
        l.add(std::make_unique<APF>(juce::ParameterID { id, 1 }, juce::String::fromUTF8(name), juce::NormalisableRange<float>(0.f, 1.f), def, Attr().withStringFromValueFunction(fmt))); };
    add("tune", "Afinación", .5f, [](float v, int) { const float s = (v - .5f) * 24.f; return (s > 0 ? "+" : "") + juce::String(s, 1) + " st"; });
    add("cut", "Cut off", .35f, [](float v, int) { return juce::String(juce::roundToInt(55.f * std::exp2(v * 6.3f))) + " Hz"; });
    add("res", "Resonance", .7f);
    add("env", "Env mod", .5f);
    add("dec", "Decay", .35f, [](float v, int) { return juce::String(juce::roundToInt(200.f * std::pow(12.5f, v))) + " ms"; });
    add("acc", "Accent", .7f);
    add("vol", "Volumen", .7f);
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "wave", 1 }, "Onda", juce::StringArray { "Sierra", "Cuadrada" }, 0));
    l.add(std::make_unique<APF>(juce::ParameterID { "bpm", 1 }, "Tempo", juce::NormalisableRange<float>(60.f, 200.f, .5f), 125.f,
                                Attr().withStringFromValueFunction([](float v, int) { return juce::String(v, 1) + " BPM"; })));
    add("swing", "Swing", 0.f, [](float v, int) { return juce::String(juce::roundToInt(50 + v * 25)) + " %"; });
    add("dens", "Densidad", .65f);
    add("chaos", "Caos", .45f);
    add("evo", "Evolución", 0.f);
    add("inGain", "Ganancia entrada", .5f, [](float v, int) { return v < .01f ? juce::String::fromUTF8("−∞ dB") : juce::String(20.f * std::log10(v * v * 4.f), 1) + " dB"; });
    add("drive", "Drive", .5f);
    add("tone", "Tono", .5f);
    add("dlev", "Nivel", .55f);
    add("etime", "Tiempo", .4f, [](float v, int) { static const char* d[6] = { "1/16", "1/8", "3/16", "1/4", "3/8", "1/2" }; return juce::String(d[juce::jlimit(0, 5, (int) (v * 5.99f))]); });
    add("efb", "Repeticiones", .35f);
    add("emix", "Mezcla", .2f);
    juce::StringArray sc; for (auto* s : { "Menor", "Frigia", "Dórica", "Pentatónica menor", "Blues", "Cromática" }) sc.add(juce::String::fromUTF8(s));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "scale", 1 }, "Escala", sc, 0));
    juce::StringArray tr; for (int i = -12; i <= 12; ++i) tr.add((i > 0 ? "+" : "") + juce::String(i));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "transpose", 1 }, juce::String::fromUTF8("Transposición"), tr, 12));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "sync", 1 }, "Reloj", juce::StringArray { "Interno", "Host", "MIDI" }, 0));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "clockOut", 1 }, "Enviar reloj MIDI", false));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "midiMode", 1 }, "Notas MIDI", juce::StringArray { "Tocar", "Transponer" }, 0));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "dOn", 1 }, juce::String::fromUTF8("Distorsión"), false));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "eOn", 1 }, "Delay", true));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "run", 1 }, "Run", false));
    return l;
}

AcidaProcessor::AcidaProcessor()
    : AudioProcessor(BusesProperties().withInput("Entrada", juce::AudioChannelSet::stereo(), true)
                                      .withInput("Micro (sidechain)", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "ACIDA", layout()) {
    loadPreset(0);
}

int AcidaProcessor::getNumPrograms() { return NUM_PRESETS; }
const juce::String AcidaProcessor::getProgramName(int i) { return i >= 0 && i < NUM_PRESETS ? juce::String::fromUTF8(PRESETS[i].name) : juce::String(); }

bool AcidaProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 0; i < l.inputBuses.size(); ++i) { const auto in = l.getChannelSet(true, i);
        if (!(in.isDisabled() || in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono())) return false; }
    return true;
}

void AcidaProcessor::prepareToPlay(double s, int bs) { sr = s; engine.prepare(s, bs); inCopy.setSize(2, juce::jmax(bs, 4096)); }

static float pv(const juce::AudioProcessorValueTreeState& s, const char* id) { return s.getRawParameterValue(id)->load(); }

Params AcidaProcessor::snapshotParams() const {
    Params P;
    P.tune = pv(apvts, "tune"); P.cut = pv(apvts, "cut"); P.res = pv(apvts, "res"); P.env = pv(apvts, "env"); P.dec = pv(apvts, "dec");
    P.acc = pv(apvts, "acc"); P.vol = pv(apvts, "vol"); P.wave = (int) pv(apvts, "wave");
    P.bpm = pv(apvts, "bpm"); P.swing = pv(apvts, "swing"); P.evo = pv(apvts, "evo"); P.scale = juce::jlimit(0, 5, (int) pv(apvts, "scale"));
    P.transpose = (int) pv(apvts, "transpose") - 12; P.syncMode = juce::jlimit(0, 2, (int) pv(apvts, "sync")); P.run = pv(apvts, "run") > .5f;
    P.dOn = pv(apvts, "dOn") > .5f; P.eOn = pv(apvts, "eOn") > .5f; P.drive = pv(apvts, "drive"); P.tone = pv(apvts, "tone"); P.dlev = pv(apvts, "dlev");
    P.etime = pv(apvts, "etime"); P.efb = pv(apvts, "efb"); P.emix = pv(apvts, "emix"); P.inGain = pv(apvts, "inGain"); P.midiMode = (int) pv(apvts, "midiMode");
    return P;
}

bool AcidaProcessor::isRunning() const { return engine.playingNow.load(); }

void AcidaProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd;
    const Params P = snapshotParams();
    bool playing = false; double ppq = 0, bpm = 120;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
        playing = pos->getIsPlaying(); if (auto p = pos->getPpqPosition()) ppq = *p; if (auto b = pos->getBpm()) bpm = *b; }
    // entrada de audio: bus principal (app suelta) + sidechain (micro elegido en el host), mezclados
    const juce::AudioBuffer<float>* inPtr = nullptr; juce::AudioBuffer<float> inView; const int ns = buf.getNumSamples();
    if (ns <= inCopy.getNumSamples()) {
        bool any = false;
        for (int b = 0; b < getBusCount(true); ++b) {
            auto* bus = getBus(true, b); if (bus == nullptr || !bus->isEnabled() || bus->getNumberOfChannels() == 0) continue;
            auto in = getBusBuffer(buf, true, b); const int nc = in.getNumChannels(); if (nc == 0) continue;
            for (int c = 0; c < 2; ++c) { if (!any) inCopy.copyFrom(c, 0, in, juce::jmin(c, nc - 1), 0, ns); else inCopy.addFrom(c, 0, in, juce::jmin(c, nc - 1), 0, ns); }
            any = true;
        }
        if (any) { inView.setDataToReferTo(inCopy.getArrayOfWritePointers(), 2, ns); inPtr = &inView; }
    }
    buf.clear();
    engine.process(buf, inPtr, midi, P, playing, ppq, bpm);
    midi.clear();
    if (pv(apvts, "clockOut") > .5f && P.syncMode != 2)
        clockOut.process(midi, buf.getNumSamples(), P.syncMode == 1 ? playing : P.run, engine.bpmNow.load(), sr, P.syncMode == 1, ppq);
    else if (clockOut.was) clockOut.process(midi, buf.getNumSamples(), false, 120, sr, false, 0);
}

void AcidaProcessor::parseInto(Pattern& p, const char* str) {
    static const char* names[13] = { "c", "c#", "d", "d#", "e", "f", "f#", "g", "g#", "a", "a#", "b", "C" };
    auto tk = juce::StringArray::fromTokens(juce::String(str), " ", ""); tk.removeEmptyStrings();
    p.len = juce::jlimit(1, 16, tk.size());
    for (int i = 0; i < 16; ++i) {
        Step s; if (i < tk.size()) { const auto x = tk[i];
            if (x == "_") s.t = TIE;
            else if (x != ".") { s.t = NOTE; const auto nm = x.upToFirstOccurrenceOf(":", false, false), fl = x.fromFirstOccurrenceOf(":", false, false);
                for (int k = 0; k < 13; ++k) if (nm == names[k]) s.n = k;
                s.u = fl.containsChar('u'); s.d = fl.containsChar('d'); s.a = fl.containsChar('a'); s.s = fl.containsChar('s'); } }
        p.st[i] = s.pack();
    }
}

void AcidaProcessor::loadPreset(int i) {
    if (i < 0 || i >= NUM_PRESETS) return;
    snapshot(); currentPreset = i; const auto& pr = PRESETS[i];
    auto set = [this](const char* id, float v) { if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); };
    set("bpm", pr.bpm); set("wave", (float) pr.wave); set("cut", pr.cut); set("res", pr.res); set("env", pr.env); set("dec", pr.dec); set("acc", pr.acc);
    set("dOn", (float) pr.dOn); set("drive", pr.drive); set("tone", pr.tone); set("dlev", pr.dlev); set("etime", pr.etime); set("efb", pr.efb); set("emix", pr.emix);
    parseInto(engine.pats[engine.slot.load()], pr.pat);
    engine.patChanged = true; presetChanged = true;
}

void AcidaProcessor::snapshot() {
    auto& p = engine.pats[engine.slot.load()]; std::array<uint16_t, 17> a;
    for (int i = 0; i < 16; ++i) a[(size_t) i] = p.st[i]; a[16] = (uint16_t) p.len.load();
    undoStack.push_back(a); if (undoStack.size() > 30) undoStack.erase(undoStack.begin());
}
void AcidaProcessor::undo() {
    if (undoStack.empty()) return; auto a = undoStack.back(); undoStack.pop_back();
    auto& p = engine.pats[engine.slot.load()]; for (int i = 0; i < 16; ++i) p.st[i] = a[(size_t) i]; p.len = a[16]; engine.patChanged = true;
}
void AcidaProcessor::randomPattern() { snapshot(); Engine::generate(engine.pats[engine.slot.load()], (int) pv(apvts, "scale"), pv(apvts, "dens"), pv(apvts, "chaos"), rnd); engine.patChanged = true; }
void AcidaProcessor::mutatePattern() { snapshot(); Engine::mutate(engine.pats[engine.slot.load()], (int) pv(apvts, "scale"), rnd); engine.patChanged = true; }
void AcidaProcessor::clearPattern() { snapshot(); auto& p = engine.pats[engine.slot.load()]; for (auto& s : p.st) s = 0; engine.patChanged = true; }
void AcidaProcessor::selectSlot(int s) {
    if (s < 0 || s > 7) return;
    if (isRunning()) engine.pending = s; else { engine.slot = s; engine.pending = -1; }
    engine.patChanged = true;
}
void AcidaProcessor::preview(int n, bool up, bool down) {
    if (isRunning()) return;
    engine.previewNote = 36 + ((int) pv(apvts, "transpose") - 12) + n + 12 * ((int) up - (int) down);
}

juce::String AcidaProcessor::patternsToString() const {
    juce::String s;
    for (auto& p : engine.pats) { s << juce::String::toHexString(p.len.load()) << ":"; for (auto& st : p.st) s << juce::String::toHexString((int) st.load()).paddedLeft('0', 3); s << ";"; }
    return s;
}
void AcidaProcessor::patternsFromString(const juce::String& str) {
    auto parts = juce::StringArray::fromTokens(str, ";", ""); int k = 0;
    for (auto& part : parts) { if (part.isEmpty() || k > 7) continue;
        auto& p = engine.pats[k++]; p.len = juce::jlimit(1, 16, part.upToFirstOccurrenceOf(":", false, false).getHexValue32());
        const auto body = part.fromFirstOccurrenceOf(":", false, false);
        for (int i = 0; i < 16 && i * 3 + 3 <= body.length(); ++i) p.st[i] = (uint16_t) body.substring(i * 3, i * 3 + 3).getHexValue32(); }
    engine.patChanged = true;
}

void AcidaProcessor::getStateInformation(juce::MemoryBlock& d) {
    auto st = apvts.copyState(); st.setProperty("patterns", patternsToString(), nullptr); st.setProperty("slot", engine.slot.load(), nullptr); st.setProperty("preset", currentPreset, nullptr);
    if (auto x = st.createXml()) copyXmlToBinary(*x, d);
}
void AcidaProcessor::setStateInformation(const void* data, int size) {
    if (auto x = getXmlFromBinary(data, size)) { auto st = juce::ValueTree::fromXml(*x); if (!st.isValid()) return;
        patternsFromString(st.getProperty("patterns").toString()); engine.slot = juce::jlimit(0, 7, (int) st.getProperty("slot", 0));
        currentPreset = st.getProperty("preset", 0); apvts.replaceState(st); presetChanged = true; }
}

juce::AudioProcessorEditor* AcidaProcessor::createEditor() { return new AcidaEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AcidaProcessor(); }
