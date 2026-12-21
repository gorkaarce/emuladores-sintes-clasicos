#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace trn;
using APF = juce::AudioParameterFloat;
using Attr = juce::AudioParameterFloatAttributes;
static const float NaNf = std::numeric_limits<float>::quiet_NaN();
static juce::String U(const char* s) { return juce::String::fromUTF8(s); }
static juce::String pct(float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; }

juce::AudioProcessorValueTreeState::ParameterLayout TruenoProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto addF = [&](const juce::String& id, const juce::String& name, float def, std::function<juce::String(float, int)> fmt = pct) {
        l.add(std::make_unique<APF>(juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float>(0.f, 1.f), def, Attr().withStringFromValueFunction(fmt))); };
    auto addC = [&](const juce::String& id, const juce::String& name, juce::StringArray ch, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { id, 1 }, name, ch, def)); };
    auto addB = [&](const juce::String& id, const juce::String& name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, name, def)); };
    static const char* KN[NK] = { "Tune", "Decay", "Param 1", "Param 2", "Cutoff", "Drive", "FX send", "Level" };
    static const float KD[NK] = { .5f, .4f, .3f, .3f, 1.f, 0.f, 0.f, .75f };
    for (int t = 0; t < NT; ++t) {
        const juce::String pre = t < 4 ? "Voz " + juce::String(t + 1) + " " : U("Muestra ");
        for (int k = 0; k < NK; ++k) addF(vid(t, k), pre + KN[k], KD[k]);
        addC(sid(t, "algo"), pre + "Algo", { "1", "2", "3" }, 0);
        addC(sid(t, "mode"), pre + "Mode", { "1", "2", "3" }, 0);
        addC(sid(t, "vcf"), pre + "VCF", { "LP", "BP", "HP" }, 0);
    }
    l.add(std::make_unique<APF>(juce::ParameterID { "bpm", 1 }, "Tempo", juce::NormalisableRange<float>(30.f, 250.f, 1.f), 120.f,
                                Attr().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v)) + " BPM"; })));
    addF("dTime", "Delay time", .4f); addF("dFb", "Delay feedback", .35f); addF("fxRet", "FX return", .35f);
    addB("dSync", "Delay sync", false); addB("dVint", "Vintage BBD", false);
    addF("lRate", "LFO rate", .3f); addF("lDepth", "LFO mod level", 0.f);
    addC("lWave", "LFO wave", { "Seno", "Rampa", U("Triángulo"), "Pulso", "Doble caída", "Sierra", "Azar" }, 0);
    addC("lVoice", "LFO voz", { "1", "2", "3", "4", "5", "Todas" }, 0);
    addC("lDest", "LFO destino", { "Tune", "Decay", "Param 1", "Param 2", "Cutoff", "Drive", "FX send", "Level" }, 4);
    addB("lSync", "LFO sync", false);
    addF("cThr", "Comp threshold", .6f); addF("cRatio", "Comp ratio", .3f); addF("cRel", "Comp release", .4f); addF("cGain", "Comp gain", 0.f);
    addF("mDrive", "Master drive", 0.f); addF("mVol", "Master volume", .72f);
    addC("groove", "Groove", { "Recto", "A", "B", "C", "RND" }, 0);
    addB("lofi", "Muestra 12 bit", false);
    addC("recSrc", U("Grabar desde"), { "Entrada", "Salida" }, 1);
    addC("recBars", U("Compases a grabar"), { "1", "2", "4" }, 0);
    addC("sync", "Reloj", { "Interno", "Host", "MIDI" }, 0);
    addB("clockOut", "Enviar reloj MIDI", false);
    addB("run", "Play", false);
    for (int t = 0; t < NT; ++t) addB("mute" + juce::String(t + 1), t < 4 ? "Mute voz " + juce::String(t + 1) : U("Mute muestra"), false);
    addC("pcMode", "Program Change", { U("Patrón de mis kits"), "Preset completo" }, 0);
    return l;
}

TruenoProcessor::TruenoProcessor()
    : AudioProcessor(BusesProperties().withInput("Entrada", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TRUENO", layout()) {
    formats.registerBasicFormats();
    for (int t = 0; t < NT; ++t) { for (int k = 0; k < NK; ++k) pv[t][k] = apvts.getRawParameterValue(vid(t, k));
        pa[t] = apvts.getRawParameterValue(sid(t, "algo")); pm[t] = apvts.getRawParameterValue(sid(t, "mode")); pf[t] = apvts.getRawParameterValue(sid(t, "vcf")); }
    for (int t = 0; t < NT; ++t) pMute[t] = apvts.getRawParameterValue("mute" + juce::String(t + 1));
    loadPreset(0); undoStack.clear();
    startTimerHz(15);
}

bool TruenoProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 0; i < l.inputBuses.size(); ++i) { const auto in = l.getChannelSet(true, i);
        if (!(in.isDisabled() || in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono())) return false; }
    return true;
}

int TruenoProcessor::getNumPrograms() { return NUM_PRESETS; }
const juce::String TruenoProcessor::getProgramName(int i) { return i >= 0 && i < NUM_PRESETS ? U(PRESETS[i].name) : juce::String(); }

void TruenoProcessor::prepareToPlay(double s, int bs) { sr = s; engine.prepare(s, bs); inCopy.setSize(2, juce::jmax(bs, 4096)); }

void TruenoProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd;
    Params P;
    for (int t = 0; t < NT; ++t) { for (int k = 0; k < NK; ++k) P.v[t][k] = pv[t][k]->load();
        P.algo[t] = juce::jlimit(0, 2, (int) pa[t]->load()); P.mode[t] = juce::jlimit(0, 2, (int) pm[t]->load()); P.vcf[t] = juce::jlimit(0, 2, (int) pf[t]->load()); }
    P.bpm = param("bpm"); P.dTime = param("dTime"); P.dFb = param("dFb"); P.fxRet = param("fxRet"); P.dSync = param("dSync") > .5f; P.dVint = param("dVint") > .5f;
    P.lRate = param("lRate"); P.lDepth = param("lDepth"); P.lWave = (int) param("lWave"); P.lVoice = (int) param("lVoice"); P.lDest = juce::jlimit(0, 7, (int) param("lDest")); P.lSync = param("lSync") > .5f;
    P.cThr = param("cThr"); P.cRatio = param("cRatio"); P.cRel = param("cRel"); P.cGain = param("cGain"); P.mDrive = param("mDrive"); P.mVol = param("mVol");
    P.groove = (int) param("groove"); P.lofi = param("lofi") > .5f; P.recSrc = (int) param("recSrc"); P.recBars = 1 << juce::jlimit(0, 2, (int) param("recBars"));
    P.syncMode = juce::jlimit(0, 2, (int) param("sync")); P.run = param("run") > .5f; P.rec = rec;
    bool playing = false; double ppq = 0, bpm = 120;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { playing = pos->getIsPlaying(); if (auto p = pos->getPpqPosition()) ppq = *p; if (auto b = pos->getBpm()) bpm = *b; }
    // mutes: el parámetro manda cuando cambia (controlador, automatización); la interfaz lo sincroniza en timerCallback
    for (int t = 0; t < NT; ++t) { const bool b = pMute[t]->load() > .5f; if (b != lastMute[t].load()) { lastMute[t] = b; kit.mute[t] = b; } }
    const bool pcPattern = param("pcMode") < .5f;
    for (const auto ev : midi) { const auto m = ev.getMessage(); if (m.isProgramChange()) { const int pr = m.getProgramChangeNumber();
        if (pcPattern) juce::MessageManager::callAsync([this, pr] { queueUserPattern(pr); });
        else juce::MessageManager::callAsync([this, pr] { if (pr < NUM_PRESETS) loadPreset(pr); }); } }
    // entrada (para grabar en el canal de muestras)
    const juce::AudioBuffer<float>* inPtr = nullptr; juce::AudioBuffer<float> inView; const int ns = buf.getNumSamples();
    if (ns <= inCopy.getNumSamples()) { bool any = false;
        for (int b = 0; b < getBusCount(true); ++b) { auto* bus = getBus(true, b); if (bus == nullptr || !bus->isEnabled() || bus->getNumberOfChannels() == 0) continue;
            auto in = getBusBuffer(buf, true, b); const int nc = in.getNumChannels(); if (nc == 0) continue;
            for (int c = 0; c < 2; ++c) { if (!any) inCopy.copyFrom(c, 0, in, juce::jmin(c, nc - 1), 0, ns); else inCopy.addFrom(c, 0, in, juce::jmin(c, nc - 1), 0, ns); }
            any = true; }
        if (any) { inView.setDataToReferTo(inCopy.getArrayOfWritePointers(), 2, ns); inPtr = &inView; } }
    buf.clear();
    juce::AudioBuffer<float> outView(buf.getArrayOfWritePointers(), juce::jmin(2, buf.getNumChannels()), ns);
    engine.process(outView, inPtr, midi, P, playing, ppq, bpm);
    midi.clear();
    if (param("clockOut") > .5f && P.syncMode != 2) clockOut.process(midi, ns, P.syncMode == 1 ? playing : P.run, engine.bpmNow.load(), sr, P.syncMode == 1, ppq);
    else if (clockOut.was) clockOut.process(midi, ns, false, 120, sr, false, 0);
}

void TruenoProcessor::setParam(const juce::String& id, float v) {
    if (auto* p = apvts.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); }
}

// ---------------- grabación terminada → muestra nueva troceada por pasos
void TruenoProcessor::timerCallback() {
    // mute cambiado desde la interfaz o al cargar → parámetro (para que el controlador y Bitwig lo vean)
    for (int t = 0; t < NT; ++t) { const bool m = kit.mute[t]; if (m != lastMute[t].load()) { lastMute[t] = m; setParam("mute" + juce::String(t + 1), m ? 1.f : 0.f); } }
    if (const int a = engine.nextPat.applied.load(); a != patSeen) { patSeen = a; if (queuedName.isNotEmpty()) say(U("Patrón: ") + queuedName); queuedName.clear(); ++version; }
    if (engine.recState.load() == 3) {
        const int n = engine.recLen.load();
        if (n > 256) {
            auto s = std::make_shared<SampleData>(); s->buf.setSize(2, n); for (int c = 0; c < 2; ++c) s->buf.copyFrom(c, 0, engine.recBuf, c, 0, n);
            s->rate = sr; const auto now = juce::Time::getCurrentTime();
            s->name = U("Grabación ") + now.formatted("%H:%M:%S");
            auto dir = recordDir(); dir.createDirectory();
            auto f = dir.getChildFile("Trueno_" + now.formatted("%Y%m%d_%H%M%S") + ".wav");
            juce::WavAudioFormat wav;
            if (auto os = std::unique_ptr<juce::FileOutputStream>(f.createOutputStream())) {
                if (auto w = std::unique_ptr<juce::AudioFormatWriter>(wav.createWriterFor(os.get(), sr, 2, 24, {}, 0))) { os.release(); w->writeFromAudioSampleBuffer(s->buf, 0, n); s->path = f.getFullPathName(); } }
            const int P = 1024; s->pmin.assign(P, 0.f); s->pmax.assign(P, 0.f);
            for (int c = 0; c < 2; ++c) { const float* x = s->buf.getReadPointer(c); for (int i = 0; i < n; ++i) { const int k = (int) ((juce::int64) i * P / n); s->pmin[(size_t) k] = juce::jmin(s->pmin[(size_t) k], x[i]); s->pmax[(size_t) k] = juce::jmax(s->pmax[(size_t) k], x[i]); } }
            prev2 = prev; prev = cur; cur = s; engine.smp.store(s.get());
            sliceEqual(juce::jmin(MAXSL, 16 * engine.recBarsTaken));
            say(U("Grabado y troceado en ") + juce::String(kit.nsl.load()) + " trozos" + (s->path.isNotEmpty() ? U(" · guardado en Documentos\\Emuladores\\Trueno") : juce::String()));
        }
        engine.recState = 0; ++version;
    }
}

