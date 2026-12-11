#pragma once
#include <JuceHeader.h>
#include "Engine.h"

class LiraProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    LiraProcessor();
    ~LiraProcessor() override { stopTimer(); }
    void prepareToPlay(double sr, int bs) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Lirio-8"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return presetNames.size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram(int i) override { loadPreset(i); }
    const juce::String getProgramName(int i) override { return presetNames[i]; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void loadPreset(int i);
    void randomGrid();
    void clearGrid();
    void fitDrones();
    juce::AudioProcessorValueTreeState apvts;
    lira::Engine engine;
    juce::StringArray presetNames;
    int currentPreset = 0;
    std::atomic<bool> presetChanged { false }, sendTune { false };
    static const char* const TOG_ID[6];

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    std::atomic<float>* fp[lira::NUM_F] {};
    std::atomic<float>* sp[lira::NUM_S] {};
    std::atomic<float>* tp[6] {};
    juce::var presets;
    float lastIr = -1; double sr = 48000; juce::AudioBuffer<float> inCopy; emu::ClockOut clockOut; std::atomic<float>* clkOutP = nullptr;
    juce::String gridToString() const;
    void gridFromString(const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LiraProcessor)
};
