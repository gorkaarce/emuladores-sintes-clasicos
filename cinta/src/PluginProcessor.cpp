#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using APF = juce::AudioParameterFloat;
using Attr = juce::AudioParameterFloatAttributes;
static juce::String pct(float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; }
static juce::String U(const char* s) { return juce::String::fromUTF8(s); }

juce::AudioProcessorValueTreeState::ParameterLayout CintaProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&](const juce::String& id, const juce::String& name, float def, std::function<juce::String(float, int)> fmt = pct) {
        l.add(std::make_unique<APF>(juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float>(0.f, 1.f), def, Attr().withStringFromValueFunction(fmt))); };
    auto tog = [&](const juce::String& id, const juce::String& name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, name, def)); };
    auto cho = [&](const juce::String& id, const juce::String& name, juce::StringArray c, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { id, 1 }, name, c, def)); };
    auto db = [](float v, int) { return v < .01f ? U("−∞ dB") : juce::String(20.f * std::log10(v * v * 4.f), 1) + " dB"; };

    tog("play", "Play", true);
    cho("midiMode", "Notas MIDI", { "Ignorar", "Transponer", "Tocar" }, 0);
    add("inGain", "Entrada", .5f, db);
    add("out", "Salida", .7f, [](float v, int) { return v < .01f ? U("−∞ dB") : juce::String(20.f * std::log10(v * v * 2.f), 1) + " dB"; });
    const float pans[4] = { .35f, .65f, .45f, .55f };
    for (int d = 1; d <= 4; ++d) {
        const juce::String n(d), c = "Canal " + n + " ";
        tog("on" + n, c + "activo", true);
        tog("solo" + n, c + "solo", false);
        tog("rv" + n, c + "reverso", false);
        add("vol" + n, c + "volumen", .7f);
        add("pan" + n, c + "pan", pans[d - 1], [](float v, int) { const int p = juce::roundToInt((v - .5f) * 200); return p == 0 ? juce::String("C") : (p < 0 ? "L" + juce::String(-p) : "R" + juce::String(p)); });
        l.add(std::make_unique<APF>(juce::ParameterID { "spd" + n, 1 }, c + "velocidad", juce::NormalisableRange<float>(-24.f, 24.f, .01f), 0.f,
            Attr().withStringFromValueFunction([](float v, int) { return (v > 0 ? "+" : "") + juce::String(v, 2) + " st  x" + juce::String(std::exp2(v / 12.f), 2); })));
        add("flt" + n, c + "filtro", .5f, [](float v, int) { if (std::abs(v - .5f) < .01f) return juce::String("Plano");
            return v < .5f ? "PB " + juce::String(juce::roundToInt(cinta::em(v / .5f, 200.f, 20000.f))) + " Hz" : "PA " + juce::String(juce::roundToInt(cinta::em((v - .5f) / .5f, 20.f, 5000.f))) + " Hz"; });
        add("st" + n, c + "inicio", 0.f);
        add("ln" + n, c + "longitud", 1.f);
        add("fx" + n, c + U("envío a efectos"), 1.f);
        tog("gr" + n, c + "granular", false);
        cho("lfoShape" + n, c + "LFO forma", { "Seno", U("Triángulo"), "Rampa", "Cuadrada", "Azar", "Deriva" }, 0);
        add("lfoRate" + n, c + "LFO velocidad", .3f, [](float v, int) { const float hz = cinta::em(v, .01f, 8.f); return hz < 1 ? juce::String(1.f / hz, 1) + " s" : juce::String(hz, 2) + " Hz"; });
        auto bip = [](float v, int) { const int p = juce::roundToInt(v * 100); return (p > 0 ? "+" : "") + juce::String(p) + " %"; };
        l.add(std::make_unique<APF>(juce::ParameterID { "lfoSt" + n, 1 }, c + "LFO inicio", juce::NormalisableRange<float>(-1.f, 1.f), 0.f, Attr().withStringFromValueFunction(bip)));
        l.add(std::make_unique<APF>(juce::ParameterID { "lfoEn" + n, 1 }, c + "LFO final", juce::NormalisableRange<float>(-1.f, 1.f), 0.f, Attr().withStringFromValueFunction(bip)));
        l.add(std::make_unique<APF>(juce::ParameterID { "scan" + n, 1 }, c + "avance", juce::NormalisableRange<float>(-2.f, 2.f, .001f), .5f,
            Attr().withStringFromValueFunction([](float v, int) { return std::abs(v) < .005f ? U("Congelado") : "x" + juce::String(v, 2); })));
        add("gSize" + n, c + U("grano tamaño"), .4f, [](float v, int) { return juce::String(juce::roundToInt(cinta::em(v, .01f, 1.f) * 1000)) + " ms"; });
        add("gDens" + n, c + "grano densidad", .4f, [](float v, int) { return juce::String(cinta::em(v, .5f, 80.f), 1) + " /s"; });
        add("gSpray" + n, c + U("grano dispersión"), .2f);
    }
    // CINTA
    tog("tOn", "Cinta", true);
    cho("tModel", U("Máquina de cinta"), { U("Bobina 1/4\""), "Casete", "Microcasete" }, 0);
    add("wow", "Wow", .25f); add("flut", "Flutter", .15f); add("sat", U("Saturación"), .3f); add("hiss", "Siseo", .1f); add("age", "Edad", .2f); add("dis", "Desintegrar", 0.f);
    // CORO
    tog("cOn", "Coro", false);
    add("cRate", "Coro velocidad", .3f, [](float v, int) { return juce::String(cinta::em(v, .08f, 6.f), 2) + " Hz"; });
    add("cDepth", "Coro profundidad", .5f); add("cMix", "Coro mezcla", .5f);
    // ECO
    tog("eOn", "Eco", true);
    cho("eModel", "Modelo de eco", { "Space Echo RE-201", "Echoplex EP-3", "Echorec (tambor)", "Revox (Frippertronics)" }, 0);
    cho("eHeads", "Cabezales", { "1", "2", "3", "1+2", "2+3", "1+3", "1+2+3", "1+2+3+4" }, 4);
    add("eRate", "Eco ritmo", .5f); add("eInt", "Eco intensidad", .45f); add("eVol", "Eco nivel", .45f);
    add("eBass", "Eco graves", .3f); add("eTreb", "Eco agudos", .5f); add("eWow", "Eco wow", .3f);
    // MUELLE
    tog("mOn", "Muelle", false);
    add("mDec", "Muelle decay", .5f); add("mTone", "Muelle tono", .5f); add("mMix", "Muelle mezcla", .3f);
    // NUBE
    tog("nOn", "Nube", false); tog("nFrz", "Congelar", false);
    add("nSize", U("Nube tamaño"), .4f, [](float v, int) { return juce::String(juce::roundToInt(cinta::em(v, .02f, .6f) * 1000)) + " ms"; });
    add("nDens", "Nube densidad", .4f, [](float v, int) { return juce::String(cinta::em(v, 1.f, 60.f), 1) + " /s"; });
    add("nSpread", U("Nube dispersión"), .5f, [](float v, int) { return juce::String(cinta::em(v, .1f, 7.5f), 2) + " s"; });
    add("nPitch", "Nube tono", 0.f); add("nMix", "Nube mezcla", .4f);
    // REVERB
    tog("rOn", "Reverb", true);
    add("rSize", U("Reverb tamaño"), .6f); add("rMix", "Reverb mezcla", .25f);
    return l;
}

