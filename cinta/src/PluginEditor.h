#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace ctui {

struct Look : juce::LookAndFeel_V4 {
    Look();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::FontOptions(12.5f); }
    juce::Font getPopupMenuFont() override { return juce::FontOptions(14.f); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return juce::FontOptions(12.f, juce::Font::bold); }
};

using APVTS = juce::AudioProcessorValueTreeState;

struct Knob : juce::Component {
    Knob(APVTS&, const juce::String& id, const juce::String& label, juce::Colour text);
    void resized() override; void paint(juce::Graphics&) override;
    juce::Slider slider; juce::String label; juce::Colour textC;
    std::unique_ptr<APVTS::SliderAttachment> att;
};
struct Foot : juce::ToggleButton { // interruptor de pie con LED
    Foot(APVTS&, const juce::String& id, const juce::String& label);
    std::unique_ptr<APVTS::ButtonAttachment> att;
};
struct Tog : juce::TextButton {
    Tog(APVTS&, const juce::String& id, const juce::String& label, juce::Colour on);
    std::unique_ptr<APVTS::ButtonAttachment> att;
};
struct Combo : juce::ComboBox {
    Combo(APVTS&, const juce::String& id);
    std::unique_ptr<APVTS::ComboBoxAttachment> att;
};
struct Pedal : juce::Component {
    Pedal(juce::String t, juce::String sub, juce::Colour c) : title(std::move(t)), subtitle(std::move(sub)), colour(c) {}
    void paint(juce::Graphics&) override; juce::String title, subtitle; juce::Colour colour;
};
struct Meter : juce::Component {
    explicit Meter(CintaProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override; CintaProcessor& proc; float shown = 0;
};

struct WaveView : juce::Component, juce::FileDragAndDropTarget {
    WaveView(CintaProcessor& p, int d) : proc(p), deck(d) {}
    void paint(juce::Graphics&) override;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&, int, int) override;
    void fileDragEnter(const juce::StringArray&, int, int) override { hover = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { hover = false; repaint(); }
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    CintaProcessor& proc; int deck; bool hover = false; float a0 = 0;
};

struct DeckRow : juce::Component {
    DeckRow(CintaProcessor&, int d, Look&);
    void paint(juce::Graphics&) override; void resized() override;
    CintaProcessor& proc; int deck;
    Tog on, solo, rev, gran; juce::TextButton load { "CARGAR" }, rnd { "AZAR" }, modB { "MOD" };
    juce::OwnedArray<Knob> modKnobs; void showMod(bool m);
    WaveView wave;
    juce::OwnedArray<Knob> knobs;
    std::unique_ptr<juce::FileChooser> chooser;
};

} // namespace ctui

class CintaEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit CintaEditor(CintaProcessor&);
    ~CintaEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
private:
    void timerCallback() override;
    void addKnob(ctui::Pedal& p, const juce::String& id, const juce::String& label, int col, int row);
    CintaProcessor& proc;
    ctui::Look look;
    juce::OwnedArray<ctui::DeckRow> decks;
    juce::OwnedArray<ctui::Pedal> pedals; juce::OwnedArray<ctui::Knob> knobs; juce::OwnedArray<ctui::Foot> feet; juce::OwnedArray<ctui::Combo> combos;
    std::unique_ptr<ctui::Tog> playB, frzB; std::unique_ptr<ctui::Combo> midiBox;
    juce::TextButton prevB { "<" }, nextB { ">" }, fillB { "LLENAR AL AZAR" }, restoreB { "RESTAURAR" };
    juce::ComboBox presetBox; juce::Label headsLbl;
    ctui::Meter meter { proc };
    int lastVersion = -1;
    static constexpr int W = 1240, H = 808;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CintaEditor)
};
