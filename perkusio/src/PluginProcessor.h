#pragma once
#include <JuceHeader.h>
#include "Engine.h"

class PerkProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    PerkProcessor();
    ~PerkProcessor() override { stopTimer(); }
    void prepareToPlay(double sr, int bs) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Perkusio-16"; }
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

    // acciones de la interfaz (hilo de mensajes)
    void loadPreset(int i);
    void queuePresetPattern(int i);
    // MIS KITS (Documentos\Emuladores\Perkusio\Kits\*.perkusio): sonido + patrón + locks + ajustes
    juce::String userKitName;
    juce::File kitsDir() const;
    juce::Array<juce::File> userKits() const;
    bool saveUserKit(const juce::String& name);
    bool renameUserKit(const juce::String& name);
    bool loadUserKit(const juce::File& f);
    bool queueUserPattern(int n);
    juce::ValueTree makeState();
    static juce::StringArray kitNames();
    void loadKit(int i);
    void snapshot();
    void undo();
    void generate(int style);
    void mutate() { snapshot(); engine.mutate(1.f, rnd); }
    void randLocks(int t);
    void randSound(int t, float str);
    void randKit() { snapshot(); for (int t = 0; t < perk::NT; ++t) randSound(t, .45f); }
    void clearTrack(int t) { snapshot(); for (int s = 0; s < perk::MAXLEN; ++s) { kit.st[t][s] = 0; kit.clearLocks(t, s); } }
    void clearAll() { snapshot(); for (int t = 0; t < perk::NT; ++t) for (int s = 0; s < perk::MAXLEN; ++s) { kit.st[t][s] = 0; kit.clearLocks(t, s); } }
    void setMachine(int t, int m);
    float param(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
    void setParam(const char* id, float v) { if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); }

    juce::AudioProcessorValueTreeState apvts;
    perk::Kit kit;
    perk::Engine engine { kit };
    juce::String names[perk::NT];
    int currentPreset = 0, currentKit = -1;
    std::atomic<bool> presetChanged { false };
    bool rec = false;
    juce::String status;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    std::atomic<float>* pMute[perk::NT] {}; std::atomic<bool> lastMute[perk::NT] {}; int patSeen = 0; juce::String queuedName;
    std::vector<std::unique_ptr<perk::KitData>> undoStack;
    juce::Random rnd; double sr = 48000; int irKey = -1;
    emu::ClockOut clockOut;
    void putPattern(int t, const juce::String& s);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PerkProcessor)
};
