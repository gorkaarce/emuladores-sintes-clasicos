#include "PluginEditor.h"
using namespace lira;

namespace C {
    const juce::Colour bg(0xff12100e), panel(0xff1c1915), edge(0xff3d352b), text(0xffe9dcc3), dim(0xff9a8c75),
                       gold(0xffd9a441), goldDark(0xff7a5a1f), led(0xffff6a2a), knob(0xff2a2520);
}

// ---------------- LookAndFeel
LiraLook::LiraLook() {
    setColour(juce::ComboBox::backgroundColourId, C::knob); setColour(juce::ComboBox::textColourId, C::text);
    setColour(juce::ComboBox::outlineColourId, C::edge); setColour(juce::ComboBox::arrowColourId, C::gold);
    setColour(juce::PopupMenu::backgroundColourId, C::panel); setColour(juce::PopupMenu::textColourId, C::text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, C::goldDark); setColour(juce::PopupMenu::highlightedTextColourId, C::text);
    setColour(juce::TextButton::buttonColourId, C::knob); setColour(juce::TextButton::textColourOffId, C::text);
    setColour(juce::TextButton::textColourOnId, C::bg);
    setColour(juce::Slider::textBoxTextColourId, C::text); setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::TooltipWindow::backgroundColourId, C::panel); setColour(juce::TooltipWindow::textColourId, C::text);
}

void LiraLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    const auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(3.f);
    const float r = juce::jmin(b.getWidth(), b.getHeight()) * .5f; const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    // marcas de escala
    g.setColour(C::dim.withAlpha(.6f));
    for (int i = 0; i <= 10; ++i) { const float a = a0 + (a1 - a0) * (float) i / 10.f;
        g.drawLine(c.x + std::sin(a) * (r - 1.f), c.y - std::cos(a) * (r - 1.f), c.x + std::sin(a) * (r - 4.f), c.y - std::cos(a) * (r - 4.f), 1.f); }
    // arco de valor
    juce::Path arc; arc.addCentredArc(c.x, c.y, r - 6.f, r - 6.f, 0.f, a0, ang, true);
    g.setColour(C::gold.withAlpha(s.isEnabled() ? .85f : .3f)); g.strokePath(arc, juce::PathStrokeType(2.f));
    // cuerpo del mando
    const float kr = r - 9.f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4a4238), c.x - kr * .5f, c.y - kr * .7f, juce::Colour(0xff0b0a09), c.x + kr * .5f, c.y + kr, true));
    g.fillEllipse(c.x - kr, c.y - kr, kr * 2.f, kr * 2.f);
    g.setColour(juce::Colours::black); g.drawEllipse(c.x - kr, c.y - kr, kr * 2.f, kr * 2.f, 1.2f);
    g.setColour(juce::Colour(0x22ffffff)); g.drawEllipse(c.x - kr + 2.f, c.y - kr + 2.f, kr * 2.f - 4.f, kr * 2.f - 4.f, 1.f);
    // indicador
    g.setColour(C::text);
    g.drawLine(c.x + std::sin(ang) * kr * .25f, c.y - std::cos(ang) * kr * .25f, c.x + std::sin(ang) * kr * .9f, c.y - std::cos(ang) * kr * .9f, 2.2f);
}

void LiraLook::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(1.f);
    g.setColour(down || b.getToggleState() ? C::gold : (over ? C::knob.brighter(.2f) : C::knob)); g.fillRoundedRectangle(r, 4.f);
    g.setColour(C::edge); g.drawRoundedRectangle(r, 4.f, 1.f);
}

void LiraLook::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool) {
    // pedal: interruptor metálico con LED
    auto r = b.getLocalBounds().toFloat().reduced(2.f);
    const bool on = b.getToggleState();
    const auto ledC = juce::Point<float>(r.getCentreX(), r.getY() + 8.f);
    g.setColour(on ? C::led : juce::Colour(0xff3a1a10)); g.fillEllipse(ledC.x - 4.f, ledC.y - 4.f, 8.f, 8.f);
    if (on) { g.setColour(C::led.withAlpha(.25f)); g.fillEllipse(ledC.x - 8.f, ledC.y - 8.f, 16.f, 16.f); }
    const auto sw = juce::Rectangle<float>(r.getCentreX() - 13.f, r.getY() + 18.f, 26.f, 26.f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffd8d2c6), sw.getX(), sw.getY(), juce::Colour(0xff57524a), sw.getRight(), sw.getBottom(), false));
    g.fillEllipse(sw); g.setColour(juce::Colours::black.withAlpha(over ? .9f : .6f)); g.drawEllipse(sw, 1.2f);
    g.setColour(C::text); g.setFont(juce::FontOptions(11.f, juce::Font::bold));
    g.drawText(b.getButtonText().toUpperCase(), r.withTop(sw.getBottom() + 2.f), juce::Justification::centredTop);
}

