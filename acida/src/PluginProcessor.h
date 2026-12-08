#pragma once
#include <JuceHeader.h>
#include "Engine.h"

class AcidaProcessor : public juce::AudioProcessor {
public:
    AcidaProcessor();
    void prepareToPlay(double sr, int bs) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Acida BL-1"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram(int i) override { loadPreset(i); }
    const juce::String getProgramName(int i) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void loadPreset(int i);
    // edición de patrones (hilo de la interfaz)
    void snapshot();
    void undo();
    void randomPattern();
    void mutatePattern();
    void clearPattern();
    void setStep(int i, const acida::Step& s) { auto& p = engine.pats[engine.slot.load()]; p.st[i] = s.pack(); }
    acida::Step getStep(int i) const { return acida::Step::unpack(engine.pats[engine.slot.load()].st[i]); }
    void selectSlot(int s);
    void preview(int noteIdx, bool up, bool down);
    bool isRunning() const;

    juce::AudioProcessorValueTreeState apvts;
    acida::Engine engine;
    int currentPreset = 0;
    std::atomic<bool> presetChanged { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    acida::Params snapshotParams() const;
    juce::String patternsToString() const;
    void patternsFromString(const juce::String&);
    void parseInto(acida::Pattern& p, const char* str);
    std::vector<std::array<uint16_t, 17>> undoStack;
    juce::Random rnd;
    juce::AudioBuffer<float> inCopy; emu::ClockOut clockOut; double sr = 48000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AcidaProcessor)
};
