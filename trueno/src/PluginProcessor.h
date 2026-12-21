#pragma once
#include <JuceHeader.h>
#include "Engine.h"

class TruenoProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    TruenoProcessor();
    ~TruenoProcessor() override { stopTimer(); }
    void prepareToPlay(double sr, int bs) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Trueno TD-4"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram(int i) override { loadPreset(i); }
    const juce::String getProgramName(int i) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // ---- acciones de la interfaz (hilo de mensajes)
    void loadPreset(int i);
    void snapshot();
    void undo();
    void generate(int style);
    void generateTrack(int t, int style);
    void randomVoice(int t);
    void randomLocks(int t);
    void mutate();
    void randomKit();
    void clearTrack(int t) { snapshot(); for (int s = 0; s < trn::MAXLEN; ++s) kit.clearStep(t, s); kit.eucOn[t] = false; }
    void clearAll() { snapshot(); for (int t = 0; t < trn::NT; ++t) { for (int s = 0; s < trn::MAXLEN; ++s) kit.clearStep(t, s); kit.eucOn[t] = false; } }
    float param(const juce::String& id) const { if (auto* p = apvts.getRawParameterValue(id)) return p->load(); return 0.f; }
    void setParam(const juce::String& id, float v);
    static juce::String vid(int t, int k) { return "v" + juce::String(t + 1) + "_" + trn::KID[k]; }
    static juce::String sid(int t, const char* s) { return "v" + juce::String(t + 1) + "_" + s; }

    // ---- muestras del canal 5
    bool loadFile(const juce::File& f, int slices = 8);
    bool loadRandom();
    void clearSample();
    void sliceEqual(int n);
    void sliceAuto();
    int addSlice(int pos);
    void removeSlice(int i);
    void moveSlice(int i, int pos);
    void startRecording() { engine.recRequest = true; }
    void cancelRecording() { engine.recCancel = true; engine.recRequest = false; }
    juce::File libraryDir() const;
    juce::File recordDir() const;
    // kits propios: sonidos + patrón + muestra con sus cortes, en Documentos\Emuladores\Trueno\Kits
    juce::File kitsDir() const;
    juce::Array<juce::File> userKits() const;
    bool saveUserKit(const juce::String& name);
    bool loadUserKit(const juce::File& f);
    bool queueUserPattern(int n);
    bool renameUserKit(const juce::String& name);
    juce::String userKitName; bool keepPattern = false;
    std::shared_ptr<trn::SampleData> sample() const { return cur; }

    juce::AudioProcessorValueTreeState apvts;
    trn::Kit kit;
    trn::Engine engine { kit };
    int currentPreset = 0;
    std::atomic<int> version { 0 };
    bool rec = false;
    juce::String status; double statusUntil = 0;
    juce::File lastDir;
    void say(const juce::String& s) { status = s; statusUntil = juce::Time::getMillisecondCounterHiRes() + 4000; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    std::atomic<float>* pMute[trn::NT] {}; std::atomic<bool> lastMute[trn::NT] {}; int patSeen = 0; juce::String queuedName;
    void sortSlices(std::vector<int>& v);
    void genTrack(int t, int style);
    juce::ValueTree makeState();
    void applyKit(const juce::ValueTree& k, bool pattern, bool sound, const juce::File& base);
    void setSlices(std::vector<int> v);
    std::vector<std::unique_ptr<trn::KitData>> undoStack;
    std::shared_ptr<trn::SampleData> cur, prev, prev2;
    juce::AudioFormatManager formats;
    juce::Random rnd; double sr = 48000;
    emu::ClockOut clockOut;
    std::atomic<float>* pv[trn::NT][trn::NK] {}; std::atomic<float>* pa[trn::NT] {}; std::atomic<float>* pm[trn::NT] {}; std::atomic<float>* pf[trn::NT] {};
    juce::AudioBuffer<float> inCopy;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TruenoProcessor)
};