void LiraLook::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) {
    auto r = juce::Rectangle<float>(0, 0, (float) w, (float) h).reduced(.5f);
    g.setColour(C::knob); g.fillRoundedRectangle(r, 3.f); g.setColour(C::edge); g.drawRoundedRectangle(r, 3.f, 1.f);
    juce::Path p; const float ax = (float) w - 10.f, ay = (float) h * .5f;
    p.addTriangle(ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f); g.setColour(C::gold); g.fillPath(p);
}

// ---------------- controles
Knob::Knob(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& l, bool) : label(l) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setVelocityBasedMode(false); slider.setMouseDragSensitivity(220);
    slider.setPopupDisplayEnabled(true, true, nullptr);
    addAndMakeVisible(slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(s, id, slider);
    slider.setDoubleClickReturnValue(true, (double) s.getParameterRange(id).convertFrom0to1(s.getParameter(id)->getDefaultValue()));
}
void Knob::resized() { slider.setBounds(getLocalBounds().withTrimmedBottom(16)); }
void Knob::paint(juce::Graphics& g) {
    g.setColour(C::text); g.setFont(juce::FontOptions(11.f));
    g.drawFittedText(label, getLocalBounds().removeFromBottom(16), juce::Justification::centred, 1, .8f);
}

Switch::Switch(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& l) : label(l) {
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(s.getParameter(id))) box.addItemList(p->choices, 1);
    addAndMakeVisible(box);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(s, id, box);
}
void Switch::resized() { box.setBounds(getLocalBounds().withTrimmedTop(14)); }
void Switch::paint(juce::Graphics& g) {
    g.setColour(C::dim); g.setFont(juce::FontOptions(10.f));
    g.drawFittedText(label.toUpperCase(), getLocalBounds().removeFromTop(14), juce::Justification::centredLeft, 1, .8f);
}

Pedal::Pedal(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& l) {
    setButtonText(l); setClickingTogglesState(true);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(s, id, *this);
}

void Panel::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(.5f);
    g.setColour(C::panel); g.fillRoundedRectangle(r, 6.f);
    g.setColour(C::edge); g.drawRoundedRectangle(r, 6.f, 1.f);
    g.setColour(C::gold); g.setFont(juce::FontOptions(11.f, juce::Font::bold));
    g.drawText(title.toUpperCase(), r.reduced(10.f, 4.f).removeFromTop(16.f), juce::Justification::centredLeft);
    // tornillos
    g.setColour(juce::Colour(0xff4b443a));
    for (auto p : { r.getTopRight() + juce::Point<float>(-9, 9), r.getBottomLeft() + juce::Point<float>(9, -9), r.getBottomRight() + juce::Point<float>(-9, -9) })
        g.fillEllipse(p.x - 3.f, p.y - 3.f, 6.f, 6.f);
}

void Pad::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(2.f);
    const bool on = proc.engine.lit[voice].load() != 0;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffb9a57e), r.getX(), r.getY(), juce::Colour(0xff6b5c43), r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 5.f);
    if (on) { g.setColour(C::led.withAlpha(.55f)); g.fillRoundedRectangle(r, 5.f); }
    g.setColour(juce::Colours::black.withAlpha(.7f)); g.drawRoundedRectangle(r, 5.f, 1.2f);
    g.setColour(juce::Colour(0xff1a1612)); g.setFont(juce::FontOptions(13.f, juce::Font::bold));
    g.drawText(juce::String(voice + 1), r, juce::Justification::centred);
}

