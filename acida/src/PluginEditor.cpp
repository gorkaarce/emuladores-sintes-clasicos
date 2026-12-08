#include "PluginEditor.h"
using namespace acui;
using acida::Step;

namespace col {
    const juce::Colour bg(0xff141210), plate(0xff2a2826), plate2(0xff1f1d1b), edge(0xff4a4641), cream(0xffeae3d2), dim(0xffa29b8b),
                       orange(0xffff6a1a), amber(0xffffb347), vfd(0xff120c05), ds1(0xffd5a21c), ds2(0xff8d6407), dl1(0xff5b3a86), dl2(0xff2e1b4c);
}

// ---------------- aspecto
Look::Look() {
    setColour(juce::ComboBox::backgroundColourId, col::vfd); setColour(juce::ComboBox::textColourId, col::amber);
    setColour(juce::ComboBox::outlineColourId, col::edge); setColour(juce::ComboBox::arrowColourId, col::amber);
    setColour(juce::PopupMenu::backgroundColourId, col::plate2); setColour(juce::PopupMenu::textColourId, col::cream);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, col::orange); setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
    setColour(juce::TextButton::textColourOffId, col::cream); setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    setColour(juce::BubbleComponent::backgroundColourId, col::vfd); setColour(juce::BubbleComponent::outlineColourId, col::edge);
    setColour(juce::TooltipWindow::textColourId, col::amber);
}

void Look::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    const auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(2.f);
    const float r = juce::jmin(b.getWidth(), b.getHeight()) * .5f; const auto c = b.getCentre(); const float ang = a0 + pos * (a1 - a0);
    const auto tick = s.getProperties()["tick"].isVoid() ? col::cream : juce::Colour((juce::uint32) (juce::int64) s.getProperties()["tick"]);
    g.setColour(tick.withAlpha(.7f));
    for (int i = 0; i <= 10; ++i) { const float a = a0 + (a1 - a0) * (float) i / 10.f;
        g.drawLine(c.x + std::sin(a) * r, c.y - std::cos(a) * r, c.x + std::sin(a) * (r - 4.f), c.y - std::cos(a) * (r - 4.f), i % 5 == 0 ? 1.6f : 1.f); }
    // faldón estriado
    const float kr = r - 6.f;
    g.setColour(juce::Colour(0xff0d0d0d)); g.fillEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour(juce::Colour(0xff2b2b2b));
    for (int i = 0; i < 24; ++i) { const float a = (float) i / 24.f * juce::MathConstants<float>::twoPi;
        g.drawLine(c.x + std::sin(a) * kr * .78f, c.y - std::cos(a) * kr * .78f, c.x + std::sin(a) * kr * .98f, c.y - std::cos(a) * kr * .98f, 1.2f); }
    // tapa
    const float cr = kr * .7f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff5a5a5a), c.x - cr * .5f, c.y - cr * .6f, juce::Colour(0xff151515), c.x + cr * .6f, c.y + cr, true));
    g.fillEllipse(c.x - cr, c.y - cr, cr * 2, cr * 2);
    g.setColour(col::cream); g.drawLine(c.x + std::sin(ang) * cr * .2f, c.y - std::cos(ang) * cr * .2f, c.x + std::sin(ang) * kr * .95f, c.y - std::cos(ang) * kr * .95f, 2.4f);
}

void Look::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(1.f); const bool on = b.getToggleState();
    g.setGradientFill(juce::ColourGradient(on ? col::orange : juce::Colour(0xff5b5853), 0, r.getY(), on ? juce::Colour(0xffb5420c) : juce::Colour(0xff35332f), 0, r.getBottom(), false));
    g.fillRoundedRectangle(r, 4.f);
    if (over) { g.setColour(juce::Colours::white.withAlpha(.07f)); g.fillRoundedRectangle(r, 4.f); }
    g.setColour(juce::Colours::black.withAlpha(down ? .9f : .6f)); g.drawRoundedRectangle(r, 4.f, 1.f);
}

