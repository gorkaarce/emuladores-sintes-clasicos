#pragma once
#include <JuceHeader.h>
#include "Engine.h"

class CristalProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    CristalProcessor();
    ~CristalProcessor() override { stopTimer(); }
    void prepareToPlay(double sr, int bs) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Cristal FM-6"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentVoice; }
    void setCurrentProgram(int i) override { loadVoice(i); }
    const juce::String getProgramName(int i) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // interfaz (hilo de mensajes)
    void loadVoice(int i);
    void patchChanged() { engine.setPatch(patch); }
    void loadPattern(int i);
    void generate(int style);
    void mutate() { snapshot(); engine.evolve(params(), rnd); engine.evolve(params(), rnd); }
    void clearSeq() { snapshot(); for (int i = 0; i < cristal::MAXSTEPS; ++i) engine.seq.d[i] = -1; }
    void snapshot();
    void undo();
    void setFine(int cents) { setParam("fine", (float) juce::jlimit(-50, 50, cents)); }
    void tuneToHz(double hz);
    cristal::Params params() const;
    float param(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
    void setParam(const char* id, float v) { if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); }

    juce::AudioProcessorValueTreeState apvts;
    cristal::Engine engine;
    cristal::Patch patch;
    int currentVoice = 0, kOct = 4;
    std::atomic<bool> uiRefresh { false };
    juce::String status;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    struct SeqSnap { int d[cristal::MAXSTEPS]; float v[cristal::MAXSTEPS], g[cristal::MAXSTEPS]; int len; };
    std::vector<SeqSnap> undoStack; juce::Random rnd; double sr = 48000; emu::ClockOut clockOut;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CristalProcessor)
};
