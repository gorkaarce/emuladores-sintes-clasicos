#pragma once
#include <JuceHeader.h>
#include "Engine.h"

class CintaProcessor : public juce::AudioProcessor {
public:
    CintaProcessor();
    void prepareToPlay(double sr, int bs) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Cinta TL-4"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram(int i) override { loadPreset(i); }
    const juce::String getProgramName(int i) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // cintas (llamar desde el hilo de la interfaz)
    bool loadFile(int d, const juce::File& f);
    bool loadRandom(int d, int kind); // 0 cualquiera, 1 drones, 2 texturas
    void fillRandom();
    void clearDeck(int d);
    std::shared_ptr<cinta::SampleData> getSample(int d) const { return cur[(size_t) d]; }
    juce::File libraryDir() const;
    void loadPreset(int i);
    void setParam(const juce::String& id, float realValue);

    juce::AudioProcessorValueTreeState apvts;
    cinta::Engine engine;
    int currentPreset = 0;
    std::atomic<int> version { 0 }; // sube cuando cambia algo que la interfaz debe redibujar
    juce::File lastDir;
    juce::AudioFormatManager formats;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    cinta::Params snapshot() const;
    std::array<std::shared_ptr<cinta::SampleData>, 4> cur, prev;
    juce::AudioBuffer<float> inCopy;
    juce::Random rnd;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CintaProcessor)
};