void Look::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat(); const bool on = b.getToggleState();
    const float d = juce::jmin(r.getWidth(), r.getHeight() - 22.f) * .8f; const auto c = juce::Point<float>(r.getCentreX(), r.getY() + d * .5f + 4.f + (down ? 2.f : 0.f));
    g.setColour(juce::Colour(0xff2b2b2b)); g.fillEllipse(c.x - d * .5f - 3, c.y - d * .5f - 3, d + 6, d + 6);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfffafafa), c.x - d * .2f, c.y - d * .3f, juce::Colour(0xff5e5e5e), c.x + d * .5f, c.y + d * .5f, true));
    g.fillEllipse(c.x - d * .5f, c.y - d * .5f, d, d);
    if (over) { g.setColour(juce::Colours::white.withAlpha(.12f)); g.fillEllipse(c.x - d * .5f, c.y - d * .5f, d, d); }
    const auto led = juce::Point<float>(r.getX() + 10.f, r.getBottom() - 10.f);
    g.setColour(on ? juce::Colour(0xffff4a2a) : juce::Colour(0xff4a1d15)); g.fillEllipse(led.x - 5, led.y - 5, 10, 10);
    if (on) { g.setColour(juce::Colour(0x55ff4a2a)); g.fillEllipse(led.x - 10, led.y - 10, 20, 20); }
    g.setColour(b.findColour(juce::ToggleButton::textColourId)); g.setFont(juce::FontOptions(12.f, juce::Font::bold));
    g.drawText(b.getButtonText(), r.withTrimmedLeft(20).removeFromBottom(20), juce::Justification::centredLeft);
}

void Look::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) {
    auto r = juce::Rectangle<float>(0, 0, (float) w, (float) h);
    g.setColour(col::vfd); g.fillRoundedRectangle(r, 4.f); g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 4.f, 1.f);
    juce::Path p; const float ax = (float) w - 11.f, ay = (float) h * .5f; p.addTriangle(ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3); g.setColour(col::amber); g.fillPath(p);
}

// ---------------- controles
Knob::Knob(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& l, juce::Colour t) : label(l), textC(t) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity(220); slider.setPopupDisplayEnabled(true, true, nullptr);
    slider.getProperties().set("tick", (juce::int64) t.getARGB());
    addAndMakeVisible(slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(s, id, slider);
    auto* p = s.getParameter(id); slider.setDoubleClickReturnValue(true, (double) s.getParameterRange(id).convertFrom0to1(p->getDefaultValue()));
}
void Knob::resized() { slider.setBounds(getLocalBounds().withTrimmedBottom(18)); }
void Knob::paint(juce::Graphics& g) { g.setColour(textC); g.setFont(juce::FontOptions(11.5f, juce::Font::bold)); g.drawFittedText(label, getLocalBounds().removeFromBottom(16), juce::Justification::centred, 1, .7f); }

Switch::Switch(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& l) : label(l) {
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(s.getParameter(id))) box.addItemList(p->choices, 1);
    addAndMakeVisible(box); att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(s, id, box);
}
void Switch::resized() { box.setBounds(getLocalBounds().withTrimmedTop(15)); }
void Switch::paint(juce::Graphics& g) { g.setColour(col::dim); g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.drawText(label, getLocalBounds().removeFromTop(15), juce::Justification::centredLeft); }

Stomp::Stomp(juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& l) {
    setButtonText(l); setClickingTogglesState(true); att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(s, id, *this);
}

void Panel::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(.5f);
    if (kind == 1) g.setGradientFill(juce::ColourGradient(col::ds1, r.getX(), r.getY(), col::ds2, r.getRight(), r.getBottom(), false));
    else if (kind == 2) g.setGradientFill(juce::ColourGradient(col::dl1, r.getX(), r.getY(), col::dl2, r.getRight(), r.getBottom(), false));
    else g.setGradientFill(juce::ColourGradient(col::plate, r.getX(), r.getY(), col::plate2, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, kind ? 14.f : 6.f);
    if (kind == 0) { juce::Random rr(7); g.setColour(juce::Colours::white.withAlpha(.018f)); // grafito cepillado
        for (int i = 0; i < 140; ++i) { const float yy = r.getY() + rr.nextFloat() * r.getHeight(); g.drawHorizontalLine((int) yy, r.getX() + 4, r.getRight() - 4); } }
    g.setColour(juce::Colours::black.withAlpha(.7f)); g.drawRoundedRectangle(r, kind ? 14.f : 6.f, 1.2f);
    g.setColour(juce::Colours::white.withAlpha(.12f)); g.drawHorizontalLine((int) r.getY() + 1, r.getX() + 8, r.getRight() - 8);
    g.setColour(kind == 1 ? juce::Colour(0xff201703) : col::cream); g.setFont(juce::FontOptions(13.f, juce::Font::bold));
    g.drawText(title, r.reduced(14.f, 6.f).removeFromTop(18.f), juce::Justification::centredLeft);
}