int SeqGrid::cellAt(juce::Point<int> p) const {
    const float cw = (float) getWidth() / 16.f, ch = (float) getHeight() / 8.f;
    const int s = (int) ((float) p.x / cw), v = (int) ((float) p.y / ch);
    return (s < 0 || s > 15 || v < 0 || v > 7) ? -1 : v * 16 + s;
}
void SeqGrid::mouseDown(const juce::MouseEvent& e) {
    const int c = cellAt(e.getPosition()); if (c < 0) return;
    paintVal = proc.engine.grid[c / 16][c % 16] ? 0 : 1; proc.engine.grid[c / 16][c % 16] = (uint8_t) paintVal; lastCell = c; repaint();
}
void SeqGrid::mouseDrag(const juce::MouseEvent& e) {
    const int c = cellAt(e.getPosition()); if (c < 0 || c == lastCell) return;
    proc.engine.grid[c / 16][c % 16] = (uint8_t) paintVal; lastCell = c; repaint();
}
void SeqGrid::paint(juce::Graphics& g) {
    const float cw = (float) getWidth() / 16.f, ch = (float) getHeight() / 8.f;
    const int L = 4 * (1 + (int) proc.apvts.getRawParameterValue("len")->load()); const int st = proc.engine.uiStep.load();
    const bool mel = proc.apvts.getRawParameterValue("seqMode")->load() > .5f;
    for (int v = 0; v < 8; ++v) for (int s = 0; s < 16; ++s) {
        auto r = juce::Rectangle<float>((float) s * cw, (float) v * ch, cw, ch).reduced(1.5f);
        const bool on = proc.engine.grid[v][s] != 0;
        juce::Colour base = s >= L ? juce::Colour(0xff17140f) : ((s / 4) % 2 ? juce::Colour(0xff2a241c) : juce::Colour(0xff221e18));
        if (s == st) base = base.brighter(.35f);
        g.setColour(base); g.fillRoundedRectangle(r, 2.f);
        if (on) { g.setColour(s >= L ? C::goldDark.withAlpha(.5f) : (s == st ? C::led : C::gold)); g.fillRoundedRectangle(r.reduced(2.f), 2.f); }
    }
    g.setColour(C::dim); g.setFont(juce::FontOptions(9.f));
    if (mel) g.drawText("agudo", getLocalBounds().removeFromTop(10).toFloat(), juce::Justification::topRight);
}

void Scope::pull() {
    auto& f = proc.engine.scopeFifo; int s1, z1, s2, z2; const int n = f.getNumReady();
    f.prepareToRead(n, s1, z1, s2, z2);
    auto put = [this](float x) { buf[(size_t) w] = x; w = (w + 1) % (int) buf.size(); };
    for (int i = 0; i < z1; ++i) put(proc.engine.scopeBuf[(size_t) (s1 + i)]);
    for (int i = 0; i < z2; ++i) put(proc.engine.scopeBuf[(size_t) (s2 + i)]);
    f.finishedRead(z1 + z2); repaint();
}
void Scope::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0b0f0a)); g.fillRoundedRectangle(r, 4.f);
    g.setColour(juce::Colour(0xff1d2a1a)); for (int i = 1; i < 4; ++i) g.drawHorizontalLine((int) (r.getHeight() * (float) i / 4.f), r.getX(), r.getRight());
    juce::Path p; const int n = (int) buf.size();
    for (int i = 0; i < n; ++i) { const float x = r.getX() + r.getWidth() * (float) i / (float) (n - 1);
        const float y = r.getCentreY() - juce::jlimit(-1.f, 1.f, buf[(size_t) ((w + i) % n)]) * r.getHeight() * .45f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y); }
    g.setColour(juce::Colour(0xff9cf07a)); g.strokePath(p, juce::PathStrokeType(1.2f));
    g.setColour(C::edge); g.drawRoundedRectangle(r.reduced(.5f), 4.f, 1.f);
}

void Lcd::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff1a0d06)); g.fillRoundedRectangle(r, 4.f);
    g.setColour(C::edge); g.drawRoundedRectangle(r.reduced(.5f), 4.f, 1.f);
    const int mode = proc.engine.clockMode.load();
    g.setColour(C::led); g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 17.f, juce::Font::bold));
    g.drawText(juce::String(juce::roundToInt(proc.engine.bpmNow.load())) + " BPM", r.reduced(8.f, 0.f), juce::Justification::centredRight);
    g.setColour(C::dim); g.setFont(juce::FontOptions(10.f));
    g.drawText(mode == 1 ? "HOST" : (mode == 2 ? "MIDI IN" : "INTERNO"), r.reduced(8.f, 0.f), juce::Justification::centredLeft);
}

