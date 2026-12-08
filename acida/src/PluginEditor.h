#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace acui {

struct Look : juce::LookAndFeel_V4 {
    Look();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::FontOptions(13.f); }
    juce::Font getPopupMenuFont() override { return juce::FontOptions(14.f); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return juce::FontOptions(13.f, juce::Font::bold); }
};

struct Knob : juce::Component {
    Knob(juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label, juce::Colour text);
    void resized() override; void paint(juce::Graphics&) override;
    juce::Slider slider; juce::String label; juce::Colour textC;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};
struct Switch : juce::Component {
    Switch(juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label);
    void resized() override; void paint(juce::Graphics&) override;
    juce::ComboBox box; juce::String label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};
struct Stomp : juce::ToggleButton {
    Stomp(juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label);
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};
struct Panel : juce::Component {
    Panel(juce::String t, int style) : title(std::move(t)), kind(style) {}
    void paint(juce::Graphics&) override; juce::String title; int kind;
};
struct Vfd : juce::Component {
    explicit Vfd(AcidaProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override; AcidaProcessor& proc;
};
struct Scope : juce::Component {
    explicit Scope(AcidaProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override; void pull();
    AcidaProcessor& proc; std::array<float, 400> buf {}; int w = 0;
};
struct Roll : juce::Component {
    explicit Roll(AcidaProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override;
    AcidaProcessor& proc; int sel = 0; std::function<void()> onEdit;
    static constexpr int ROWS = 19, LABEL_W = 70;
};

} // namespace acui

class AcidaEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit AcidaEditor(AcidaProcessor&);
    ~AcidaEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
private:
    void timerCallback() override;
    void writeNote(int n);
    void refreshLen();
    AcidaProcessor& proc;
    acui::Look look;
    juce::Component content;
    juce::OwnedArray<acui::Panel> panels; juce::OwnedArray<acui::Knob> knobs; juce::OwnedArray<acui::Switch> switches; juce::OwnedArray<acui::Stomp> stomps;
    std::map<juce::String, juce::Component*> C;
    acui::Vfd vfd { proc }; acui::Scope scope { proc }; acui::Roll roll { proc };
    juce::ComboBox presetBox, lenBox; juce::Label lenLbl;
    juce::TextButton prevB { "<" }, nextB { ">" }, randB { "Aleatorio" }, mutB { "Mutar" }, clrB { "Borrar" }, undoB { "Deshacer" }, clkB { "CLK OUT" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clkAtt;
    juce::OwnedArray<juce::TextButton> slotB;
    static constexpr int W = 1200, H = 800;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AcidaEditor)
};