void Vfd::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(col::vfd); g.fillRoundedRectangle(r, 5.f); g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 5.f, 1.5f);
    const auto mono = juce::Font::getDefaultMonospacedFontName();
    g.setColour(col::amber); g.setFont(juce::FontOptions(mono, 26.f, juce::Font::bold));
    g.drawText(juce::String(proc.engine.bpmNow.load(), 1), r.withWidth(110).reduced(8, 2), juce::Justification::centredRight);
    g.setFont(juce::FontOptions(mono, 26.f, juce::Font::bold));
    const int pd = proc.engine.pending.load();
    g.drawText(juce::String::charToString((juce::juce_wchar) ('A' + proc.engine.slot.load())) + (pd >= 0 ? juce::String::fromUTF8("›") + juce::String::charToString((juce::juce_wchar) ('A' + pd)) : ""),
               r.withTrimmedLeft(116).withWidth(70), juce::Justification::centred);
    g.setFont(juce::FontOptions(mono, 12.f, juce::Font::plain)); g.setColour(col::amber.withAlpha(.75f));
    const int mode = (int) proc.apvts.getRawParameterValue("sync")->load(); const bool sqr = proc.apvts.getRawParameterValue("wave")->load() > .5f;
    juce::String st = proc.isRunning() ? "RUN" : "STOP"; if (mode == 1) st << " HOST"; else if (mode == 2) st << " MIDI-IN"; st << (sqr ? " SQR" : " SAW");
    g.drawText("BPM", r.withWidth(110).reduced(8, 2), juce::Justification::topLeft);
    g.drawText("PAT", r.withTrimmedLeft(116).withWidth(70).reduced(4, 2), juce::Justification::topLeft);
    g.drawText(st, r.withTrimmedLeft(190).reduced(6, 4), juce::Justification::centredLeft);
}

void Scope::pull() {
    auto& f = proc.engine.scopeFifo; int s1, z1, s2, z2; f.prepareToRead(f.getNumReady(), s1, z1, s2, z2);
    auto put = [this](float x) { buf[(size_t) w] = x; w = (w + 1) % (int) buf.size(); };
    for (int i = 0; i < z1; ++i) put(proc.engine.scopeBuf[(size_t) (s1 + i)]); for (int i = 0; i < z2; ++i) put(proc.engine.scopeBuf[(size_t) (s2 + i)]);
    f.finishedRead(z1 + z2); repaint();
}
void Scope::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat(); g.setColour(col::vfd); g.fillRoundedRectangle(r, 5.f);
    juce::Path p; const int n = (int) buf.size();
    for (int i = 0; i < n; ++i) { const float x = r.getX() + r.getWidth() * (float) i / (float) (n - 1), yv = r.getCentreY() - juce::jlimit(-1.f, 1.f, buf[(size_t) ((w + i) % n)]) * r.getHeight() * .45f;
        if (i == 0) p.startNewSubPath(x, yv); else p.lineTo(x, yv); }
    g.setColour(col::amber); g.strokePath(p, juce::PathStrokeType(1.4f));
    g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 5.f, 1.5f);
}

// ---------------- rejilla de notas
static const char* NN[13] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C'" };
static const char* FL[5] = { "OCT ARRIBA", "OCT ABAJO", "ACENTO", "SLIDE", "LIGADA" };