static const char* const KEYMAP = "asdfghjk";
bool LiraEditor::keyPressed(const juce::KeyPress& k) {
    if (k.getKeyCode() == juce::KeyPress::spaceKey) { if (auto* p = proc.apvts.getParameter("run")) p->setValueNotifyingHost(p->getValue() > .5f ? 0.f : 1.f); return true; }
    const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase(k.getTextCharacter());
    for (int i = 0; i < 8; ++i) if (ch == KEYMAP[i] || ch == (juce::juce_wchar) ('1' + i)) return true;
    return false;
}
bool LiraEditor::keyStateChanged(bool) {
    bool used = false;
    for (int i = 0; i < 8; ++i) {
        const bool d = juce::KeyPress::isKeyCurrentlyDown(KEYMAP[i]) || juce::KeyPress::isKeyCurrentlyDown(KEYMAP[i] - 32) || juce::KeyPress::isKeyCurrentlyDown('1' + i);
        if (d != keyDown[i]) { keyDown[i] = d; if (d) proc.engine.pads[i] |= 2; else proc.engine.pads[i] &= ~2; used = true; }
    }
    return used;
}

// ---------------- editor
Knob* LiraEditor::addK(const juce::String& id, bool big) {
    int idx = 0; for (int i = 0; i < NUM_F; ++i) if (id == F_ID[i]) idx = i;
    auto* k = knobs.add(new Knob(proc.apvts, id, juce::String::fromUTF8(F_NAME[idx]), big));
    content.addAndMakeVisible(k); K[id] = k; return k;
}
Switch* LiraEditor::addS(const juce::String& id, const char* label) {
    auto* s = switches.add(new Switch(proc.apvts, id, juce::String::fromUTF8(label))); content.addAndMakeVisible(s); S[id] = s; return s;
}
Panel* LiraEditor::addP(const juce::String& key, const juce::String& title) {
    auto* p = panels.add(new Panel(title)); content.addAndMakeVisible(p); p->toBack(); PN[key] = p; return p;
}

