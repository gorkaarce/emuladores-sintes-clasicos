#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace lira;
const char* const LiraProcessor::TOG_ID[6] = { "chOn", "phOn", "fzOn", "eOn", "rvOn", "run" };
static const char* const TOG_NAME[6] = { "Coro", "Phaser", "Congelar", "Eco", "Reverb", "Secuenciador" };
static const bool TOG_DEF[6] = { false, false, false, true, true, false };

juce::AudioProcessorValueTreeState::ParameterLayout LiraProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < NUM_F; ++i)
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { F_ID[i], 1 }, juce::String::fromUTF8(F_NAME[i]), juce::NormalisableRange<float>(0.f, 1.f), F_DEF[i]));
    for (int i = 0; i < NUM_S; ++i) {
        juce::StringArray o; for (int k = 0; k < S_COUNT[i]; ++k) o.add(juce::String::fromUTF8(S_LABELS[i][k]));
        l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { S_ID[i], 1 }, S_ID[i], o, S_DEF[i]));
    }
    for (int i = 0; i < 6; ++i)
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { TOG_ID[i], 1 }, TOG_NAME[i], TOG_DEF[i]));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "clockOut", 1 }, "Enviar reloj MIDI", false));
    return l;
}

LiraProcessor::LiraProcessor()
    : AudioProcessor(BusesProperties().withInput("Entrada", juce::AudioChannelSet::stereo(), true)
                                      .withInput("Micro (sidechain)", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "LIRIO8", layout()) {
    for (int i = 0; i < NUM_F; ++i) fp[i] = apvts.getRawParameterValue(F_ID[i]);
    for (int i = 0; i < NUM_S; ++i) sp[i] = apvts.getRawParameterValue(S_ID[i]);
    for (int i = 0; i < 6; ++i) tp[i] = apvts.getRawParameterValue(TOG_ID[i]);
    clkOutP = apvts.getRawParameterValue("clockOut");
    presets = juce::JSON::parse(juce::String::fromUTF8(PRESETS_JSON));
    if (auto* o = presets.getDynamicObject()) for (auto& p : o->getProperties()) presetNames.add(p.name.toString());
    for (int v = 0; v < 8; ++v) { for (int s = 0; s < 16; ++s) engine.grid[v][s] = 0; engine.pads[v] = 0; engine.lit[v] = 0; }
    loadPreset(0);
    startTimerHz(10);
}

bool LiraProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 0; i < l.inputBuses.size(); ++i) { const auto in = l.getChannelSet(true, i);
        if (!(in.isDisabled() || in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono())) return false; }
    return true;
}

void LiraProcessor::prepareToPlay(double sampleRate, int bs) {
    // conservar la rejilla entre reinicios
    uint8_t g[8][16]; for (int v = 0; v < 8; ++v) for (int s = 0; s < 16; ++s) g[v][s] = engine.grid[v][s];
    sr = sampleRate; engine.prepare(sampleRate, bs); inCopy.setSize(2, juce::jmax(bs, 4096));
    for (int v = 0; v < 8; ++v) for (int s = 0; s < 16; ++s) engine.grid[v][s] = g[v][s];
    lastIr = -1; timerCallback();
}

void LiraProcessor::timerCallback() {
    const float r = fp[F_rSize]->load();
    if (std::abs(r - lastIr) > 0.02f) { lastIr = r; engine.setIR(r); }
}

void LiraProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd;
    Snapshot P;
    for (int i = 0; i < NUM_F; ++i) P.f[i] = fp[i]->load();
    for (int i = 0; i < NUM_S; ++i) P.s[i] = juce::jlimit(0, S_COUNT[i] - 1, (int) sp[i]->load());
    P.chOn = tp[0]->load() > .5f; P.phOn = tp[1]->load() > .5f; P.fzOn = tp[2]->load() > .5f;
    P.eOn = tp[3]->load() > .5f; P.rvOn = tp[4]->load() > .5f; P.run = tp[5]->load() > .5f;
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
    if (sendTune.exchange(false)) { // afinación del drone (voz 1) para la Cristal FM-6: CC102 nota, CC103 cents+64, canal 16
        const double f = lira::em(P.f[F_tune0], 20, 2560), m = 69 + 12 * std::log2(f / 440.0); const int n = (int) std::round(m);
        midi.addEvent(juce::MidiMessage::controllerEvent(16, 102, juce::jlimit(0, 127, n)), 0);
        midi.addEvent(juce::MidiMessage::controllerEvent(16, 103, juce::jlimit(0, 127, 64 + (int) std::round((m - n) * 100))), 0); }
    const int mode = P.s[S_seqSync];
    if (clkOutP->load() > .5f && mode != 2)
        clockOut.process(midi, buf.getNumSamples(), mode == 1 ? playing : P.run, engine.bpmNow.load(), sr, mode == 1, ppq);
    else if (clockOut.was) clockOut.process(midi, buf.getNumSamples(), false, 120, sr, false, 0);
}