void Roll::paint(juce::Graphics& g) {
    const float rh = (float) getHeight() / ROWS, cw = (float) (getWidth() - LABEL_W) / 16.f;
    const int L = proc.engine.pats[proc.engine.slot.load()].len.load(), now = proc.engine.uiStep.load();
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 13.f, juce::Font::bold));
    for (int c = 0; c < 16; ++c) { // cabecera: número de paso
        auto r = juce::Rectangle<float>((float) LABEL_W + (float) c * cw, 0, cw, rh).reduced(1.5f);
        g.setColour(c == sel ? col::amber : (c < L ? juce::Colour(0xff3a3835) : juce::Colour(0xff222120))); g.fillRoundedRectangle(r, 3.f);
        g.setColour(c == sel ? juce::Colours::black : col::cream); g.drawText(juce::String(c + 1), r, juce::Justification::centred);
    }
    for (int row = 1; row < ROWS; ++row) {
        const int ri = row - 1; const bool flag = ri >= 13;
        g.setColour(flag ? col::amber : (ri == 12 || ri == 0 ? col::cream : col::dim));
        g.setFont(juce::FontOptions(flag ? 10.5f : 12.f, juce::Font::bold));
        g.drawText(flag ? FL[ri - 13] : NN[12 - ri], juce::Rectangle<float>(0, (float) row * rh, (float) LABEL_W - 6, rh), juce::Justification::centredRight);
        for (int c = 0; c < 16; ++c) {
            auto r = juce::Rectangle<float>((float) LABEL_W + (float) c * cw, (float) row * rh + (flag && ri == 13 ? 4.f : 0.f), cw, rh - (flag && ri == 13 ? 4.f : 0.f)).reduced(1.5f);
            const Step s = proc.getStep(c); bool on = false; bool tie = false;
            if (!flag) on = s.t == acida::NOTE && s.n == 12 - ri;
            else if (ri == 13) on = s.t != acida::REST && s.u; else if (ri == 14) on = s.t != acida::REST && s.d;
            else if (ri == 15) on = s.t != acida::REST && s.a; else if (ri == 16) on = s.t != acida::REST && s.s; else on = s.t == acida::TIE;
            if (!flag && s.t == acida::TIE) { int k = c; while (k > 0 && proc.getStep(k).t == acida::TIE) --k; const Step b = proc.getStep(k); tie = b.t == acida::NOTE && b.n == 12 - ri; }
            const bool black = !flag && juce::String(NN[12 - ri]).containsChar('#');
            juce::Colour base = flag ? juce::Colour(0xff30343a) : (black ? juce::Colour(0xff2c2f31) : ((c / 4) % 2 ? juce::Colour(0xff45494c) : juce::Colour(0xff383b3e)));
            g.setColour(base); g.fillRoundedRectangle(r, 3.f);
            if (on) { g.setColour(flag ? col::amber : col::orange); g.fillRoundedRectangle(r, 3.f); }
            else if (tie) { g.setColour(juce::Colour(0xffb5541c)); g.fillRoundedRectangle(r, 3.f); }
            if (c == now) { g.setColour(col::cream); g.drawRoundedRectangle(r, 3.f, 1.6f); }
            if (c >= L) { g.setColour(juce::Colours::black.withAlpha(.65f)); g.fillRoundedRectangle(r, 3.f); }
        }
    }
}

void Roll::mouseDown(const juce::MouseEvent& e) {
    const float rh = (float) getHeight() / ROWS, cw = (float) (getWidth() - LABEL_W) / 16.f;
    const int c = (int) (((float) e.x - (float) LABEL_W) / cw), row = (int) ((float) e.y / rh);
    if (c < 0 || c > 15 || row < 0 || row >= ROWS) return;
    sel = c; if (row == 0) { repaint(); return; }
    proc.snapshot(); Step s = proc.getStep(c); const int ri = row - 1;
    if (ri < 13) { const int n = 12 - ri; if (s.t == acida::NOTE && s.n == n) s.t = acida::REST; else { s.t = acida::NOTE; s.n = n; proc.preview(n, s.u, s.d); } }
    else if (ri == 13) { s.u = !s.u; if (s.u) s.d = false; }
    else if (ri == 14) { s.d = !s.d; if (s.d) s.u = false; }
    else if (ri == 15) s.a = !s.a; else if (ri == 16) s.s = !s.s;
    else s.t = s.t == acida::TIE ? acida::REST : acida::TIE;
    if (ri >= 13 && ri <= 16 && s.t == acida::REST) { s.t = acida::NOTE; }
    proc.setStep(c, s); if (onEdit) onEdit(); repaint();
}