LiraEditor::LiraEditor(LiraProcessor& p) : AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&look);
    addAndMakeVisible(content);
    for (auto [k, t] : std::vector<std::pair<const char*, const char*>> { { "voc", "Voces" }, { "lfo", "Hyper LFO" }, { "dly", "Retardo modulado" }, { "mas", "General" },
            { "ch", "Coro" }, { "ph", "Phaser" }, { "ec", "Eco de cinta" }, { "fz", "Congelador" }, { "rv", "Reverb" }, { "seq", "Secuenciador" }, { "fil", "Filtros + entrada" } })
        addP(k, juce::String::fromUTF8(t));
    for (int i = 0; i < 8; ++i) { auto* k = addK("tune" + juce::String(i)); k->label = "Voz " + juce::String(i + 1); }
    for (int i = 0; i < 8; ++i) { auto* pd = pads.add(new Pad(proc, i)); content.addAndMakeVisible(pd); }
    for (int i = 0; i < 4; ++i) { addK("sharp" + juce::String(i))->label = "Sharp"; addK("mod" + juce::String(i))->label = "Mod"; addS("src" + juce::String(i), ("Fuente " + juce::String(i * 2 + 1) + "-" + juce::String(i * 2 + 2)).toRawUTF8()); }
    addK("hold0")->label = "Hold 1-4"; addK("hold1")->label = "Hold 5-8"; addS("env0", "Env 1-4"); addS("env1", "Env 5-8");
    for (auto id : { "lfoA", "lfoB" }) addK(id); addS("lfoMode", "Modo"); addS("lfoSync", "Sinc.");
    for (auto id : { "dtA", "dtB", "fb", "dmix", "dmodA", "dmodB" }) addK(id); addS("dSrc", "Fuente mod.");
    for (auto id : { "vib", "drift", "width", "bright", "drive" }) addK(id); addK("vol", true); addS("midiMode", "Modo MIDI");
    for (auto id : { "chRate", "chDepth", "chMix", "phRate", "phDepth", "phRes", "phMix", "pTime", "pFb", "pTone", "pWow", "pSpread", "pMix",
                     "fzLen", "fzFade", "fzLvl", "rSize", "rDamp", "rDrive", "rMix" }) addK(id);
    for (auto id : { "lpF", "lpQ", "hpF", "hpQ", "fMod", "inGain" }) addK(id); addS("fSlope", "Pendiente"); addS("inDest", "Entrada a");
    for (auto id : { "bpm", "gate", "prob", "glide", "evo" }) addK(id);
    addS("seqMode", "Modo"); addS("div", "Paso"); addS("len", "Longitud"); addS("oct", "Octava"); addS("mPool", "Melodía en"); addS("seqSync", "Reloj"); addS("scale", "Escala"); addS("root", "Tónica");
    const char* pedIds[6] = { "chOn", "phOn", "fzOn", "eOn", "rvOn", "run" }; const char* pedN[6] = { "On", "On", "Congelar", "On", "On", "Marcha" };
    for (int i = 0; i < 6; ++i) { auto* b = pedals.add(new Pedal(proc.apvts, pedIds[i], pedN[i])); content.addAndMakeVisible(b); if (i == 5) runB = b; }
    content.addAndMakeVisible(grid); content.addAndMakeVisible(scope);
    presetBox.addItemList(proc.presetNames, 1); presetBox.setSelectedItemIndex(proc.currentPreset, juce::dontSendNotification);
    presetBox.onChange = [this] { const int i = presetBox.getSelectedItemIndex(); if (i >= 0 && i != proc.currentPreset) proc.loadPreset(i); };
    prevB.onClick = [this] { const int n = proc.presetNames.size(); proc.loadPreset((proc.currentPreset + n - 1) % n); };
    nextB.onClick = [this] { proc.loadPreset((proc.currentPreset + 1) % proc.presetNames.size()); };
    randB.onClick = [this] { proc.randomGrid(); grid.repaint(); };
    clearB.onClick = [this] { proc.clearGrid(); grid.repaint(); };
    mutB.onClick = [this] { proc.engine.mutateReq = true; };
    fitB.onClick = [this] { proc.fitDrones(); };
    clkB.setClickingTogglesState(true); clkB.setTooltip("Enviar reloj MIDI (Start/Stop y pulsos) por la salida MIDI");
    clkAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, "clockOut", clkB);
    content.addAndMakeVisible(clkB); clkB.setWantsKeyboardFocus(false);
    tuneB.setTooltip(juce::String::fromUTF8("Envía la afinación de la voz 1 por MIDI (CC102/103, canal 16) para la Cristal FM-6"));
    tuneB.onClick = [this] { proc.sendTune = true; }; content.addAndMakeVisible(tuneB); tuneB.setWantsKeyboardFocus(false);
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &prevB, &nextB, &randB, &clearB, &mutB, &fitB, &lcd }) content.addAndMakeVisible(c);
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &prevB, &nextB, &randB, &clearB, &mutB, &fitB }) c->setWantsKeyboardFocus(false);
    setWantsKeyboardFocus(true);
    setResizable(true, true); setResizeLimits(W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio((double) W / (double) H);
    setSize(W, H);
    startTimerHz(30);
    juce::MessageManager::callAsync([sp = juce::Component::SafePointer<LiraEditor>(this)] { if (sp) sp->grabKeyboardFocus(); });
}
LiraEditor::~LiraEditor() { stopTimer(); setLookAndFeel(nullptr); }

void LiraEditor::timerCallback() {
    scope.pull();
    if (proc.presetChanged.exchange(false)) presetBox.setSelectedItemIndex(proc.currentPreset, juce::dontSendNotification);
    grid.repaint(); lcd.repaint(); for (auto* p : pads) p->repaint();
}

void LiraEditor::paint(juce::Graphics& g) {
    g.fillAll(C::bg);
    g.addTransform(juce::AffineTransform::scale((float) getWidth() / (float) W));
    g.setColour(C::text); g.setFont(juce::FontOptions(30.f, juce::Font::bold));
    g.drawText("LIRIO-8", 20, 4, 170, 40, juce::Justification::centredLeft);
    g.setColour(C::gold); g.setFont(juce::FontOptions(11.f));
    g.drawText(juce::String::fromUTF8("SINTETIZADOR DE DRONES · 8 VOCES"), 22, 44, 300, 14, juce::Justification::centredLeft);
    g.setColour(C::dim); g.drawText("PRESET", 420, 2, 80, 14, juce::Justification::centredLeft);
}