void LiraProcessor::loadPreset(int i) {
    if (i < 0 || i >= presetNames.size()) return;
    currentPreset = i;
    const auto pr = presets[juce::Identifier(presetNames[i])];
    const auto s = pr["s"];
    auto setF = [this](const char* id, float v) { if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); };
    for (int k = 0; k < NUM_F; ++k) {
        if (k == F_inGain || k == F_vol) continue; // no tocar la entrada ni el volumen general
        float v = F_DEF[k]; if (s.hasProperty(F_ID[k])) v = (float) (double) s[F_ID[k]]; setF(F_ID[k], v);
    }
    for (int k = 0; k < NUM_S; ++k) {
        if (k == S_seqSync || k == S_midiMode || k == S_inDest) continue;
        int idx = S_DEF[k];
        if (s.hasProperty(S_ID[k])) {
            const auto v = s[S_ID[k]]; const juce::String str = v.toString();
            if (k == S_root) idx = (int) v;
            else for (int o = 0; o < S_COUNT[k]; ++o) if (str == juce::String::fromUTF8(S_KEYS[k][o])) idx = o;
        }
        if (auto* p = apvts.getParameter(S_ID[k])) p->setValueNotifyingHost(p->convertTo0to1((float) idx));
    }
    for (int v = 0; v < 8; ++v) for (int st = 0; st < 16; ++st) engine.grid[v][st] = 0;
    const auto g = pr["g"];
    if (g.isArray()) for (int v = 0; v < juce::jmin(8, g.size()); ++v) { const auto row = g[v]; if (row.isArray()) for (int k = 0; k < row.size(); ++k) { const int st = (int) row[k]; if (st >= 0 && st < 16) engine.grid[v][st] = 1; } }
    engine.gridChanged = true; presetChanged = true;
}

void LiraProcessor::randomGrid() {
    juce::Random r; for (int v = 0; v < 8; ++v) for (int s = 0; s < 16; ++s) engine.grid[v][s] = r.nextFloat() < (v >= 4 ? .12f : .06f) ? 1 : 0;
    engine.gridChanged = true;
}
void LiraProcessor::clearGrid() { for (int v = 0; v < 8; ++v) for (int s = 0; s < 16; ++s) engine.grid[v][s] = 0; engine.gridChanged = true; }

void LiraProcessor::fitDrones() {
    const int oct = 2 + (int) sp[S_oct]->load(), root = (int) sp[S_root]->load(); const int b = 12 * oct + root;
    auto m2f = [](float m) { return 440.f * std::exp2((m - 69.f) / 12.f); };
    const float f[4] = { m2f((float) b), m2f((float) b) * 1.004f, m2f((float) b + 7), m2f((float) b + 7) * 1.003f };
    for (int i = 0; i < 4; ++i) { const float x = juce::jlimit(20.f, 2560.f, f[i]);
        if (auto* p = apvts.getParameter(F_ID[F_tune0 + i])) p->setValueNotifyingHost(std::log(x / 20.f) / std::log(128.f)); }
}

juce::String LiraProcessor::gridToString() const {
    juce::String s; for (int v = 0; v < 8; ++v) for (int st = 0; st < 16; ++st) s << (engine.grid[v][st] ? "1" : "0"); return s;
}
void LiraProcessor::gridFromString(const juce::String& s) {
    if (s.length() != 128) return;
    for (int v = 0; v < 8; ++v) for (int st = 0; st < 16; ++st) engine.grid[v][st] = s[v * 16 + st] == '1' ? 1 : 0;
    engine.gridChanged = true;
}

void LiraProcessor::getStateInformation(juce::MemoryBlock& d) {
    auto st = apvts.copyState(); st.setProperty("grid", gridToString(), nullptr); st.setProperty("preset", currentPreset, nullptr);
    if (auto x = st.createXml()) copyXmlToBinary(*x, d);
}
void LiraProcessor::setStateInformation(const void* data, int size) {
    if (auto x = getXmlFromBinary(data, size)) {
        auto st = juce::ValueTree::fromXml(*x); if (!st.isValid()) return;
        currentPreset = st.getProperty("preset", 0); gridFromString(st.getProperty("grid").toString());
        apvts.replaceState(st); presetChanged = true;
    }
}

juce::AudioProcessorEditor* LiraProcessor::createEditor() { return new LiraEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LiraProcessor(); }