// ---------------- editor
AcidaEditor::AcidaEditor(AcidaProcessor& p) : AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&look); addAndMakeVisible(content);
    auto P = [this](const char* key, const char* t, int k) { auto* x = panels.add(new Panel(juce::String::fromUTF8(t), k)); content.addAndMakeVisible(x); C[key] = x; };
    P("vco", "VCO · VCF · VCA", 0); P("ds", "DISTORSIÓN", 1); P("dl", "DELAY", 2); P("seq", "SECUENCIADOR Y GENERADOR", 0); P("roll", "REJILLA DE NOTAS", 0);
    auto K = [this](const char* id, const char* l, juce::Colour c = col::cream) { auto* k = knobs.add(new Knob(proc.apvts, id, juce::String::fromUTF8(l), c)); content.addAndMakeVisible(k); C[id] = k; };
    for (auto [id, l] : std::vector<std::pair<const char*, const char*>> { { "tune", "TUNING" }, { "cut", "CUT OFF" }, { "res", "RESONANCE" }, { "env", "ENV MOD" }, { "dec", "DECAY" }, { "acc", "ACCENT" }, { "vol", "VOLUME" },
            { "bpm", "TEMPO" }, { "swing", "SWING" }, { "dens", "DENSIDAD" }, { "chaos", "CAOS" }, { "evo", "EVOLUCIÓN" }, { "inGain", "ENTRADA" } }) K(id, l);
    for (auto [id, l] : std::vector<std::pair<const char*, const char*>> { { "drive", "DRIVE" }, { "tone", "TONO" }, { "dlev", "NIVEL" } }) K(id, l, juce::Colour(0xff201703));
    for (auto [id, l] : std::vector<std::pair<const char*, const char*>> { { "etime", "TIEMPO" }, { "efb", "REPET." }, { "emix", "MEZCLA" } }) K(id, l);
    auto S = [this](const char* id, const char* l) { auto* s = switches.add(new Switch(proc.apvts, id, juce::String::fromUTF8(l))); content.addAndMakeVisible(s); C[id] = s; };
    S("wave", "ONDA"); S("scale", "ESCALA"); S("transpose", "TRANSP."); S("sync", "RELOJ"); S("midiMode", "NOTAS MIDI");
    auto T = [this](const char* id, const char* l, juce::Colour c) { auto* s = stomps.add(new Stomp(proc.apvts, id, juce::String::fromUTF8(l))); s->setColour(juce::ToggleButton::textColourId, c); content.addAndMakeVisible(s); C[id] = s; };
    T("dOn", "ON/OFF", juce::Colour(0xff201703)); T("eOn", "ON/OFF", col::cream); T("run", "RUN/STOP", col::cream);
    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem(proc.getProgramName(i), i + 1);
    presetBox.setSelectedItemIndex(proc.currentPreset, juce::dontSendNotification);
    presetBox.onChange = [this] { const int i = presetBox.getSelectedItemIndex(); if (i >= 0 && i != proc.currentPreset) proc.loadPreset(i); };
    prevB.onClick = [this] { const int n = proc.getNumPrograms(); proc.loadPreset((proc.currentPreset + n - 1) % n); };
    nextB.onClick = [this] { proc.loadPreset((proc.currentPreset + 1) % proc.getNumPrograms()); };
    randB.onClick = [this] { proc.randomPattern(); }; mutB.onClick = [this] { proc.mutatePattern(); };
    clrB.onClick = [this] { proc.clearPattern(); }; undoB.onClick = [this] { proc.undo(); };
    for (int i = 1; i <= 16; ++i) lenBox.addItem(juce::String(i), i);
    lenBox.onChange = [this] { proc.snapshot(); proc.engine.pats[proc.engine.slot.load()].len = lenBox.getSelectedId(); };
    for (int i = 0; i < 8; ++i) { auto* b = slotB.add(new juce::TextButton(juce::String::charToString((juce::juce_wchar) ('A' + i))));
        b->onClick = [this, i] { proc.selectSlot(i); }; content.addAndMakeVisible(b); b->setWantsKeyboardFocus(false); }
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &prevB, &nextB, &randB, &mutB, &clrB, &undoB, &lenBox, &vfd, &scope, &roll }) content.addAndMakeVisible(c);
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &prevB, &nextB, &randB, &mutB, &clrB, &undoB, &lenBox }) c->setWantsKeyboardFocus(false);
    for (auto* s : switches) s->box.setWantsKeyboardFocus(false);
    for (auto* s : stomps) s->setWantsKeyboardFocus(false);
    lenLbl.setText("PASOS", juce::dontSendNotification); lenLbl.setFont(juce::FontOptions(11.f, juce::Font::bold)); lenLbl.setColour(juce::Label::textColourId, col::dim);
    lenLbl.setBorderSize({}); content.addAndMakeVisible(lenLbl);
    clkB.setClickingTogglesState(true); clkB.setTooltip("Enviar reloj MIDI (Start/Stop y pulsos) por la salida MIDI");
    clkAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, "clockOut", clkB);
    content.addAndMakeVisible(clkB); clkB.setWantsKeyboardFocus(false);
    refreshLen();
    setWantsKeyboardFocus(true);
    setResizable(true, true); setResizeLimits(W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio((double) W / (double) H);
    setSize(W, H); startTimerHz(30);
    juce::MessageManager::callAsync([sp = juce::Component::SafePointer<AcidaEditor>(this)] { if (sp) sp->grabKeyboardFocus(); });
}
AcidaEditor::~AcidaEditor() { stopTimer(); setLookAndFeel(nullptr); }

