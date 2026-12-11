#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class CristalEditor;

namespace crui {

struct Look : juce::LookAndFeel_V4 {
    Look();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::FontOptions(13.f); }
    juce::Font getPopupMenuFont() override { return juce::FontOptions(14.f); }
    juce::Font getTextButtonFont(juce::TextButton&, int h) override { return juce::FontOptions(juce::jmin(13.f, (float) h * .5f), juce::Font::bold); }
};
struct PKnob : juce::Component { // ligado a un parámetro del host
    PKnob(juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label);
    void resized() override; void paint(juce::Graphics&) override;
    juce::Slider s; juce::String label; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};
struct VKnob : juce::Component { // valor del patch
    VKnob(const juce::String& l, int maxV, std::function<int()> g, std::function<void(int)> st, int def);
    void resized() override; void paint(juce::Graphics&) override; void refresh();
    juce::Slider s; juce::String label; std::function<int()> get; std::function<void(int)> set;
};
struct Panel : juce::Component { explicit Panel(juce::String t) : title(std::move(t)) {} void paint(juce::Graphics&) override; juce::String title; };
struct Lcd : juce::Component { explicit Lcd(CristalProcessor& p) : proc(p) {} void paint(juce::Graphics&) override; CristalProcessor& proc; };
struct Scope : juce::Component { explicit Scope(CristalProcessor& p) : proc(p) {} void paint(juce::Graphics&) override; void pull(); CristalProcessor& proc; std::array<float, 400> buf {}; int w = 0; };
struct AlgView : juce::Component { explicit AlgView(CristalProcessor& p) : proc(p) {} void paint(juce::Graphics&) override; CristalProcessor& proc; };
struct OpTable : juce::Component {
    explicit OpTable(CristalProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseDoubleClick(const juce::MouseEvent&) override;
    CristalProcessor& proc; int dragRow = -1, dragCol = -1, startV = 0, startY = 0;
    bool hit(juce::Point<int>, int& row, int& col) const;
};
struct SeqGrid : juce::Component {
    explicit SeqGrid(CristalEditor& e) : ed(e) {}
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; CristalEditor& ed;
    static constexpr int ROWS = 15, LABEL_W = 46;
};
struct Piano : juce::Component {
    explicit Piano(CristalEditor& e) : ed(e) {}
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override;
    int keyAt(juce::Point<float>) const; CristalEditor& ed; int down = -1;
};

} // namespace crui

class CristalEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit CristalEditor(CristalProcessor&);
    ~CristalEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    bool keyStateChanged(bool) override;
    void refreshAll();
    CristalProcessor& proc;
    int page = 0;
    void noteOn(int m, float v) { proc.engine.pushNote(m, v); }
    void noteOff(int m) { proc.engine.pushNote(m, 0.f); }
private:
    void timerCallback() override;
    crui::Look look; juce::Component content;
    juce::OwnedArray<crui::Panel> panels; juce::OwnedArray<crui::PKnob> pknobs; juce::OwnedArray<crui::VKnob> vknobs;
    std::map<juce::String, juce::Component*> C;
    crui::Lcd lcd { proc }; crui::Scope scope { proc }; crui::AlgView alg { proc }; crui::OpTable ops { proc }; crui::SeqGrid grid { *this }; crui::Piano piano { *this };
    juce::ComboBox voiceBox, lfoBox, patBox, scaleBox, rootBox, divBox, syncBox, styleBox, modeBox;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> cAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> bAtt;
    juce::TextButton prevB { "<" }, nextB { ">" }, dacB { "DAC 12 BITS" }, panicB { "PANICO" }, algDn { "-" }, algUp { "+" }, fbDn { "-" }, fbUp { "+" },
        chB { "CORO" }, dlB { "DELAY" }, rvB { "REVERB" }, runB { "RUN / STOP" }, clkB { "CLK OUT" }, ocDn { "-" }, ocUp { "+" }, lnDn { "-" }, lnUp { "+" },
        pg1 { "1-16" }, pg2 { "17-32" }, genB { "Generar" }, mutB { "Mutar" }, clrB { "Borrar" }, undoB { "Deshacer" }, kDn { "-" }, kUp { "+" },
        susB { "SUSTAIN" }, folB { "Seguir Lirio-8" }, hzB { "Afinar" }, fine0 { "Fino 0" };
    juce::Label algV, fbV, ocV, lnV, kV, hzLbl; juce::TextEditor hzEd;
    bool kd[17] {};
    static constexpr int W = 1360, H = 980;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CristalEditor)
};
