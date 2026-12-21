#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class PerkEditor;

namespace pkui {

struct Look : juce::LookAndFeel_V4 {
    Look();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::FontOptions(13.f); }
    juce::Font getPopupMenuFont() override { return juce::FontOptions(14.f); }
    juce::Font getTextButtonFont(juce::TextButton&, int h) override { return juce::FontOptions(juce::jmin(13.f, (float) h * .5f), juce::Font::bold); }
};

// Mando con valor propio (no ligado a un parámetro del host): lo usan los encoders de pista
struct Enc : juce::Component {
    Enc(); void resized() override; void paint(juce::Graphics&) override;
    juce::Slider s; juce::String label, text; bool locked = false, big = false;
    std::function<float()> get; std::function<void(float)> set; std::function<void()> reset;
    void refresh() { if (!s.isMouseButtonDown() && get) s.setValue(get(), juce::dontSendNotification); s.getProperties().set("locked", locked); s.repaint(); repaint(); }
};
// Mando ligado a un parámetro del host
struct PKnob : juce::Component {
    PKnob(juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label, bool big = false);
    void resized() override; void paint(juce::Graphics&) override;
    juce::Slider s; juce::String label; bool big;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};
struct Panel : juce::Component { explicit Panel(juce::String t) : title(std::move(t)) {} void paint(juce::Graphics&) override; juce::String title; };

struct Lcd : juce::Component { explicit Lcd(::PerkEditor& e) : ed(e) {} void paint(juce::Graphics&) override; ::PerkEditor& ed; };
struct Scope : juce::Component { explicit Scope(PerkProcessor& p) : proc(p) {} void paint(juce::Graphics&) override; void pull(); PerkProcessor& proc; std::array<float, 400> buf {}; int w = 0; };
struct Pads : juce::Component { explicit Pads(::PerkEditor& e) : ed(e) {} void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; ::PerkEditor& ed; int lastSeen[16] {}; double flashUntil[16] {}; };
struct Steps : juce::Component { explicit Steps(::PerkEditor& e) : ed(e) {} void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; ::PerkEditor& ed; };
struct PatGrid : juce::Component { explicit PatGrid(::PerkEditor& e) : ed(e) {} void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; ::PerkEditor& ed; };

} // namespace pkui

class PerkEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit PerkEditor(PerkProcessor&);
    ~PerkEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    bool keyStateChanged(bool) override;

    PerkProcessor& proc;
    int cur = 0, page = 0, spage = 0, lockStep = -1;
    bool lockMode = false, accMode = false, muteMode = false;
    int lockTarget() const { return page < 3 && lockMode ? lockStep : -1; }
    void selTrack(int t);
    void refreshAll();

private:
    void timerCallback() override;
    void setPage(int p);
    void rebuildPresetList(); int currentItem() const; void loadItem(int id); void stepItem(int d);
    void quickSave(); void askSave(bool asCopy); void askRename();
    void askName(const juce::String& title, const juce::String& msg, const juce::String& def, const juce::String& okText, std::function<void(juce::String)> done);
    juce::Array<juce::File> kitFiles;
    juce::TextButton saveB { "GUARDAR" }, saveAsB { "GUARDAR COMO" }, renameB { "RENOMBRAR" };
    pkui::Look look;
    juce::Component content;
    juce::OwnedArray<pkui::Panel> panels; juce::OwnedArray<pkui::PKnob> pknobs; juce::OwnedArray<pkui::Enc> encs;
    std::map<juce::String, juce::Component*> C;
    pkui::Lcd lcd { *this }; pkui::Scope scope { proc }; pkui::Pads pads { *this }; pkui::Steps steps { *this }; pkui::PatGrid grid { *this };
    juce::ComboBox presetBox, kitBox, machBox, styleBox, syncBox, baseBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> syncAtt, baseAtt;
    juce::TextButton prevB { "<" }, nextB { ">" }, playB { "PLAY" }, recB { "REC" }, clkB { "CLK OUT" }, keepB { "Mantener kit" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playAtt, clkAtt, keepAtt;
    juce::TextButton genB { "Generar patrón" }, mutB { "Mutar" }, lkB { "Locks al azar" }, sndB { "Sonido al azar" }, kitRB { "Kit al azar" },
                     clrTB { "Borrar pista" }, clrB { "Borrar patrón" }, undoB { "Deshacer" };
    juce::TextButton lenDn { "-" }, lenUp { "+" }, accB { "Acento" }, lockB { "Lock" }, unlockB { "Quitar locks" }, muteB { "Mute" };
    juce::OwnedArray<juce::TextButton> pageB, spageB, shapeB;
    juce::Label lenLbl;
    bool keyDown[16] {};
    static constexpr int W = 1360, H = 900;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PerkEditor)
};