// ---------------- muestras
juce::File TruenoProcessor::libraryDir() const {
    const auto desk = juce::File::getSpecialLocation(juce::File::userDesktopDirectory);
    for (auto f : { desk.getChildFile("Emuladores").getChildFile("Biblioteca"), desk.getChildFile("Biblioteca"),
                    juce::File("G:\\Mi unidad\\Biblioteca"), juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Desktop/Emuladores/Biblioteca") })
        if (f.isDirectory()) return f;
    return {};
}
juce::File TruenoProcessor::recordDir() const {
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Emuladores").getChildFile("Trueno").getChildFile("Grabaciones");
}

bool TruenoProcessor::loadFile(const juce::File& f, int slices) {
    if (!f.existsAsFile()) return false;
    std::unique_ptr<juce::AudioFormatReader> r(formats.createReaderFor(f));
    if (!r || r->lengthInSamples < 64) return false;
    const int n = (int) std::min<juce::int64>(r->lengthInSamples, (juce::int64) (r->sampleRate * 120.0)); // hasta 2 minutos
    auto s = std::make_shared<SampleData>();
    const int nc = juce::jlimit(1, 2, (int) r->numChannels);
    s->buf.setSize(nc, n); r->read(&s->buf, 0, n, 0, true, nc > 1);
    s->rate = r->sampleRate; s->path = f.getFullPathName(); s->name = f.getFileNameWithoutExtension();
    const int P = 1024; s->pmin.assign(P, 0.f); s->pmax.assign(P, 0.f);
    for (int c = 0; c < nc; ++c) { const float* x = s->buf.getReadPointer(c);
        for (int i = 0; i < n; ++i) { const int k = (int) ((juce::int64) i * P / n); s->pmin[(size_t) k] = juce::jmin(s->pmin[(size_t) k], x[i]); s->pmax[(size_t) k] = juce::jmax(s->pmax[(size_t) k], x[i]); } }
    kit.nsl = 0; // mientras cambia, el motor toca la muestra entera
    prev2 = prev; prev = cur; cur = s; engine.smp.store(s.get());
    if (slices > 0) { if (n < (int) (s->rate * .6)) sliceEqual(1); else sliceEqual(slices); }
    lastDir = f.getParentDirectory(); ++version;
    return true;
}

bool TruenoProcessor::loadRandom() {
    auto root = libraryDir(); if (!root.isDirectory()) root = lastDir;
    if (!root.isDirectory()) return false;
    juce::Array<juce::File> files;
    for (auto sub : { "Texturas", "Voces", "Golpes", "Drones" }) if (root.getChildFile(sub).isDirectory()) files.addArray(root.getChildFile(sub).findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac"));
    if (files.isEmpty()) files = root.findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac");
    if (files.isEmpty()) return false;
    for (int tries = 0; tries < 6; ++tries) if (loadFile(files[rnd.nextInt(files.size())])) return true;
    return false;
}

void TruenoProcessor::clearSample() { kit.nsl = 0; engine.smp.store(nullptr); prev2 = prev; prev = cur; cur.reset(); ++version; }

void TruenoProcessor::setSlices(std::vector<int> v) {
    sortSlices(v);
    const int n = (int) juce::jmin((size_t) MAXSL, v.size());
    kit.nsl = 0; for (int i = 0; i < n; ++i) kit.sl[i] = v[(size_t) i]; kit.nsl = juce::jmax(1, n); ++version;
}
void TruenoProcessor::sortSlices(std::vector<int>& v) {
    std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
    if (v.empty() || v[0] != 0) v.insert(v.begin(), 0);
}
void TruenoProcessor::sliceEqual(int n) {
    if (!cur) return; n = juce::jlimit(1, MAXSL, n); std::vector<int> v;
    for (int i = 0; i < n; ++i) v.push_back((int) ((juce::int64) cur->len() * i / n));
    setSlices(v);
}
// detección de transitorios: subida de energía en ventanas de 5 ms con distancia mínima
void TruenoProcessor::sliceAuto() {
    if (!cur) return; const int n = cur->len(), hop = juce::jmax(64, (int) (cur->rate * .005)), nf = n / hop; if (nf < 4) return;
    std::vector<float> en((size_t) nf, 0.f);
    for (int c = 0; c < cur->buf.getNumChannels(); ++c) { const float* x = cur->buf.getReadPointer(c); for (int i = 0; i < nf; ++i) { float s = 0; for (int j = 0; j < hop; ++j) s += x[i * hop + j] * x[i * hop + j]; en[(size_t) i] += s; } }
    std::vector<float> flux((size_t) nf, 0.f); float mean = 0;
    for (int i = 1; i < nf; ++i) { const float a = std::log(1e-7f + en[(size_t) i]) - std::log(1e-7f + en[(size_t) i - 1]); flux[(size_t) i] = juce::jmax(0.f, a); mean += flux[(size_t) i]; }
    mean /= (float) nf; const int minGap = juce::jmax(2, (int) (.09 * cur->rate / hop));
    float emax = 0; for (auto e : en) emax = juce::jmax(emax, e);
    struct Pk { int i; float v; }; std::vector<Pk> pk;
    for (int i = 2; i < nf - 1; ++i) if (flux[(size_t) i] > mean * 3.f + .4f && flux[(size_t) i] >= flux[(size_t) i - 1] && flux[(size_t) i] >= flux[(size_t) i + 1] && en[(size_t) i] > emax * .002f) pk.push_back({ i, flux[(size_t) i] });
    std::sort(pk.begin(), pk.end(), [](const Pk& a, const Pk& b) { return a.v > b.v; });
    std::vector<int> chosen;
    for (auto& p : pk) { bool ok = true; for (int c : chosen) if (std::abs(c - p.i) < minGap) { ok = false; break; } if (ok) chosen.push_back(p.i); if ((int) chosen.size() >= MAXSL - 1) break; }
    std::vector<int> v { 0 }; for (int c : chosen) v.push_back(juce::jmax(0, c * hop - hop / 2));
    if (v.size() < 2) { sliceEqual(8); say(U("No encuentro golpes claros: 8 trozos iguales")); return; }
    setSlices(v); say(juce::String(kit.nsl.load()) + U(" trozos por transitorios"));
}
int TruenoProcessor::addSlice(int pos) {
    if (!cur || kit.nsl >= MAXSL) return -1; std::vector<int> v; for (int i = 0; i < kit.nsl; ++i) v.push_back(kit.sl[i]);
    v.push_back(juce::jlimit(1, cur->len() - 1, pos)); setSlices(v);
    for (int i = 0; i < kit.nsl; ++i) if (kit.sl[i] == juce::jlimit(1, cur->len() - 1, pos)) return i; return -1;
}
void TruenoProcessor::removeSlice(int i) {
    if (i <= 0 || i >= kit.nsl) return; std::vector<int> v; for (int j = 0; j < kit.nsl; ++j) if (j != i) v.push_back(kit.sl[j]); setSlices(v);
}
void TruenoProcessor::moveSlice(int i, int pos) {
    if (!cur || i <= 0 || i >= kit.nsl) return;
    const int lo = kit.sl[i - 1] + 32, hi = i + 1 < kit.nsl ? kit.sl[i + 1] - 32 : cur->len() - 32;
    if (hi > lo) kit.sl[i] = juce::jlimit(lo, hi, pos); ++version;
}

// ---------------- patrones
void TruenoProcessor::snapshot() { auto d = std::make_unique<KitData>(); d->from(kit); undoStack.push_back(std::move(d)); if (undoStack.size() > 40) undoStack.erase(undoStack.begin()); }
void TruenoProcessor::undo() { if (undoStack.empty()) return; undoStack.back()->to(kit); undoStack.pop_back(); ++version; }

static void putPattern(Kit& k, int t, const char* s) {
    const int L = juce::jlimit(1, MAXLEN, (int) std::strlen(s)); k.len[t] = L;
    for (int i = 0; i < MAXLEN; ++i) k.clearStep(t, i);
    for (int i = 0; i < L; ++i) { const char c = s[i];
        if (c == '.') continue; k.st[t][i] = c == 'X' ? 2 : 1;
        if (c >= '2' && c <= '5') k.rat[t][i] = (uint8_t) (c - '0');
        if (c == 'p') k.cond[t][i] = 2; if (c == 'q') k.cond[t][i] = 3; if (c == 'o') k.cond[t][i] = 5; if (c == 't') k.cond[t][i] = 10; }
}

void TruenoProcessor::loadPreset(int i) {
    if (i < 0 || i >= NUM_PRESETS) return;
    snapshot(); currentPreset = i; const auto& pr = PRESETS[i];
    // valores por defecto del maestro, luego lo que diga el preset
    for (auto* id : { "dTime", "dFb", "fxRet", "dSync", "dVint", "lRate", "lDepth", "lWave", "lVoice", "lDest", "lSync", "cThr", "cRatio", "cRel", "cGain", "mDrive", "mVol", "groove" })
        if (auto* p = apvts.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->getDefaultValue()); p->endChangeGesture(); }
    userKitName.clear(); const bool pat = !keepPattern;
    if (pat) for (int t = 0; t < NT; ++t) { kit.speed[t] = 4; kit.dir[t] = 0; kit.shuf[t] = 0; kit.mute[t] = false; kit.eucOn[t] = false; }
    auto tk = juce::StringArray::fromTokens(U(pr.p), " ", ""); tk.removeEmptyStrings();
    for (int j = 0; j < tk.size(); ++j) {
        const auto key = tk[j].upToFirstOccurrenceOf("=", false, false), val = tk[j].fromFirstOccurrenceOf("=", false, false);
        if (key.length() == 2 && key[0] == 'v' && j + 10 < tk.size()) { const int t = key.getTrailingIntValue() - 1; if (t < 0 || t >= NT) continue;
            setParam(sid(t, "algo"), val.getFloatValue()); setParam(sid(t, "mode"), tk[j + 1].getFloatValue()); setParam(sid(t, "vcf"), tk[j + 2].getFloatValue());
            for (int k = 0; k < NK; ++k) setParam(vid(t, k), tk[j + 3 + k].getFloatValue());
            j += 10; continue; }
        if (!pat && (key == "g" || key == "bpm" || key.startsWith("sp") || key.startsWith("dr") || key.startsWith("sh"))) continue;
        if (key == "g") setParam("groove", val.getFloatValue());
        else if (key.startsWith("sp")) kit.speed[juce::jlimit(0, NT - 1, key.getTrailingIntValue() - 1)] = val.getIntValue();
        else if (key.startsWith("dr")) kit.dir[juce::jlimit(0, NT - 1, key.getTrailingIntValue() - 1)] = val.getIntValue();
        else if (key.startsWith("sh")) kit.shuf[juce::jlimit(0, NT - 1, key.getTrailingIntValue() - 1)] = val.getIntValue();
        else setParam(key, val.getFloatValue());
    }
    if (pat) for (int t = 0; t < NT; ++t) putPattern(kit, t, pr.pat[t]);
    ++version;
}

// generador de patrones por pista: 0 techno, 1 dub techno, 2 roto / IDM, 3 euclídeo, 4 ambiente, 5 troceado (canal 5)
void TruenoProcessor::genTrack(int t, int style) {
    auto& r = rnd;
    auto clr = [&](int L) { kit.len[t] = L; for (int s = 0; s < MAXLEN; ++s) kit.clearStep(t, s); kit.eucOn[t] = false; kit.speed[t] = 4; kit.dir[t] = 0; };
    auto on = [&](int s, int v = 1) { kit.st[t][s] = (uint8_t) v; };
    auto ch = [&](float p) { return r.nextFloat() < p; };
    if (style == 0) { // techno
        clr(16);
        if (t == 0) { for (int s = 0; s < 16; s += 4) on(s, s == 0 ? 2 : 1); if (ch(.35f)) on(14); if (ch(.2f)) { on(11); kit.cond[t][11] = 2; } }
        else if (t == 1) { for (int s = 0; s < 16; ++s) if (s % 4 && ch(.18f)) { on(s); if (ch(.25f)) kit.lk[t][s][TUNE] = .3f + r.nextFloat() * .4f; } }
        else if (t == 2) { on(4, 2); on(12, 2); if (ch(.4f)) on(15); if (ch(.25f)) { on(7); kit.cond[t][7] = 3; } }
        else if (t == 3) { for (int s = 0; s < 16; ++s) { if (s % 4 == 2) on(s, 2); else if (s % 2 == 0 && ch(.5f)) on(s); else if (ch(.25f)) { on(s); if (ch(.3f)) kit.rat[t][s] = 2; } } }
        else { for (int s = 0; s < 16; ++s) if (ch(.2f)) { on(s); kit.lk[t][s][P2] = r.nextFloat(); } }
    } else if (style == 1) { // dub techno: bombo recto y suave, stabs a contratiempo, aros y charles con swing
        clr(16);
        if (t == 0) { for (int s = 0; s < 16; s += 4) on(s); if (ch(.25f)) { on(15); kit.cond[t][15] = 2; } }
        else if (t == 1) { const int cand[] = { 2, 3, 6, 10, 11, 14 }; on(cand[r.nextInt(3)], 2); if (ch(.7f)) on(cand[3 + r.nextInt(3)]);
                           for (int s = 0; s < 16; ++s) if (kit.st[t][s] && ch(.3f)) kit.cond[t][s] = (uint8_t) (ch(.5f) ? 2 : 9 + r.nextInt(4)); }
        else if (t == 2) { on(4); on(12); for (int s : { 7, 10, 15 }) if (ch(.3f)) { on(s); kit.cond[t][s] = 3; } }
        else if (t == 3) { for (int s = 2; s < 16; s += 4) on(s, 2); for (int s = 0; s < 16; ++s) if (s % 2 == 1 && ch(.3f)) { on(s); kit.cond[t][s] = 2; } kit.shuf[t] = 5 + r.nextInt(4); }
        else { for (int s = 0; s < 16; ++s) if (ch(.1f)) { on(s); kit.cond[t][s] = 2; kit.lk[t][s][P2] = r.nextFloat(); } }
    } else if (style == 2) { // roto / IDM
        static const int LS[] = { 16, 15, 14, 13, 12, 11, 9, 7, 10 };
        clr(LS[r.nextInt(9)]); const float dens = t == 3 ? .55f : (t == 0 ? .3f : .22f);
        for (int s = 0; s < kit.len[t]; ++s) if (ch(dens)) { on(s, ch(.25f) ? 2 : 1);
            const float x = r.nextFloat(); if (x < .15f) kit.rat[t][s] = (uint8_t) (2 + r.nextInt(4)); else if (x < .3f) kit.cond[t][s] = (uint8_t) (1 + r.nextInt(12));
            if (ch(.2f)) kit.lk[t][s][r.nextBool() ? TUNE : CUT] = r.nextFloat(); if (t == 4) kit.lk[t][s][P2] = r.nextFloat(); }
        if (ch(.2f)) kit.speed[t] = r.nextBool() ? 6 : 3;
        if (t == 0) on(0, 2);
    } else if (style == 3) { // euclídeo
        const int n = 5 + r.nextInt(12); clr(n); kit.eucK[t] = 1 + r.nextInt(juce::jmax(1, n * 2 / 3)); kit.eucRot[t] = r.nextInt(n); kit.eucOn[t] = true; kit.applyEuclid(t);
    } else if (style == 4) { // ambiente
        clr(16 + 16 * r.nextInt(3)); for (int s = 0; s < kit.len[t]; ++s) if (ch(.07f)) { on(s); kit.cond[t][s] = (uint8_t) (r.nextBool() ? 2 : 5 + r.nextInt(4)); }
    } else { // troceado: cada paso, un trozo distinto
        clr(16); for (int s = 0; s < 16; ++s) { if (ch(.85f)) on(s); kit.lk[t][s][P2] = (float) r.nextInt(16) / 16.f + .01f; if (ch(.12f)) kit.rat[t][s] = 2; }
        on(0, 2); kit.lk[t][0][P2] = .01f;
    }
}

void TruenoProcessor::generate(int style) {
    snapshot();
    if (style == 5) { genTrack(4, 5); setParam(sid(4, "algo"), 0); }
    else for (int t = 0; t < NT; ++t) genTrack(t, style);
    ++version;
}
void TruenoProcessor::generateTrack(int t, int style) {
    snapshot(); genTrack(t, style); if (style == 5 && t == 4) setParam(sid(4, "algo"), 0); ++version;
}

void TruenoProcessor::mutate() {
    snapshot();
    for (int t = 0; t < NT; ++t) { const int L = kit.len[t];
        for (int i = 0; i < L; ++i) { const float x = rnd.nextFloat();
            if (kit.st[t][i]) { if (x < .08f) { const int j = (i + (rnd.nextBool() ? 1 : L - 1)) % L; if (!kit.st[t][j]) { kit.st[t][j] = kit.st[t][i].load(); kit.st[t][i] = 0; } }
                else if (x < .12f) kit.st[t][i] = kit.st[t][i] == 2 ? 1 : 2; else if (x < .15f) kit.rat[t][i] = (uint8_t) (kit.rat[t][i] == 1 ? 2 + rnd.nextInt(3) : 1); else if (x < .17f) kit.st[t][i] = 0; }
            else if (x < .03f) kit.st[t][i] = 1; } }
    ++version;
}

void TruenoProcessor::randomVoice(int t) {
    auto& r = rnd;
    if (t == 4) { // canal de muestras
        setParam(vid(t, TUNE), .5f + (r.nextBool() ? 0.f : (r.nextFloat() - .5f) * .5f)); setParam(vid(t, DECAY), .3f + r.nextFloat() * .7f);
        setParam(vid(t, P1), r.nextFloat() < .7f ? 0.f : r.nextFloat() * .5f); setParam(sid(t, "mode"), (float) (r.nextFloat() < .6f ? 0 : 1 + r.nextInt(2)));
        setParam(vid(t, CUT), .5f + r.nextFloat() * .5f); setParam(vid(t, DRV), r.nextFloat() < .5f ? r.nextFloat() * .4f : 0.f); return;
    }
    setParam(sid(t, "algo"), (float) r.nextInt(3)); setParam(sid(t, "mode"), (float) r.nextInt(3)); setParam(sid(t, "vcf"), r.nextFloat() < .65f ? 0.f : (float) (1 + r.nextInt(2)));
    const float base[4] = { .3f, .45f, .45f, .5f };
    setParam(vid(t, TUNE), juce::jlimit(0.f, 1.f, base[t] + (r.nextFloat() - .5f) * .4f)); setParam(vid(t, DECAY), .2f + r.nextFloat() * .45f);
    setParam(vid(t, P1), r.nextFloat()); setParam(vid(t, P2), r.nextFloat() * .8f);
    const int vcf = (int) param(sid(t, "vcf")); setParam(vid(t, CUT), vcf == 0 ? .55f + r.nextFloat() * .45f : (vcf == 2 ? r.nextFloat() * .5f : .3f + r.nextFloat() * .5f));
    setParam(vid(t, DRV), r.nextFloat() < .5f ? r.nextFloat() * .5f : 0.f); setParam(vid(t, SEND), r.nextFloat() < .4f ? r.nextFloat() * .5f : 0.f);
}
// locks al azar en una pista: elige 1-3 mandos y les da valores cerca del actual en parte de los pasos que suenan
void TruenoProcessor::randomLocks(int t) {
    snapshot(); auto& r = rnd;
    const int L = kit.len[t];
    std::vector<int> act; for (int s = 0; s < L; ++s) if (kit.st[t][s]) act.push_back(s);
    if (act.empty()) { say(U("Esta pista no tiene pasos: crea un patrón primero")); return; }
    std::vector<int> ks;
    if (t == 4) { ks.push_back(P2); if (r.nextBool()) ks.push_back(TUNE); if (r.nextFloat() < .4f) ks.push_back(DECAY); }   // muestras: sobre todo el trozo
    else { int pool[] = { TUNE, DECAY, P1, P2, CUT, DRV, SEND }; const int n = 1 + r.nextInt(3);
        for (int i = 0; i < 7; ++i) std::swap(pool[i], pool[r.nextInt(7)]); for (int i = 0; i < n; ++i) ks.push_back(pool[i]); }
    const float range[NK] = { .18f, .3f, .5f, .5f, .35f, .45f, .6f, .2f };
    int made = 0;
    for (int s : act) { if (r.nextFloat() > .45f) continue;
        for (int k : ks) { const float base = param(vid(t, k));
            const float v = k == P2 && t == 4 ? r.nextFloat() : cl01(base + (r.nextFloat() * 2.f - 1.f) * range[k]);
            kit.lk[t][s][k] = v; } ++made; }
    if (made == 0) { const int s = act[(size_t) r.nextInt((int) act.size())]; for (int k : ks) kit.lk[t][s][k] = cl01(param(vid(t, k)) + (r.nextFloat() * 2.f - 1.f) * range[k]); made = 1; }
    static const char* NAME[NK] = { "tune", "decay", "param 1", "param 2", "cutoff", "drive", "fx send", "level" };
    juce::String w; for (size_t i = 0; i < ks.size(); ++i) w << (i ? ", " : "") << NAME[ks[i]];
    say(U("Locks en ") + juce::String(made) + U(" pasos: ") + w); ++version;
}

void TruenoProcessor::randomKit() { for (int t = 0; t < NV; ++t) randomVoice(t); }

// ---------------- estado
juce::ValueTree TruenoProcessor::makeState() {
    auto st = apvts.copyState(); st.setProperty("preset", currentPreset, nullptr); st.setProperty("userKit", userKitName, nullptr); st.setProperty("keepPat", keepPattern, nullptr);
    juce::ValueTree k("KIT");
    for (int t = 0; t < NT; ++t) { juce::ValueTree tr("T"); tr.setProperty("len", kit.len[t].load(), nullptr); tr.setProperty("speed", kit.speed[t].load(), nullptr); tr.setProperty("dir", kit.dir[t].load(), nullptr);
        tr.setProperty("shuf", kit.shuf[t].load(), nullptr); tr.setProperty("mute", kit.mute[t].load(), nullptr); tr.setProperty("eK", kit.eucK[t].load(), nullptr); tr.setProperty("eR", kit.eucRot[t].load(), nullptr); tr.setProperty("eOn", kit.eucOn[t].load(), nullptr);
        juce::String s, ra, co, lk;
        for (int i = 0; i < MAXLEN; ++i) { s << (char) ('0' + kit.st[t][i]); ra << (char) ('0' + kit.rat[t][i]); co << (char) ('a' + kit.cond[t][i]);
            for (int p = 0; p < NK; ++p) { const float v = kit.lk[t][i][p]; if (!isNone(v)) lk << i << ":" << p << ":" << juce::String(v, 4) << " "; } }
        tr.setProperty("st", s, nullptr); tr.setProperty("rat", ra, nullptr); tr.setProperty("cond", co, nullptr); tr.setProperty("lk", lk, nullptr); k.appendChild(tr, nullptr); }
    juce::String sl; for (int i = 0; i < kit.nsl; ++i) sl << kit.sl[i].load() << " ";
    k.setProperty("slices", sl, nullptr); k.setProperty("sample", cur ? cur->path : juce::String(), nullptr);
    st.appendChild(k, nullptr);
    return st;
}

void TruenoProcessor::getStateInformation(juce::MemoryBlock& data) { if (auto x = makeState().createXml()) copyXmlToBinary(*x, data); }

// pattern: pasos y ajustes de pista · sound: sonidos de las voces y la muestra
static void readPattern(Kit& kit, const juce::ValueTree& k) {
    for (int t = 0; t < NT && t < k.getNumChildren(); ++t) { auto tr = k.getChild(t);
        kit.len[t] = juce::jlimit(1, MAXLEN, (int) tr.getProperty("len", 16)); kit.speed[t] = juce::jlimit(0, 8, (int) tr.getProperty("speed", 4)); kit.dir[t] = juce::jlimit(0, 3, (int) tr.getProperty("dir", 0));
        kit.shuf[t] = juce::jlimit(0, 15, (int) tr.getProperty("shuf", 0)); kit.mute[t] = (bool) tr.getProperty("mute", false); kit.eucK[t] = (int) tr.getProperty("eK", 4); kit.eucRot[t] = (int) tr.getProperty("eR", 0); kit.eucOn[t] = (bool) tr.getProperty("eOn", false);
        const auto s = tr.getProperty("st").toString(), ra = tr.getProperty("rat").toString(), co = tr.getProperty("cond").toString();
        for (int i = 0; i < MAXLEN; ++i) { kit.clearStep(t, i); if (i < s.length()) kit.st[t][i] = (uint8_t) juce::jlimit(0, 2, (int) (s[i] - '0'));
            if (i < ra.length()) kit.rat[t][i] = (uint8_t) juce::jlimit(1, 5, (int) (ra[i] - '0')); if (i < co.length()) kit.cond[t][i] = (uint8_t) juce::jlimit(0, 12, (int) (co[i] - 'a')); }
        auto lt = juce::StringArray::fromTokens(tr.getProperty("lk").toString(), " ", ""); lt.removeEmptyStrings();
        for (auto& e : lt) { auto p = juce::StringArray::fromTokens(e, ":", ""); if (p.size() == 3) { const int i = p[0].getIntValue(), q = p[1].getIntValue(); if (i >= 0 && i < MAXLEN && q >= 0 && q < NK) kit.lk[t][i][q] = p[2].getFloatValue(); } } }
}

void TruenoProcessor::applyKit(const juce::ValueTree& k, bool pattern, bool sound, const juce::File& base) {
    if (!k.isValid()) return;
    if (pattern) readPattern(kit, k);
    if (sound) {
        const auto path = k.getProperty("sample").toString();
        juce::File f; if (path.isNotEmpty()) f = juce::File::isAbsolutePath(path) ? juce::File(path) : base.getChildFile(path);
        if (f.existsAsFile() && loadFile(f, 0)) {
            auto sv = juce::StringArray::fromTokens(k.getProperty("slices").toString(), " ", ""); sv.removeEmptyStrings();
            std::vector<int> v; for (auto& q : sv) v.push_back(juce::jlimit(0, juce::jmax(0, cur->len() - 1), q.getIntValue())); if (v.empty()) v.push_back(0); setSlices(v);
        } else { if (path.isNotEmpty()) say(U("No encuentro la muestra: ") + path); clearSample(); }
    }
}

void TruenoProcessor::setStateInformation(const void* data, int size) {
    auto x = getXmlFromBinary(data, size); if (!x) return;
    auto st = juce::ValueTree::fromXml(*x); if (!st.isValid()) return;
    auto k = st.getChildWithName("KIT"); st.removeChild(k, nullptr);
    currentPreset = st.getProperty("preset", 0); userKitName = st.getProperty("userKit").toString(); keepPattern = (bool) st.getProperty("keepPat", false);
    apvts.replaceState(st);
    applyKit(k, true, true, {});
    ++version;
}

// ---------------- kits del usuario
juce::File TruenoProcessor::kitsDir() const {
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Emuladores").getChildFile("Trueno").getChildFile("Kits");
}
juce::Array<juce::File> TruenoProcessor::userKits() const {
    auto a = kitsDir().findChildFiles(juce::File::findFiles, false, "*.trueno");
    struct Cmp { int compareElements(const juce::File& x, const juce::File& y) const { return x.getFileNameWithoutExtension().compareNatural(y.getFileNameWithoutExtension()); } } cmp;
    a.sort(cmp); return a;
}

bool TruenoProcessor::saveUserKit(const juce::String& rawName) {
    const auto name = juce::File::createLegalFileName(rawName.trim()); if (name.isEmpty()) return false;
    auto dir = kitsDir(); if (!dir.createDirectory()) { say(U("No puedo crear la carpeta de kits")); return false; }
    auto st = makeState(); auto k = st.getChildWithName("KIT");
    // la muestra viaja con el kit: se copia a Kits\Muestras y se guarda con ruta relativa
    if (cur) {
        auto md = dir.getChildFile("Muestras"); md.createDirectory();
        juce::File src(cur->path); juce::File dst;
        if (src.existsAsFile() && src.isAChildOf(md)) dst = src;
        else {
            const auto base = juce::File::createLegalFileName(src.existsAsFile() ? src.getFileNameWithoutExtension() : name + " muestra");
            const auto ext = src.existsAsFile() ? src.getFileExtension() : juce::String(".wav");
            dst = md.getChildFile(base + ext);
            for (int n = 2; dst.existsAsFile() && !(src.existsAsFile() && dst.getSize() == src.getSize()); ++n) dst = md.getChildFile(base + " " + juce::String(n) + ext);
            if (!dst.existsAsFile()) {
                bool ok = false;
                if (src.existsAsFile()) ok = src.copyFileTo(dst);
                else { juce::WavAudioFormat wav;
                    if (auto os = std::unique_ptr<juce::FileOutputStream>(dst.createOutputStream()))
                        if (auto w = std::unique_ptr<juce::AudioFormatWriter>(wav.createWriterFor(os.get(), cur->rate, (unsigned) cur->buf.getNumChannels(), 24, {}, 0))) { os.release(); ok = w->writeFromAudioSampleBuffer(cur->buf, 0, cur->len()); } }
                if (!ok) dst = juce::File();
            }
        }
        if (dst.existsAsFile()) k.setProperty("sample", "Muestras/" + dst.getFileName(), nullptr);
    }
    st.setProperty("userKit", name, nullptr); st.setProperty("trueno", 1, nullptr);
    auto xml = st.createXml(); if (!xml) return false;
    if (!xml->writeTo(dir.getChildFile(name + ".trueno"))) { say(U("No he podido guardar el kit")); return false; }
    userKitName = name; say(U("Kit guardado: ") + name); ++version;
    return true;
}

bool TruenoProcessor::renameUserKit(const juce::String& rawName) {
    if (userKitName.isEmpty()) return false;
    const auto name = juce::File::createLegalFileName(rawName.trim()); if (name.isEmpty() || name == userKitName) return false;
    auto from = kitsDir().getChildFile(userKitName + ".trueno"), to = kitsDir().getChildFile(name + ".trueno");
    if (!from.existsAsFile() || to.existsAsFile()) return false;
    if (!from.moveFileTo(to)) { say(U("No he podido renombrar el kit")); return false; }
    // el nombre también va dentro del archivo
    if (auto xml = juce::XmlDocument::parse(to)) { xml->setAttribute("userKit", name); xml->writeTo(to); }
    say(U("Kit renombrado: ") + userKitName + U(" → ") + name); userKitName = name; ++version;
    return true;
}

bool TruenoProcessor::loadUserKit(const juce::File& f) {
    auto xml = juce::XmlDocument::parse(f); if (!xml) return false;
    auto st = juce::ValueTree::fromXml(*xml); if (!st.isValid()) return false;
    snapshot();
    const bool pat = !keepPattern;
    auto k = st.getChildWithName("KIT");
    for (int i = 0; i < st.getNumChildren(); ++i) { auto c = st.getChild(i); if (!c.hasProperty("id")) continue;
        const auto id = c.getProperty("id").toString();
        if (id == "run" || id == "sync" || id == "clockOut" || id == "recSrc" || id == "recBars") continue;
        if (!pat && (id == "bpm" || id == "groove" || id.startsWith("mute"))) continue;
        if (id == "pcMode") continue;
        if (auto* p = apvts.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float) c.getProperty("value"))); p->endChangeGesture(); } }
    applyKit(k, pat, true, f.getParentDirectory());
    userKitName = f.getFileNameWithoutExtension(); say(U("Kit: ") + userKitName + (pat ? juce::String() : U(" (patrón mantenido)"))); ++version;
    return true;
}

