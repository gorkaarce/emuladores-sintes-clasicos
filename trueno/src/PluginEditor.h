#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class TruenoEditor;
#define U8(s) juce::String::fromUTF8(s)

namespace tui {

struct Look : juce::LookAndFeel_V4 {
    Look();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::FontOptions(12.5f, juce::Font::bold); }
    juce::Font getPopupMenuFont() override { return juce::FontOptions(14.f); }
    juce::Font getTextButtonFont(juce::TextButton&, int h) override { return juce::FontOptions(juce::jmin(11.5f, (float) h * .42f), juce::Font::bold); }
};

struct Canvas : juce::Component { std::function<void(juce::Graphics&)> draw; void paint(juce::Graphics& g) override { if (draw) draw(g); } };
struct KSlider : juce::Slider { std::function<void()> onDbl; void mouseDoubleClick(const juce::MouseEvent&) override { if (onDbl) onDbl(); } };
// Mando giratorio: ligado a un parámetro, o a un lock del paso elegido
struct Knob : juce::Component {
    Knob(::TruenoEditor& e, const juce::String& id, const juce::String& label, int track = -1, int k = -1, bool big = false);
    void resized() override; void paint(juce::Graphics&) override;
    void refresh();
    ::TruenoEditor& ed; KSlider s; juce::String id, label; int track, k; bool big, locked = false; juce::String shown;
    juce::RangedAudioParameter* prm = nullptr;
};

// Conmutador de palanca de 3 posiciones (ALGO / MODE / VCF)
struct Switch3 : juce::Component {
    Switch3(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& title, juce::StringArray labels);
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override;
    int idx = 0; juce::String title; juce::StringArray labels; std::unique_ptr<juce::ParameterAttachment> att;
};

struct Display : juce::Component { explicit Display(::TruenoEditor& e) : ed(e) {} void paint(juce::Graphics&) override; ::TruenoEditor& ed; };
struct Meter : juce::Component { std::function<float()> get; juce::Colour c { 0xffff3b1f }; bool reverse = false; void paint(juce::Graphics&) override; };
struct Grid : juce::Component {
    explicit Grid(::TruenoEditor& e) : ed(e) {}
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override;
    ::TruenoEditor& ed; int lastTrig[trn::NT] {}; double flash[trn::NT] {}; int paintVal = -1, paintRow = -1, lastPainted = -1;
    juce::Rectangle<float> stepRect(int row, int col) const; juce::Rectangle<float> tapRect(int row) const; juce::Rectangle<float> labelRect(int row) const;
};
struct Wave : juce::Component {
    explicit Wave(::TruenoEditor& e) : ed(e) {}
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override; void mouseDoubleClick(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override;
    int xToPos(float x) const; float posToX(int p) const; int markerAt(float x) const; int sliceAt(int pos) const;
    ::TruenoEditor& ed; int drag = -1; int hover = -1;
};

} // namespace tui

class TruenoEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer {
public:
    explicit TruenoEditor(TruenoProcessor&);
    ~TruenoEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&, int, int) override;

    TruenoProcessor& proc;
    int cur = 0, fn = 0, lockStep = -1, page = 0; // fn: 0 pasos 1 acento 2 ratchet 3 prob 4 odds1 5 odds2 6 lock
    int lockFor(int t) const { return t == cur ? lockStep : -1; }
    void selTrack(int t);
    void refreshAll();
    juce::String valueText(int t, int k, float v) const;
    juce::String knobLabel(int t, int k) const;
    juce::String algoText(int t) const;
    static constexpr int W = 1600, H = 1010;

private:
    void timerCallback() override;
    void layoutVoices();
    void rebuildPresetList(); int currentItem() const; void loadItem(int id); void stepItem(int d); void askSave(bool asCopy); void quickSave(); void askRename();
    void askName(const juce::String& title, const juce::String& msg, const juce::String& def, const juce::String& okText, std::function<void(juce::String)> done);
    juce::Array<juce::File> kitFiles; juce::TextButton saveB { "GUARDAR" }, saveAsB { "GUARDAR COMO" }, renameB { "RENOMBRAR" }, keepB { U8("MANT. PATRÓN") }, patRndB { U8("PATRÓN AZAR") }, sndRndB { U8("SONIDO AZAR") }, lckRndB { U8("LOCKS AZAR") };
    tui::Look look;
    tui::Canvas content; juce::Image bg; void drawPanel(juce::Graphics&);
    juce::OwnedArray<tui::Knob> knobs; juce::OwnedArray<tui::Switch3> switches;
    tui::Display display { *this }; tui::Grid grid { *this }; tui::Wave wave { *this }; tui::Meter grMeter, outMeter, lfoMeter;
    juce::ComboBox presetBox, genBox, lWaveBox, lVoiceBox, lDestBox, grooveBox, recSrcBox, recBarsBox, syncBox;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAtt;
    juce::TextButton prevB { "<" }, nextB { ">" }, playB { "PLAY" }, recB { "REC" }, clkB { "CLK OUT" }, dSyncB { "SYNC" }, dVintB { "VINTAGE" }, lSyncB { "SYNC" }, lofiB { "12 BIT" };
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ButtonAttachment> btnAtt;
    juce::OwnedArray<juce::TextButton> fnB, pageB, sliceB;
    juce::TextButton unlockB { "QUITAR LOCKS" }, genB { "GENERAR" }, mutB { "MUTAR" }, kitB { "KIT AZAR" }, clrTB { "BORRAR PISTA" }, clrB { "BORRAR TODO" }, undoB { "DESHACER" };
    juce::TextButton loadB { "CARGAR" }, rndB { "AZAR" }, noneB { "QUITAR" }, grabB { "GRABAR" };
    // ajustes de pista
    juce::TextButton lenDn { "-" }, lenUp { "+" }, spdDn { "-" }, spdUp { "+" }, dirB { "" }, shDn { "-" }, shUp { "+" }, ekDn { "-" }, ekUp { "+" }, erDn { "-" }, erUp { "+" }, eOnB { "EUCLIDEO" }, muteB { "MUTE" };
    std::unique_ptr<juce::FileChooser> chooser;
    int lastVersion = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TruenoEditor)
};