void AcidaEditor::refreshLen() { lenBox.setSelectedId(proc.engine.pats[proc.engine.slot.load()].len.load(), juce::dontSendNotification); }

void AcidaEditor::timerCallback() {
    scope.pull(); vfd.repaint(); roll.repaint();
    if (proc.presetChanged.exchange(false)) presetBox.setSelectedItemIndex(proc.currentPreset, juce::dontSendNotification);
    if (proc.engine.patChanged.exchange(false)) refreshLen();
    const int s = proc.engine.slot.load(), pd = proc.engine.pending.load();
    for (int i = 0; i < 8; ++i) slotB[i]->setToggleState(i == s || i == pd, juce::dontSendNotification);
}

void AcidaEditor::writeNote(int n) {
    proc.snapshot(); Step s = proc.getStep(roll.sel); s.t = acida::NOTE; s.n = n; proc.setStep(roll.sel, s); proc.preview(n, s.u, s.d);
    roll.sel = (roll.sel + 1) % juce::jmax(1, proc.engine.pats[proc.engine.slot.load()].len.load()); roll.repaint();
}

bool AcidaEditor::keyPressed(const juce::KeyPress& k) {
    static const juce::String keys = "awsedftgyhujk";
    const int code = k.getKeyCode();
    if (code == juce::KeyPress::spaceKey) { if (auto* p = proc.apvts.getParameter("run")) p->setValueNotifyingHost(p->getValue() > .5f ? 0.f : 1.f); return true; }
    if (code == juce::KeyPress::leftKey) { roll.sel = (roll.sel + 15) % 16; return true; }
    if (code == juce::KeyPress::rightKey) { roll.sel = (roll.sel + 1) % 16; return true; }
    const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase(k.getTextCharacter());
    const int ni = keys.indexOfChar(ch); if (ni >= 0) { writeNote(ni); return true; }
    Step s = proc.getStep(roll.sel); bool handled = true;
    switch (ch) {
        case 'z': s.d = !s.d; if (s.d) s.u = false; break;
        case 'x': s.u = !s.u; if (s.u) s.d = false; break;
        case 'c': s.a = !s.a; break;
        case 'v': s.s = !s.s; break;
        case 'b': s.t = acida::TIE; break;
        case 'n': s.t = acida::REST; break;
        default: handled = false;
    }
    if (handled) { proc.snapshot(); proc.setStep(roll.sel, s); if (ch == 'b' || ch == 'n') roll.sel = (roll.sel + 1) % 16; roll.repaint(); }
    return handled;
}