void LiraEditor::resized() {
    content.setBounds(0, 0, W, H);
    content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W));
    const int kw = 56, sh = 38;
    auto kAt = [&](const juce::String& id, int x, int y, int w = 56, int h = 72) { if (auto* k = K[id]) k->setBounds(x, y, w, h); };
    auto sAt = [&](const juce::String& id, int x, int y, int w = 104) { if (auto* s = S[id]) s->setBounds(x, y, w, sh); };
    auto row = [&](std::initializer_list<const char*> ids, int x, int y) { for (auto id : ids) { kAt(id, x, y); x += kw; } };
    // cabecera
    presetBox.setBounds(420, 18, 300, 28); prevB.setBounds(386, 18, 30, 28); nextB.setBounds(724, 18, 30, 28);
    scope.setBounds(1000, 10, 310, 50);
    // fila 1
    PN["voc"]->setBounds(10, 70, 660, 320);
    for (int i = 0; i < 8; ++i) { const int x = 22 + i * 64 + (i >= 4 ? 12 : 0); kAt("tune" + juce::String(i), x + 2, 92, 60, 76); pads[i]->setBounds(x + 4, 172, 56, 40); }
    for (int p = 0; p < 4; ++p) { const int x = 22 + p * 128 + (p >= 2 ? 12 : 0) + 4; kAt("sharp" + juce::String(p), x, 222); kAt("mod" + juce::String(p), x + 60, 222); sAt("src" + juce::String(p), x + 4, 300, 112); }
    kAt("hold0", 560, 92, 60, 76); sAt("env0", 556, 172, 104); kAt("hold1", 560, 222, 60, 76); sAt("env1", 556, 300, 104); tuneB.setBounds(556, 346, 104, 34);
    PN["lfo"]->setBounds(680, 70, 140, 320); kAt("lfoA", 690, 92, 60, 76); kAt("lfoB", 750, 92, 60, 76); sAt("lfoMode", 692, 190, 116); sAt("lfoSync", 692, 240, 116);
    PN["dly"]->setBounds(830, 70, 245, 320); row({ "dtA", "dtB", "fb", "dmix" }, 842, 92); row({ "dmodA", "dmodB" }, 842, 190); sAt("dSrc", 842, 300, 116);
    PN["mas"]->setBounds(1085, 70, 225, 320); row({ "vib", "drift", "width", "bright" }, 1086, 92); kAt("drive", 1096, 190); kAt("vol", 1170, 180, 100, 110); sAt("midiMode", 1096, 300, 190);
    // fila 2: pedales
    int x = 10; const int y2 = 400, ph = 200;
    auto pedalPanel = [&](const char* key, std::initializer_list<const char*> ids, int pedIdx) {
        const int w = (int) ids.size() * kw + 24; PN[key]->setBounds(x, y2, w, ph);
        row(ids, x + 12, y2 + 24); pedals[pedIdx]->setBounds(x + w / 2 - 40, y2 + 104, 80, 80); x += w + 10; };
    pedalPanel("ch", { "chRate", "chDepth", "chMix" }, 0);
    pedalPanel("ph", { "phRate", "phDepth", "phRes", "phMix" }, 1);
    pedalPanel("ec", { "pTime", "pFb", "pTone", "pWow", "pSpread", "pMix" }, 3);
    pedalPanel("fz", { "fzLen", "fzFade", "fzLvl" }, 2);
    pedalPanel("rv", { "rSize", "rDamp", "rDrive", "rMix" }, 4);
    // fila 3: secuenciador + filtros
    PN["seq"]->setBounds(10, 610, 900, 200);
    row({ "bpm", "gate", "prob", "glide", "evo" }, 22, 632);
    sAt("seqMode", 22, 710, 70); sAt("div", 96, 710, 70); sAt("len", 170, 710, 70); sAt("oct", 244, 710, 66);
    sAt("mPool", 22, 756, 96); sAt("seqSync", 122, 756, 80); sAt("root", 206, 756, 60);
    sAt("scale", 316, 632, 150);
    grid.setBounds(316, 676, 480, 124);
    runB->setBounds(810, 618, 80, 76); randB.setBounds(806, 700, 90, 28); mutB.setBounds(806, 734, 90, 28); clearB.setBounds(806, 768, 90, 28);
    fitB.setBounds(476, 646, 130, 24); lcd.setBounds(612, 638, 132, 32); clkB.setBounds(748, 640, 54, 28);
    PN["fil"]->setBounds(920, 610, 390, 200);
    row({ "lpF", "lpQ", "hpF", "hpQ", "fMod" }, 932, 632); kAt("inGain", 1212, 632);
    sAt("fSlope", 936, 730, 120); sAt("inDest", 1080, 730, 120);
}