// Program Change n → patrón del kit n de MIS KITS (por orden de la lista, el primero es 0).
// Cambia pasos, locks y ajustes de pista; el sonido, el tempo y los mutes siguen como están. Entra al empezar el compás.
bool TruenoProcessor::queueUserPattern(int n) {
    const auto kits = userKits();
    if (n < 0 || n >= kits.size()) { say(U("Program Change ") + juce::String(n) + U(": no hay kit ") + juce::String(n + 1) + U(" en MIS KITS")); return false; }
    auto xml = juce::XmlDocument::parse(kits[n]); if (!xml) return false;
    auto st = juce::ValueTree::fromXml(*xml); auto k = st.getChildWithName("KIT"); if (!k.isValid()) return false;
    auto tmp = std::make_unique<Kit>(); readPattern(*tmp, k);
    auto d = std::make_unique<KitData>(); d->from(*tmp);
    snapshot(); queuedName = kits[n].getFileNameWithoutExtension();
    engine.nextPat.push(*d);
    say(U("Siguiente patrón: ") + queuedName + (engine.playingNow.load() ? U(" (entra al empezar el compás)") : juce::String()));
    return true;
}

juce::AudioProcessorEditor* TruenoProcessor::createEditor() { return new TruenoEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TruenoProcessor(); }