void AcidaEditor::paint(juce::Graphics& g) {
    g.fillAll(col::bg);
    g.addTransform(juce::AffineTransform::scale((float) getWidth() / (float) W));
    g.setColour(col::cream); g.setFont(juce::FontOptions(32.f, juce::Font::bold));
    g.drawText(juce::String::fromUTF8("ÁCIDA"), 20, 6, 140, 40, juce::Justification::centredLeft);
    g.setColour(col::orange); g.drawText("BL-1", 142, 6, 100, 40, juce::Justification::centredLeft);
    g.setColour(col::dim); g.setFont(juce::FontOptions(11.f));
    g.drawText(juce::String::fromUTF8("BASS LINE  ·  SECUENCIADOR DE 16 PASOS"), 22, 44, 320, 16, juce::Justification::centredLeft);
    g.drawText("PRESET", 330, 4, 80, 14, juce::Justification::centredLeft);
    // ranuras y tornillos
    g.setColour(juce::Colour(0xff3a3632));
    for (auto pt : { juce::Point<float>(8, 8), juce::Point<float>((float) W - 8, 8), juce::Point<float>(8, (float) H - 8), juce::Point<float>((float) W - 8, (float) H - 8) })
        g.fillEllipse(pt.x - 4, pt.y - 4, 8, 8);
    g.setColour(col::dim); g.setFont(juce::FontOptions(11.f));
    g.drawText(juce::String::fromUTF8("Teclado: A W S E D F T G Y H U J K = notas · Z/X octava · C acento · V slide · B ligada · N silencio · ← → paso · espacio RUN"),
               20, 784, 1100, 14, juce::Justification::centredLeft);
}

void AcidaEditor::resized() {
    content.setBounds(0, 0, W, H); content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W));
    auto at = [this](const char* id, int x, int y, int w, int h) { if (auto* c = C[id]) c->setBounds(x, y, w, h); };
    presetBox.setBounds(330, 20, 300, 30); prevB.setBounds(636, 20, 30, 30); nextB.setBounds(670, 20, 30, 30);
    vfd.setBounds(712, 10, 300, 52); scope.setBounds(1020, 10, 170, 52);
    // fila 1
    at("vco", 10, 74, 712, 210); at("wave", 26, 150, 112, 44);
    int x = 146; for (auto id : { "tune", "cut", "res", "env", "dec", "acc" }) { at(id, x, 126, 74, 96); x += 76; }
    at("vol", 604, 116, 108, 124);
    at("ds", 732, 74, 224, 210); x = 742; for (auto id : { "drive", "tone", "dlev" }) { at(id, x, 104, 68, 90); x += 68; } at("dOn", 742, 200, 150, 76);
    at("dl", 966, 74, 224, 210); x = 976; for (auto id : { "etime", "efb", "emix" }) { at(id, x, 104, 68, 90); x += 68; } at("eOn", 976, 200, 150, 76);
    // fila 2
    at("seq", 10, 292, 1180, 122); x = 20; for (auto id : { "bpm", "swing", "dens", "chaos", "evo", "inGain" }) { at(id, x, 318, 66, 88); x += 66; }
    at("scale", 424, 316, 160, 42); at("transpose", 424, 362, 76, 42); at("sync", 592, 316, 110, 42); at("midiMode", 592, 362, 110, 42);
    lenLbl.setBounds(712, 316, 64, 15); lenBox.setBounds(712, 331, 64, 27); clkB.setBounds(712, 368, 64, 34);
    at("run", 786, 312, 110, 96);
    randB.setBounds(904, 318, 136, 34); mutB.setBounds(904, 360, 136, 34); clrB.setBounds(1046, 318, 136, 34); undoB.setBounds(1046, 360, 136, 34);
    // fila 3
    at("roll", 10, 422, 1180, 358);
    for (int i = 0; i < 8; ++i) slotB[i]->setBounds(860 + i * 40, 428, 36, 24);
    roll.setBounds(20, 456, 1160, 318);
}