CintaProcessor::CintaProcessor()
    : AudioProcessor(BusesProperties().withInput("Entrada", juce::AudioChannelSet::stereo(), true)
                                      .withInput("Micro (sidechain)", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "CINTA", layout()) {
    formats.registerBasicFormats();
    lastDir = libraryDir().isDirectory() ? libraryDir() : juce::File::getSpecialLocation(juce::File::userDesktopDirectory);
}

int CintaProcessor::getNumPrograms() { return NUM_PRESETS; }
const juce::String CintaProcessor::getProgramName(int i) { return i >= 0 && i < NUM_PRESETS ? U(PRESETS[i].name) : juce::String(); }

bool CintaProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 0; i < l.inputBuses.size(); ++i) { const auto in = l.getChannelSet(true, i);
        if (!(in.isDisabled() || in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono())) return false; }
    return true;
}

void CintaProcessor::prepareToPlay(double s, int bs) { engine.prepare(s, bs); inCopy.setSize(2, juce::jmax(bs, 4096)); }

static float pv(const juce::AudioProcessorValueTreeState& s, const juce::String& id) { return s.getRawParameterValue(id)->load(); }

cinta::Params CintaProcessor::snapshot() const {
    cinta::Params P; const auto& a = apvts;
    P.play = pv(a, "play") > .5f; P.midiMode = (int) pv(a, "midiMode"); P.inGain = pv(a, "inGain"); P.out = pv(a, "out");
    for (int d = 0; d < 4; ++d) { const juce::String n(d + 1); auto& D = P.d[d];
        D.on = pv(a, "on" + n) > .5f; D.solo = pv(a, "solo" + n) > .5f; D.rev = pv(a, "rv" + n) > .5f; D.vol = pv(a, "vol" + n); D.pan = pv(a, "pan" + n);
        D.spd = pv(a, "spd" + n); D.flt = pv(a, "flt" + n); D.st = pv(a, "st" + n); D.ln = pv(a, "ln" + n); D.fx = pv(a, "fx" + n);
        D.gran = pv(a, "gr" + n) > .5f; D.lfoShape = (int) pv(a, "lfoShape" + n); D.lfoRate = pv(a, "lfoRate" + n); D.lfoSt = pv(a, "lfoSt" + n); D.lfoEn = pv(a, "lfoEn" + n);
        D.scan = pv(a, "scan" + n); D.gSize = pv(a, "gSize" + n); D.gDens = pv(a, "gDens" + n); D.gSpray = pv(a, "gSpray" + n); }
    P.tOn = pv(a, "tOn") > .5f; P.tModel = (int) pv(a, "tModel"); P.wow = pv(a, "wow"); P.flut = pv(a, "flut"); P.sat = pv(a, "sat"); P.hiss = pv(a, "hiss"); P.age = pv(a, "age"); P.dis = pv(a, "dis");
    P.cOn = pv(a, "cOn") > .5f; P.cRate = pv(a, "cRate"); P.cDepth = pv(a, "cDepth"); P.cMix = pv(a, "cMix");
    P.eOn = pv(a, "eOn") > .5f; P.eModel = (int) pv(a, "eModel"); P.eHeads = (int) pv(a, "eHeads"); P.eRate = pv(a, "eRate"); P.eInt = pv(a, "eInt"); P.eVol = pv(a, "eVol");
    P.eBass = pv(a, "eBass"); P.eTreb = pv(a, "eTreb"); P.eWow = pv(a, "eWow");
    P.mOn = pv(a, "mOn") > .5f; P.mDec = pv(a, "mDec"); P.mTone = pv(a, "mTone"); P.mMix = pv(a, "mMix");
    P.nOn = pv(a, "nOn") > .5f; P.nFrz = pv(a, "nFrz") > .5f; P.nSize = pv(a, "nSize"); P.nDens = pv(a, "nDens"); P.nSpread = pv(a, "nSpread"); P.nPitch = pv(a, "nPitch"); P.nMix = pv(a, "nMix");
    P.rOn = pv(a, "rOn") > .5f; P.rSize = pv(a, "rSize"); P.rMix = pv(a, "rMix");
    return P;
}

void CintaProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd;
    const auto P = snapshot();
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
    auto outBus = getBusBuffer(buf, false, 0);
    engine.process(outBus, inPtr, midi, P);
    midi.clear();
}

// ---------------- cintas
juce::File CintaProcessor::libraryDir() const {
    const auto desk = juce::File::getSpecialLocation(juce::File::userDesktopDirectory);
    for (auto f : { desk.getChildFile("Emuladores").getChildFile("Biblioteca"), desk.getChildFile("Biblioteca"),
                    juce::File("G:\\Mi unidad\\Biblioteca"), juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Desktop/Emuladores/Biblioteca") })
        if (f.isDirectory()) return f;
    return {};
}

bool CintaProcessor::loadFile(int d, const juce::File& f) {
    if (d < 0 || d > 3 || !f.existsAsFile()) return false;
    std::unique_ptr<juce::AudioFormatReader> r(formats.createReaderFor(f));
    if (!r || r->lengthInSamples < 256) return false;
    const int n = (int) std::min<juce::int64>(r->lengthInSamples, (juce::int64) (r->sampleRate * 600.0)); // máx. 10 min
    auto s = std::make_shared<cinta::SampleData>();
    const int nc = juce::jlimit(1, 2, (int) r->numChannels);
    s->buf.setSize(nc, n); r->read(&s->buf, 0, n, 0, true, nc > 1);
    s->rate = r->sampleRate; s->path = f.getFullPathName(); s->name = f.getFileNameWithoutExtension();
    const int P = 1024; s->pmin.assign(P, 0.f); s->pmax.assign(P, 0.f);
    for (int c = 0; c < nc; ++c) { const float* x = s->buf.getReadPointer(c);
        for (int i = 0; i < n; ++i) { const int k = (int) ((juce::int64) i * P / n); s->pmin[(size_t) k] = juce::jmin(s->pmin[(size_t) k], x[i]); s->pmax[(size_t) k] = juce::jmax(s->pmax[(size_t) k], x[i]); } }
    prev[(size_t) d] = cur[(size_t) d]; cur[(size_t) d] = s;
    engine.deck[d].smp.store(s.get());
    lastDir = f.getParentDirectory(); ++version;
    return true;
}

void CintaProcessor::clearDeck(int d) {
    engine.deck[d].smp.store(nullptr); prev[(size_t) d] = cur[(size_t) d]; cur[(size_t) d].reset(); ++version;
}

bool CintaProcessor::loadRandom(int d, int kind) {
    auto root = libraryDir(); if (!root.isDirectory()) root = lastDir;
    if (!root.isDirectory()) return false;
    juce::Array<juce::File> files;
    auto collect = [&](const juce::File& dir) { files.addArray(dir.findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.ogg")); };
    if (kind == 1 && root.getChildFile("Drones").isDirectory()) collect(root.getChildFile("Drones"));
    else if (kind == 2 && root.getChildFile("Texturas").isDirectory()) collect(root.getChildFile("Texturas"));
    else if (root.getChildFile("Drones").isDirectory()) { collect(root.getChildFile("Drones")); collect(root.getChildFile("Texturas")); }
    else collect(root);
    if (files.isEmpty()) return false;
    return loadFile(d, files[rnd.nextInt(files.size())]);
}

void CintaProcessor::fillRandom() {
    static const float semis[] = { -12, -7, -5, 0, 0, 0, 5, 7, 12 };
    for (int d = 0; d < 4; ++d) {
        loadRandom(d, d < 2 ? 1 : 2); const juce::String n(d + 1);
        setParam("on" + n, 1); setParam("solo" + n, 0); setParam("spd" + n, semis[rnd.nextInt(9)]);
        setParam("st" + n, rnd.nextFloat() * .5f); setParam("ln" + n, .15f + rnd.nextFloat() * .6f);
        setParam("rv" + n, rnd.nextFloat() < .25f ? 1.f : 0.f); setParam("vol" + n, d < 2 ? .7f : .5f);
    }
}

void CintaProcessor::setParam(const juce::String& id, float v) {
    if (auto* p = apvts.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); }
}

void CintaProcessor::loadPreset(int i) {
    if (i < 0 || i >= NUM_PRESETS) return;
    currentPreset = i;
    // todo a valores por defecto menos lo que no es del preset (activación de canales, solos, longitudes se restauran también)
    for (auto* p : getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(p)) {
        const auto id = rp->getParameterID(); if (id == "play" || id == "midiMode" || id == "inGain" || id == "out") continue;
        rp->setValueNotifyingHost(rp->getDefaultValue()); }
    auto tk = juce::StringArray::fromTokens(U(PRESETS[i].values), " ", ""); tk.removeEmptyStrings();
    for (auto& t : tk) setParam(t.upToFirstOccurrenceOf("=", false, false), t.fromFirstOccurrenceOf("=", false, false).getFloatValue());
    ++version;
}

void CintaProcessor::getStateInformation(juce::MemoryBlock& data) {
    auto st = apvts.copyState(); st.setProperty("preset", currentPreset, nullptr);
    for (int d = 0; d < 4; ++d) st.setProperty("file" + juce::String(d + 1), cur[(size_t) d] ? cur[(size_t) d]->path : juce::String(), nullptr);
    if (auto x = st.createXml()) copyXmlToBinary(*x, data);
}
void CintaProcessor::setStateInformation(const void* data, int size) {
    if (auto x = getXmlFromBinary(data, size)) { auto st = juce::ValueTree::fromXml(*x); if (!st.isValid()) return;
        currentPreset = st.getProperty("preset", 0); apvts.replaceState(st);
        for (int d = 0; d < 4; ++d) { const auto path = st.getProperty("file" + juce::String(d + 1)).toString();
            if (path.isNotEmpty() && juce::File::isAbsolutePath(path)) loadFile(d, juce::File(path)); else clearDeck(d); }
        ++version; }
}

juce::AudioProcessorEditor* CintaProcessor::createEditor() { return new CintaEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CintaProcessor(); }
