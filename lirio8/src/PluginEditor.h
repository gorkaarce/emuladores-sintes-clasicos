#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class LiraLook : public juce::LookAndFeel_V4 {
public:
    LiraLook();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::FontOptions(12.f); }
    juce::Font getPopupMenuFont() override { return juce::FontOptions(13.f); }
};

class Knob : public juce::Component {
public:
    Knob(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& label, bool big = false);
    void resized() override;
    void paint(juce::Graphics&) override;
    juce::Slider slider; juce::String label;
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class Switch : public juce::Component {
public:
    Switch(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& label);
    void resized() override;
    void paint(juce::Graphics&) override;
    juce::ComboBox box; juce::String label;
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

class Pedal : public juce::ToggleButton {
public:
    Pedal(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& label);
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

class Panel : public juce::Component {
public:
    explicit Panel(juce::String t) : title(std::move(t)) {}
    void paint(juce::Graphics&) override;
    juce::String title;
};

class Pad : public juce::Component {
public:
    Pad(LiraProcessor& p, int v) : proc(p), voice(v) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override { proc.engine.pads[voice] |= 1; repaint(); }
    void mouseUp(const juce::MouseEvent&) override { proc.engine.pads[voice] &= ~1; repaint(); }
    LiraProcessor& proc; int voice;
};

class SeqGrid : public juce::Component {
public:
    explicit SeqGrid(LiraProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    LiraProcessor& proc; int paintVal = 1, lastCell = -1;
private:
    int cellAt(juce::Point<int>) const;
};

class Scope : public juce::Component {
public:
    explicit Scope(LiraProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void pull();
    LiraProcessor& proc; std::array<float, 512> buf {}; int w = 0;
};

class Lcd : public juce::Component {
public:
    explicit Lcd(LiraProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    LiraProcessor& proc;
};

class LiraEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit LiraEditor(LiraProcessor&);
    ~LiraEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    bool keyStateChanged(bool) override;
private:
    void timerCallback() override;
    bool keyDown[8] {};
    LiraProcessor& proc;
    LiraLook look;
    juce::Component content;
    juce::OwnedArray<Panel> panels;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<Switch> switches;
    juce::OwnedArray<Pedal> pedals;
    juce::OwnedArray<Pad> pads;
    SeqGrid grid { proc };
    Scope scope { proc };
    juce::ComboBox presetBox;
    juce::TextButton prevB { "<" }, nextB { ">" }, randB { "Aleatorio" }, clearB { "Borrar" }, mutB { "Mutar" }, fitB { "Afinar drones" }, clkB { "CLK OUT" }, tuneB { "AFINAR CRISTAL" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clkAtt;
    Lcd lcd { proc };
    Pedal* runB = nullptr;
    std::map<juce::String, Knob*> K; std::map<juce::String, Switch*> S; std::map<juce::String, Panel*> PN;
    Knob* addK(const juce::String& id, bool big = false);
    Switch* addS(const juce::String& id, const char* label);
    Panel* addP(const juce::String& key, const juce::String& title);
    static constexpr int W = 1320, H = 820;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LiraEditor)
};
