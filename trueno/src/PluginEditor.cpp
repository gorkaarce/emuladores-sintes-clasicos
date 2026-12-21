#include "PluginEditor.h"
using namespace trn;
using namespace tui;
static juce::String U(const char* s) { return juce::String::fromUTF8(s); }

namespace col {
static const juce::Colour panel(0xffcdd0d2), panelHi(0xffe6e8e9), panelLo(0xffaeb2b5), ink(0xff17181a), inkSoft(0xff4b4e52), red(0xffd9381c),
                          led(0xffff2f14), ledOff(0xff5a2418), lock(0xff2a74d6), keyTop(0xff3c3f42), keyBot(0xff1d1e20), glass(0xff140e0c), amber(0xffffa23a);
}
static const char* const TNAME[NT] = { "VOZ 1", "VOZ 2", "VOZ 3", "VOZ 4", "MUESTRA" };
static const char* const ALG[NT][3] = { { "FOLD DRUM", "WAVETABLE DRUM", "SIMPLE DRUM" }, { "FOLD DRUM", "WAVETABLE DRUM", "COMPLEX DRUM" },
                                        { "RESONANT DRUMS", "SLAP", "KARPLUS" }, { "NOISE", "ACOUSTIC HATS", "NOISE / TONE" }, { "TROZO FIJO", "TROZO = PASO", "TROZO AL AZAR" } };
static const char* const MOD[NT][3][3] = {
    { { "sin transitorio", "transitorio de ruido", "transitorio de pulso" }, { "tabla 1 · seno-sierra", "tabla 2 · formantes", "tabla 3 · digital" }, { "onda 1 · seno", "onda 2 · triángulo", "onda 3 · cuadrada suave" } },
    { { "sin transitorio", "transitorio de ruido", "transitorio de pulso" }, { "tabla 1 · seno-sierra", "tabla 2 · formantes", "tabla 3 · digital" }, { "onda 1 · seno", "onda 2 · triángulo", "onda 3 · cuadrada suave" } },
    { { "bombo resonante", "caja resonante", "ruido / tono" }, { "slap seco", "slap con reverb", "filo" }, { "púa", "mazo", "metal" } },
    { { "ruido blanco", "ruido metálico", "pila de pulsos" }, { "charles cerrado", "charles abierto", "ride" }, { "seno + ruido", "cuadrada + ruido de banda", "FM + metal" } },
    { { "adelante", "hacia atrás", "en bucle" }, { "adelante", "hacia atrás", "en bucle" }, { "adelante", "hacia atrás", "en bucle" } } };
static const char* const P1N[NT][3] = { { "FOLD", "SURF", "P.DECAY" }, { "FOLD", "SURF", "MOD FREQ" }, { "TONE/NOISE", "SPACE", "BRIGHT" }, { "ENV AMT", "S.RATE", "ENV AMT" }, { "START", "START", "START" } };
static const char* const P2N[NT][3] = { { "PITCH ENV", "PITCH ENV", "PITCH ENV" }, { "PITCH ENV", "PITCH ENV", "PITCH ENV" }, { "N.DECAY", "CRUNCH", "TWANG" }, { "ATTACK", "ATTACK", "NOISE/TONE" }, { "SLICE", "SLICE OFS", "—" } };

// ---------------- look
tui::Look::Look() {
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1c1d1f)); setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe8e8e8));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, col::red); setColour(juce::ComboBox::textColourId, col::amber);
    setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xff1c1d1f)); setColour(juce::TooltipWindow::textColourId, juce::Colours::white);
}

void tui::Look::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    const bool locked = (bool) s.getProperties()["locked"];
    const float r = juce::jmin(w, h) * .5f - 7.f; const juce::Point<float> c(x + w * .5f, y + h * .5f);
    // escala serigrafiada
    g.setColour(col::ink.withAlpha(.8f));
    for (int i = 0; i <= 10; ++i) { const float a = a0 + (a1 - a0) * (float) i / 10.f; const float r1 = r + 3.f, r2 = r + (i % 5 == 0 ? 7.f : 5.f);
        g.drawLine(c.x + r1 * std::sin(a), c.y - r1 * std::cos(a), c.x + r2 * std::sin(a), c.y - r2 * std::cos(a), i % 5 == 0 ? 1.5f : 1.f); }
    // sombra
    g.setColour(juce::Colours::black.withAlpha(.35f)); g.fillEllipse(c.x - r + 2.f, c.y - r + 3.5f, r * 2.f, r * 2.f);
    // faldón moleteado
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2b2c2e), c.x, c.y - r, juce::Colour(0xff0b0b0c), c.x, c.y + r, false));
    g.fillEllipse(c.x - r, c.y - r, r * 2.f, r * 2.f);
    g.setColour(juce::Colour(0xff3a3c3f).withAlpha(.6f));
    for (int i = 0; i < 40; ++i) { const float a = (float) i / 40.f * TWO_PI; g.drawLine(c.x + r * .8f * std::sin(a), c.y - r * .8f * std::cos(a), c.x + r * .98f * std::sin(a), c.y - r * .98f * std::cos(a), 1.f); }
    // tapa
    const float rc = r * .74f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4a4c50), c.x - rc * .6f, c.y - rc * .8f, juce::Colour(0xff111214), c.x + rc * .5f, c.y + rc, true));
    g.fillEllipse(c.x - rc, c.y - rc, rc * 2.f, rc * 2.f);
    g.setColour(juce::Colours::white.withAlpha(.08f)); g.drawEllipse(c.x - rc + 1, c.y - rc + 1, rc * 2.f - 2, rc * 2.f - 2, 1.2f);
    // indicador
    const float ang = a0 + pos * (a1 - a0);
    g.setColour(locked ? juce::Colour(0xff7fb4ff) : juce::Colour(0xfff2f2f2));
    juce::Path p; p.addRoundedRectangle(-1.6f, -r * .96f, 3.2f, r * .62f, 1.5f);
    g.fillPath(p, juce::AffineTransform::rotation(ang).translated(c));
    if (locked) { g.setColour(col::lock); g.drawEllipse(c.x - r - 2.f, c.y - r - 2.f, r * 2.f + 4.f, r * 2.f + 4.f, 2.f); }
}

void tui::Look::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(1.f);
    g.setColour(juce::Colours::black.withAlpha(.35f)); g.fillRoundedRectangle(r.translated(0, 1.5f), 4.f);
    g.setGradientFill(juce::ColourGradient(down ? col::keyBot : col::keyTop.brighter(over ? .12f : 0.f), r.getX(), r.getY(), col::keyBot, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 4.f);
    g.setColour(juce::Colours::white.withAlpha(.08f)); g.drawRoundedRectangle(r.reduced(.5f), 4.f, 1.f);
    if (b.getClickingTogglesState() || b.getProperties().contains("led")) {
        const bool on = b.getToggleState(); const juce::Colour lc = b.getProperties().contains("ledc") ? juce::Colour((juce::uint32) (juce::int64) b.getProperties()["ledc"]) : col::led;
        const juce::Rectangle<float> l(r.getRight() - 10.f, r.getY() + 4.f, 6.f, 6.f);
        if (on) { g.setColour(lc.withAlpha(.35f)); g.fillEllipse(l.expanded(3.f)); }
        g.setColour(on ? lc : lc.darker(2.2f).withAlpha(.8f)); g.fillEllipse(l);
    }
}
void tui::Look::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool) {
    g.setFont(getTextButtonFont(b, b.getHeight())); g.setColour(juce::Colour(0xffe9e9e9).withAlpha(b.isEnabled() ? 1.f : .4f));
    auto r = b.getLocalBounds().reduced(4, 2); if (b.getClickingTogglesState() || b.getProperties().contains("led")) r.removeFromRight(6);
    g.drawFittedText(b.getButtonText(), r, juce::Justification::centred, 1, .7f);
}
void tui::Look::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) {
    const juce::Rectangle<float> r(0, 0, (float) w, (float) h);
    g.setColour(col::glass); g.fillRoundedRectangle(r, 3.f);
    g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 3.f, 1.f);
    juce::Path t; t.addTriangle((float) w - 13.f, h * .42f, (float) w - 5.f, h * .42f, (float) w - 9.f, h * .62f); g.setColour(col::amber.withAlpha(.8f)); g.fillPath(t);
}
void tui::Look::positionComboBoxText(juce::ComboBox& b, juce::Label& l) { l.setBounds(4, 0, b.getWidth() - 18, b.getHeight()); l.setFont(getComboBoxFont(b)); }

// ---------------- mando
tui::Knob::Knob(TruenoEditor& e, const juce::String& i, const juce::String& l, int t, int kk, bool b) : ed(e), id(i), label(l), track(t), k(kk), big(b) {
    prm = ed.proc.apvts.getParameter(id);
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(0, 1, 0); s.setMouseDragSensitivity(big ? 260 : 200); s.setVelocityBasedMode(false);
    s.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    s.onDragStart = [this] { if (prm && !(track >= 0 && ed.lockFor(track) >= 0)) prm->beginChangeGesture(); else if (track >= 0) ed.proc.snapshot(); };
    s.onDragEnd = [this] { if (prm && !(track >= 0 && ed.lockFor(track) >= 0)) prm->endChangeGesture(); };
    s.onValueChange = [this] {
        const float v = (float) s.getValue();
        if (track >= 0 && ed.lockFor(track) >= 0) { const int st = ed.lockFor(track); ed.proc.kit.lk[track][st][k] = v; if (!ed.proc.kit.st[track][st]) ed.proc.kit.st[track][st] = 1; }
        else if (prm) prm->setValueNotifyingHost(prm->convertTo0to1(prm->convertFrom0to1(v)));
        repaint(); };
    s.onDbl = [this] {
        if (track >= 0 && ed.lockFor(track) >= 0) { ed.proc.kit.lk[track][ed.lockFor(track)][k] = std::numeric_limits<float>::quiet_NaN(); refresh(); return; }
        if (prm) { prm->beginChangeGesture(); prm->setValueNotifyingHost(prm->getDefaultValue()); prm->endChangeGesture(); refresh(); } };
    addAndMakeVisible(s);
}
void tui::Knob::resized() { auto r = getLocalBounds(); r.removeFromTop(big ? 16 : 14); r.removeFromBottom(big ? 16 : 13); s.setBounds(r.withSizeKeepingCentre(juce::jmin(r.getWidth(), r.getHeight()) + 14, juce::jmin(r.getWidth(), r.getHeight()) + 14).constrainedWithin(getLocalBounds())); }
void tui::Knob::refresh() {
    float v = prm ? prm->getValue() : 0.f; bool lk = false;
    if (track >= 0) { const int st = ed.lockFor(track); if (st >= 0) { const float l = ed.proc.kit.lk[track][st][k]; if (!isNone(l)) { v = l; lk = true; } } }
    if (!s.isMouseButtonDown()) s.setValue(v, juce::dontSendNotification);
    if (lk != locked) { locked = lk; s.getProperties().set("locked", lk); s.repaint(); repaint(); }
    const juce::String l = track >= 0 && k >= 0 ? ed.knobLabel(track, k) + ed.valueText(track, k, v) : juce::String(v);
    if (l != shown) { shown = l; repaint(); }
}
void tui::Knob::paint(juce::Graphics& g) {
    const juce::String l = track >= 0 && k >= 0 ? ed.knobLabel(track, k) : label;
    g.setColour(col::ink); g.setFont(juce::FontOptions(big ? 12.5f : 10.5f, juce::Font::bold).withKerningFactor(.06f));
    g.drawFittedText(l, getLocalBounds().removeFromTop(big ? 16 : 14), juce::Justification::centred, 1, .7f);
    const float v = (float) s.getValue();
    juce::String txt = track >= 0 ? ed.valueText(track, k, v) : (prm ? prm->getText(prm->convertTo0to1(prm->convertFrom0to1(v)), 0) : juce::String());
    if (locked) txt = "LOCK " + txt;
    g.setColour(locked ? col::lock : col::inkSoft); g.setFont(juce::FontOptions(big ? 11.5f : 9.5f));
    g.drawFittedText(txt, getLocalBounds().removeFromBottom(big ? 16 : 13), juce::Justification::centred, 1, .7f);
}

// ---------------- conmutador
tui::Switch3::Switch3(juce::AudioProcessorValueTreeState& st, const juce::String& id, const juce::String& t, juce::StringArray l) : title(t), labels(std::move(l)) {
    if (auto* p = st.getParameter(id)) { att = std::make_unique<juce::ParameterAttachment>(*p, [this](float v) { idx = juce::jlimit(0, 2, juce::roundToInt(v)); repaint(); }); att->sendInitialUpdate(); }
}
void tui::Switch3::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(col::ink); g.setFont(juce::FontOptions(10.5f, juce::Font::bold).withKerningFactor(.08f)); g.drawText(title, r.removeFromTop(14), juce::Justification::centredLeft);
    auto body = r.removeFromLeft(24.f); auto lab = r;
    // placa y ranura
    const auto slot = body.withSizeKeepingCentre(12.f, body.getHeight() - 8.f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe8e9ea), slot.getX() - 6, slot.getY(), juce::Colour(0xff8d9195), slot.getRight() + 6, slot.getBottom(), false));
    g.fillRoundedRectangle(slot.expanded(5.f, 3.f), 3.f);
    g.setColour(juce::Colour(0xff111111)); g.fillRoundedRectangle(slot, 5.f);
    // palanca cromada
    const float ys[3] = { slot.getBottom() - 6.f, slot.getCentreY(), slot.getY() + 6.f }; const float yy = ys[idx], cx = slot.getCentreX();
    const float tipY = idx == 1 ? yy : (idx == 2 ? yy - 4.f : yy + 4.f);
    g.setColour(juce::Colour(0xff9ea3a8)); g.drawLine(cx, slot.getCentreY(), cx, tipY, 4.f);
    g.setGradientFill(juce::ColourGradient(juce::Colours::white, cx - 4, tipY - 5, juce::Colour(0xff6c7176), cx + 4, tipY + 5, true));
    g.fillEllipse(cx - 6.f, tipY - 6.f, 12.f, 12.f); g.setColour(juce::Colour(0xff33373b)); g.drawEllipse(cx - 6.f, tipY - 6.f, 12.f, 12.f, .8f);
    g.setFont(juce::FontOptions(10.f, juce::Font::bold));
    for (int i = 0; i < 3; ++i) { g.setColour(i == idx ? col::red : col::ink); g.drawText(labels[i], juce::Rectangle<float>(lab.getX() + 2.f, ys[i] - 7.f, lab.getWidth(), 14.f), juce::Justification::centredLeft); }
}
void tui::Switch3::mouseDown(const juce::MouseEvent& e) {
    if (!att) return; const float y = (float) e.y - 14.f, h = (float) getHeight() - 14.f;
    const int v = y < h / 3.f ? 2 : (y < h * 2.f / 3.f ? 1 : 0); att->setValueAsCompleteGesture((float) v);
}

// ---------------- pantalla de 7 segmentos
static void seg7(juce::Graphics& g, int d, float x, float y, float w, float h, juce::Colour on) {
    static const uint8_t M[11] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f, 0x40 };
    const uint8_t m = d < 0 ? 0 : M[juce::jlimit(0, 10, d)]; const float t = w * .17f;
    const juce::Rectangle<float> S[7] = { { x + t, y, w - 2 * t, t }, { x + w - t, y + t * .6f, t, h / 2 - t }, { x + w - t, y + h / 2 + t * .4f, t, h / 2 - t }, { x + t, y + h - t, w - 2 * t, t },
                                          { x, y + h / 2 + t * .4f, t, h / 2 - t }, { x, y + t * .6f, t, h / 2 - t }, { x + t, y + h / 2 - t / 2, w - 2 * t, t } };
    for (int i = 0; i < 7; ++i) { const bool o = (m >> i) & 1; if (o) { g.setColour(on.withAlpha(.25f)); g.fillRoundedRectangle(S[i].expanded(1.5f), 2.f); }
        g.setColour(o ? on : on.withAlpha(.07f)); g.fillRoundedRectangle(S[i], t * .4f); }
}
void tui::Display::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0a0807)); g.fillRoundedRectangle(r, 5.f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff241612), r.getX(), r.getY(), juce::Colour(0xff0e0908), r.getX(), r.getBottom(), false)); g.fillRoundedRectangle(r.reduced(3.f), 4.f);
    const int bpm = juce::roundToInt(ed.proc.engine.bpmNow.load());
    const float dw = 26.f, dh = 46.f, x0 = r.getX() + 12.f, y0 = r.getY() + 12.f;
    int dg[3] = { bpm / 100 % 10, bpm / 10 % 10, bpm % 10 }; if (bpm < 100) dg[0] = -1;
    juce::Graphics::ScopedSaveState ss(g); g.addTransform(juce::AffineTransform::shear(-.08f, 0).translated(4.f, 0));
    for (int i = 0; i < 3; ++i) seg7(g, dg[i], x0 + (float) i * (dw + 8.f), y0, dw, dh, col::led);
    g.resetToDefaultState();
    auto t = r.withTrimmedLeft(118.f).reduced(6.f, 8.f);
    g.setColour(col::led.withAlpha(.9f)); g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 13.f, juce::Font::bold));
    const auto& e = ed.proc.engine; const int c = ed.cur;
    juce::String l1 = juce::String(TNAME[c]) + "  PASO " + (e.curIdx[c] >= 0 ? juce::String(e.curIdx[c] + 1) : juce::String("--")) + "/" + juce::String(ed.proc.kit.len[c].load());
    juce::String l2 = juce::Time::getMillisecondCounterHiRes() < ed.proc.statusUntil ? ed.proc.status : (ed.lockStep >= 0 ? "LOCK EN PASO " + juce::String(ed.lockStep + 1) + U(" · mueve un mando") : U("BPM · ") + (e.playingNow ? "PLAY" : "STOP"));
    g.drawFittedText(l1, t.removeFromTop(20).toNearestInt(), juce::Justification::centredLeft, 1, .6f);
    g.setColour(col::amber.withAlpha(.9f)); g.setFont(juce::FontOptions(12.f));
    g.drawFittedText(l2, t.toNearestInt(), juce::Justification::topLeft, 2, .6f);
}
void tui::Meter::paint(juce::Graphics& g) {
    const float v = get ? get() : 0.f; const int n = 10; const float w = (float) getWidth() / n;
    for (int i = 0; i < n; ++i) { const bool on = reverse ? v * n > (float) i : v * n > (float) i;
        const auto r = juce::Rectangle<float>((float) i * w + 1, 1, w - 2, (float) getHeight() - 2);
        g.setColour(on ? (i >= 8 && !reverse ? juce::Colour(0xffffd04a) : c) : c.withAlpha(.12f)); g.fillRoundedRectangle(r, 1.5f); }
}

// ---------------- rejilla del secuenciador
static constexpr float LBLW = 128.f, TAPW = 92.f, ROWH = 42.f;
juce::Rectangle<float> tui::Grid::labelRect(int row) const { return { 0, row * ROWH + 2.f, LBLW, ROWH - 4.f }; }
juce::Rectangle<float> tui::Grid::tapRect(int row) const { return { (float) getWidth() - TAPW, row * ROWH + 2.f, TAPW, ROWH - 4.f }; }
juce::Rectangle<float> tui::Grid::stepRect(int row, int c) const {
    const float x0 = LBLW + 8.f, w = ((float) getWidth() - TAPW - 8.f - x0) / 16.f;
    return { x0 + c * w + (float) (c / 4) * 0.f + 2.f, row * ROWH + 3.f, w - 4.f - ((c % 4 == 3) ? 3.f : 0.f), ROWH - 6.f };
}
void tui::Grid::paint(juce::Graphics& g) {
    auto& k = ed.proc.kit; auto& e = ed.proc.engine; const double now = juce::Time::getMillisecondCounterHiRes();
    for (int t = 0; t < NT; ++t) {
        // placa de nombre
        auto lr = labelRect(t);
        g.setColour(t == ed.cur ? col::ink : col::ink.withAlpha(.0f)); g.fillRoundedRectangle(lr, 4.f);
        g.setColour(col::ink); g.drawRoundedRectangle(lr.reduced(.5f), 4.f, 1.2f);
        g.setColour(t == ed.cur ? col::panelHi : col::ink); g.setFont(juce::FontOptions(20.f, juce::Font::bold));
        g.drawText(juce::String(t + 1), lr.withWidth(30.f), juce::Justification::centred);
        g.setFont(juce::FontOptions(11.f, juce::Font::bold).withKerningFactor(.06f)); g.drawText(TNAME[t], lr.withTrimmedLeft(30.f).withTrimmedRight(26.f), juce::Justification::centredLeft);
        const auto mr = lr.removeFromRight(24.f).reduced(3.f, 9.f);
        g.setColour(k.mute[t] ? col::red : (t == ed.cur ? col::panelHi.withAlpha(.35f) : col::ink.withAlpha(.35f))); g.fillRoundedRectangle(mr, 3.f);
        g.setColour(k.mute[t] ? juce::Colours::white : (t == ed.cur ? col::ink : col::panelHi)); g.setFont(juce::FontOptions(10.f, juce::Font::bold)); g.drawText("M", mr, juce::Justification::centred);
        // pasos
        const int L = k.len[t], ci = e.curIdx[t];
        for (int c = 0; c < 16; ++c) {
            const int i = ed.page * 16 + c; auto r = stepRect(t, c); const bool in = i < L;
            g.setColour(juce::Colours::black.withAlpha(.3f)); g.fillRoundedRectangle(r.translated(0, 1.5f), 4.f);
            g.setGradientFill(juce::ColourGradient(col::keyTop.withAlpha(in ? 1.f : .45f), r.getX(), r.getY(), col::keyBot.withAlpha(in ? 1.f : .45f), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 4.f);
            if (!in) continue;
            const int st = k.st[t][i]; const bool play = i == ci && e.playingNow;
            const auto led = juce::Rectangle<float>(r.getX() + 6.f, r.getY() + 5.f, r.getWidth() - 12.f, 5.f);
            const juce::Colour lc = st == 2 ? juce::Colour(0xffff7a2a) : col::led;
            if (st) { g.setColour(lc.withAlpha(st == 2 ? .5f : .3f)); g.fillRoundedRectangle(led.expanded(3.f, 2.f), 3.f); }
            g.setColour(st ? lc : col::ledOff.withAlpha(.6f)); g.fillRoundedRectangle(led, 2.f);
            if (play) { g.setColour(juce::Colours::white.withAlpha(.85f)); g.drawRoundedRectangle(r.reduced(.5f), 4.f, 2.f); }
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            if (st && k.rat[t][i] > 1) { g.setColour(juce::Colours::white.withAlpha(.85f)); g.drawText("x" + juce::String((int) k.rat[t][i]), r.withTrimmedTop(12.f).withHeight(12.f).withTrimmedLeft(4.f), juce::Justification::centredLeft); }
            if (st && k.cond[t][i] > 0) { g.setColour(col::amber); g.drawText(condText(k.cond[t][i]), r.withTrimmedTop(r.getHeight() - 13.f), juce::Justification::centred); }
            if (k.hasLocks(t, i)) { g.setColour(col::lock.brighter(.3f)); g.fillRoundedRectangle(r.getRight() - 9.f, r.getBottom() - 9.f, 5.f, 5.f, 1.f); }
            if (t == ed.cur && i == ed.lockStep) { g.setColour(col::lock); g.drawRoundedRectangle(r.expanded(1.f), 5.f, 2.5f); }
        }
        // pad de toque
        auto tr = tapRect(t);
        if (e.trigCount[t] != lastTrig[t]) { lastTrig[t] = e.trigCount[t]; flash[t] = now + 90; }
        const bool fl = now < flash[t];
        g.setColour(juce::Colours::black.withAlpha(.3f)); g.fillRoundedRectangle(tr.translated(0, 1.5f), 5.f);
        g.setGradientFill(juce::ColourGradient(fl ? col::red.brighter(.3f) : juce::Colour(0xff8a2c1d), tr.getX(), tr.getY(), fl ? col::red : juce::Colour(0xff4e1810), tr.getX(), tr.getBottom(), false));
        g.fillRoundedRectangle(tr, 5.f);
        g.setColour(juce::Colours::white.withAlpha(.85f)); g.setFont(juce::FontOptions(11.f, juce::Font::bold).withKerningFactor(.1f)); g.drawText("TAP " + juce::String(t + 1), tr, juce::Justification::centred);
    }
}
void tui::Grid::mouseDown(const juce::MouseEvent& e) {
    auto& k = ed.proc.kit; const juce::Point<float> p = e.position; const int t = juce::jlimit(0, NT - 1, (int) (p.y / ROWH));
    paintRow = -1;
    if (labelRect(t).contains(p)) { if (p.x > LBLW - 26.f) { k.mute[t] = !k.mute[t]; } ed.selTrack(t); return; }
    if (tapRect(t).contains(p)) { ed.proc.engine.pushPad(t * 1000 + (e.mods.isShiftDown() ? 100 : 80)); if (t != ed.cur) ed.selTrack(t); return; }
    for (int c = 0; c < 16; ++c) if (stepRect(t, c).expanded(2.f, 3.f).contains(p)) {
        const int i = ed.page * 16 + c; if (i >= k.len[t]) return;
        if (t != ed.cur) ed.selTrack(t);
        if (e.mods.isRightButtonDown() || ed.fn == 6 || e.mods.isCommandDown()) { ed.lockStep = ed.lockStep == i ? -1 : i; ed.refreshAll(); return; }
        ed.proc.snapshot(); const int st = k.st[t][i];
        switch (ed.fn) {
            case 0: { const int nv = e.mods.isShiftDown() ? (st == 2 ? 1 : 2) : (st ? 0 : 1); k.st[t][i] = (uint8_t) nv; paintVal = nv; paintRow = t; lastPainted = i; if (!nv) { k.rat[t][i] = 1; k.cond[t][i] = 0; } break; }
            case 1: k.st[t][i] = st == 2 ? 1 : 2; break;
            case 2: if (!st) { k.st[t][i] = 1; k.rat[t][i] = 2; } else k.rat[t][i] = (uint8_t) (k.rat[t][i] >= 5 ? 1 : k.rat[t][i] + 1); break;
            default: { static const int CY[3][5] = { { 0, 1, 2, 3, 4 }, { 0, 5, 6, 7, 8 }, { 0, 9, 10, 11, 12 } }; const int* cy = CY[ed.fn - 3];
                int pos = 0; for (int j = 0; j < 5; ++j) if (cy[j] == k.cond[t][i]) pos = j;
                if (!st) k.st[t][i] = 1; k.cond[t][i] = (uint8_t) cy[(pos + 1) % 5]; break; }
        }
        repaint(); return;
    }
}
void tui::Grid::mouseDrag(const juce::MouseEvent& e) {
    if (paintRow < 0) return; auto& k = ed.proc.kit;
    for (int c = 0; c < 16; ++c) if (stepRect(paintRow, c).expanded(2.f, 30.f).contains(e.position.withY(paintRow * ROWH + ROWH / 2))) {
        const int i = ed.page * 16 + c; if (i == lastPainted || i >= k.len[paintRow]) return; lastPainted = i; k.st[paintRow][i] = (uint8_t) paintVal; repaint(); return; }
}
void tui::Grid::mouseUp(const juce::MouseEvent&) { paintRow = -1; }

// ---------------- forma de onda y troceado
int tui::Wave::xToPos(float x) const { auto s = ed.proc.sample(); if (!s) return 0; return juce::jlimit(0, s->len() - 1, (int) ((x - 6.f) / ((float) getWidth() - 12.f) * (float) s->len())); }
float tui::Wave::posToX(int p) const { auto s = ed.proc.sample(); if (!s || s->len() == 0) return 6.f; return 6.f + (float) p / (float) s->len() * ((float) getWidth() - 12.f); }
int tui::Wave::markerAt(float x) const { auto& k = ed.proc.kit; int best = -1; float bd = 6.f; for (int i = 0; i < k.nsl; ++i) { const float d = std::abs(posToX(k.sl[i]) - x); if (d < bd) { bd = d; best = i; } } return best; }
int tui::Wave::sliceAt(int pos) const { auto& k = ed.proc.kit; int s = 0; for (int i = 0; i < k.nsl; ++i) if (k.sl[i] <= pos) s = i; return s; }
void tui::Wave::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat(); auto smp = ed.proc.sample(); auto& k = ed.proc.kit; auto& e = ed.proc.engine;
    g.setColour(juce::Colour(0xff0a0807)); g.fillRoundedRectangle(r, 5.f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1e1411), 0, 0, juce::Colour(0xff0c0807), 0, r.getBottom(), false)); g.fillRoundedRectangle(r.reduced(3.f), 4.f);
    const float x0 = 6.f, w = r.getWidth() - 12.f, cy = r.getCentreY(), hh = r.getHeight() * .4f;
    const int rs = e.recState;
    if (rs == 1 || rs == 2) { g.setColour(col::led); g.setFont(juce::FontOptions(16.f, juce::Font::bold));
        g.drawText(rs == 1 ? U("● ESPERANDO AL PRINCIPIO DEL COMPÁS…") : U("● GRABANDO…"), r.withTrimmedTop(10.f).withHeight(24.f), juce::Justification::centred);
        if (rs == 2 && e.recTarget > 0) { const float f = (float) e.recLen.load() / (float) juce::jmax(1, e.recTarget);
            g.setColour(col::led.withAlpha(.25f)); g.fillRoundedRectangle(x0, cy, w, 10.f, 3.f); g.setColour(col::led); g.fillRoundedRectangle(x0, cy, w * f, 10.f, 3.f); }
        return; }
    if (!smp) { g.setColour(col::amber.withAlpha(.7f)); g.setFont(juce::FontOptions(14.f));
        g.drawFittedText(U("Arrastra aquí un sonido · CARGAR · AZAR (de tu Biblioteca) · o GRABAR para muestrear la salida o la entrada al vuelo"), r.reduced(20.f, 0).toNearestInt(), juce::Justification::centred, 2); return; }
    const int n = k.nsl, cs = e.sSlice;
    for (int i = 0; i < n; ++i) { const float a = posToX(k.sl[i]), b = i + 1 < n ? posToX(k.sl[i + 1]) : x0 + w;
        g.setColour(i == cs ? col::amber.withAlpha(.16f) : (i % 2 ? juce::Colours::white.withAlpha(.03f) : juce::Colours::transparentBlack)); g.fillRect(a, 4.f, b - a, r.getHeight() - 8.f); }
    const int P = (int) smp->pmin.size(); g.setColour(col::amber.withAlpha(.9f));
    for (int px = 0; px < (int) w; ++px) { const int a = px * P / (int) w, b = juce::jmax(a + 1, (px + 1) * P / (int) w); float mn = 0, mx = 0;
        for (int j = a; j < b && j < P; ++j) { mn = juce::jmin(mn, smp->pmin[(size_t) j]); mx = juce::jmax(mx, smp->pmax[(size_t) j]); }
        g.drawVerticalLine((int) x0 + px, cy - mx * hh, cy - mn * hh + 1.f); }
    g.setFont(juce::FontOptions(10.f, juce::Font::bold));
    for (int i = 0; i < n; ++i) { const float x = posToX(k.sl[i]);
        g.setColour(i == hover || i == drag ? juce::Colours::white : juce::Colour(0xffe8d8c8).withAlpha(.75f)); g.drawLine(x, 4.f, x, r.getBottom() - 4.f, i == hover ? 2.f : 1.2f);
        juce::Path tag; tag.addRoundedRectangle(x, 4.f, 18.f, 13.f, 2.f); g.fillPath(tag); g.setColour(juce::Colours::black); g.drawText(juce::String(i + 1), juce::Rectangle<float>(x, 4.f, 18.f, 13.f), juce::Justification::centred); }
    const int pp = e.sPlayPos; if (pp >= 0) { g.setColour(col::led); g.drawLine(posToX(pp), 4.f, posToX(pp), r.getBottom() - 4.f, 1.5f); }
    g.setColour(col::amber.withAlpha(.75f)); g.setFont(juce::FontOptions(11.f));
    g.drawText(smp->name + "  ·  " + juce::String((double) smp->len() / smp->rate, 2) + " s  ·  " + juce::String(n) + " trozos", r.reduced(10.f, 4.f).removeFromBottom(14.f), juce::Justification::bottomRight);
}
void tui::Wave::mouseDown(const juce::MouseEvent& e) {
    auto smp = ed.proc.sample(); if (!smp) return; auto& k = ed.proc.kit;
    const int m = markerAt(e.position.x);
    if (e.mods.isRightButtonDown()) { if (m > 0) ed.proc.removeSlice(m); repaint(); return; }
    if (m > 0) { drag = m; return; }
    const int sl = sliceAt(xToPos(e.position.x)); const int n = juce::jmax(1, k.nsl.load()); const float v = ((float) sl + .5f) / (float) n;
    if (ed.lockFor(4) >= 0) { ed.proc.snapshot(); const int st = ed.lockFor(4); k.lk[4][st][P2] = v; if (!k.st[4][st]) k.st[4][st] = 1; ed.refreshAll(); }
    else if (e.mods.isShiftDown()) ed.proc.setParam(TruenoProcessor::vid(4, P2), v);
    ed.proc.engine.pushPad(10000 + sl);
}
void tui::Wave::mouseDrag(const juce::MouseEvent& e) { if (drag > 0) { ed.proc.moveSlice(drag, xToPos(e.position.x)); repaint(); } }
void tui::Wave::mouseUp(const juce::MouseEvent&) { drag = -1; }
void tui::Wave::mouseDoubleClick(const juce::MouseEvent& e) { if (markerAt(e.position.x) < 0 && ed.proc.sample()) { ed.proc.addSlice(xToPos(e.position.x)); repaint(); } }
void tui::Wave::mouseMove(const juce::MouseEvent& e) { const int m = markerAt(e.position.x); if (m != hover) { hover = m; setMouseCursor(m > 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); repaint(); } }

// ---------------- editor
static juce::Rectangle<int> colRect(int t) { return { 16 + t * 206, 66, 196, 500 }; }

TruenoEditor::TruenoEditor(TruenoProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&look);
    content.draw = [this](juce::Graphics& g) { drawPanel(g); };
    addAndMakeVisible(content);
    // fondo de aluminio cepillado, dibujado una vez
    bg = juce::Image(juce::Image::RGB, W, H, true);
    { juce::Graphics g(bg); g.setGradientFill(juce::ColourGradient(col::panelHi, 0, 0, col::panel.darker(.08f), 0, (float) H, false)); g.fillAll();
      juce::Random r(7); for (int y = 0; y < H; ++y) { g.setColour((r.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha(r.nextFloat() * .045f)); g.drawHorizontalLine(y, 0, (float) W); }
      for (int i = 0; i < 2500; ++i) { g.setColour(juce::Colours::white.withAlpha(r.nextFloat() * .05f)); const float x = r.nextFloat() * W, y = r.nextFloat() * H; g.drawLine(x, y, x + 20.f + r.nextFloat() * 80.f, y, .6f); } }

    // voces
    for (int t = 0; t < NT; ++t) {
        switches.add(new Switch3(proc.apvts, TruenoProcessor::sid(t, "algo"), "ALGO", { "1", "2", "3" }));
        switches.add(new Switch3(proc.apvts, TruenoProcessor::sid(t, "mode"), "MODE", { "1", "2", "3" }));
        switches.add(new Switch3(proc.apvts, TruenoProcessor::sid(t, "vcf"), "VCF", { "LP", "BP", "HP" }));
        for (int k = 0; k < NK; ++k) knobs.add(new Knob(*this, TruenoProcessor::vid(t, k), "", t, k));
    }
    // maestro
    auto mk = [&](const char* id, const char* l, bool big = false) { auto* k = new Knob(*this, id, U(l), -1, -1, big); knobs.add(k); return k; };
    mk("dTime", "TIME"); mk("dFb", "FEEDBACK"); mk("fxRet", "MASTER SEND");
    mk("lRate", "LFO", true); mk("lDepth", "MOD LVL");
    mk("cThr", "COMP. THRSHLD"); mk("cRatio", "RATIO"); mk("cRel", "RELEASE"); mk("cGain", "GAIN");
    mk("mDrive", "DRIVE"); mk("mVol", "MASTER");
    mk("bpm", "TEMPO", true);
    for (auto* k : knobs) content.addAndMakeVisible(k);
    for (auto* s : switches) content.addAndMakeVisible(s);
    // combos
    auto cb = [&](juce::ComboBox& b, const char* id) { if (auto* pp = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(id))) { int i = 1; for (auto& c : pp->choices) b.addItem(c, i++); }
        comboAtt.add(new juce::AudioProcessorValueTreeState::ComboBoxAttachment(proc.apvts, id, b)); content.addAndMakeVisible(b); };
    cb(lWaveBox, "lWave"); cb(lVoiceBox, "lVoice"); cb(lDestBox, "lDest"); cb(grooveBox, "groove"); cb(recSrcBox, "recSrc"); cb(recBarsBox, "recBars"); cb(syncBox, "sync");
    rebuildPresetList();
    presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0 && id != currentItem()) { loadItem(id); } };
    prevB.onClick = [this] { stepItem(-1); };
    nextB.onClick = [this] { stepItem(1); };
    saveB.onClick = [this] { quickSave(); };
    saveAsB.onClick = [this] { askSave(true); };
    renameB.onClick = [this] { askRename(); };
    saveAsB.setTooltip(U("Guarda una copia del kit con otro nombre"));
    renameB.setTooltip(U("Cambia el nombre del kit que tienes cargado"));
    content.addAndMakeVisible(saveAsB); content.addAndMakeVisible(renameB);
    saveB.setTooltip(U("Guarda el kit: si ya tiene nombre lo actualiza, si no te pide uno. Guarda sonidos, patrón, locks y la muestra del canal 5 con sus cortes en Documentos\\Emuladores\\Trueno\\Kits"));
    keepB.setClickingTogglesState(true); keepB.onClick = [this] { proc.keepPattern = keepB.getToggleState(); };
    keepB.setTooltip(U("Al cambiar de preset o kit solo cambian los sonidos (y la muestra); el patrón que suena se queda"));
    content.addAndMakeVisible(saveB); content.addAndMakeVisible(keepB);
    genBox.addItemList({ "Techno", "Dub techno", "Roto / IDM", U("Euclídeo"), "Ambiente", "Troceado (canal 5)" }, 1); genBox.setSelectedId(1);
    for (auto* c : { &presetBox, &genBox }) content.addAndMakeVisible(c);
    // conmutadores con LED
    auto tg = [&](juce::TextButton& b, const char* id) { b.setClickingTogglesState(true); btnAtt.add(new juce::AudioProcessorValueTreeState::ButtonAttachment(proc.apvts, id, b)); content.addAndMakeVisible(b); };
    tg(playB, "run"); tg(clkB, "clockOut"); tg(dSyncB, "dSync"); tg(dVintB, "dVint"); tg(lSyncB, "lSync"); tg(lofiB, "lofi");
    playB.getProperties().set("ledc", (juce::int64) 0xff3dff5aLL);
    recB.setClickingTogglesState(true); recB.onClick = [this] { proc.rec = recB.getToggleState(); }; content.addAndMakeVisible(recB);
    recB.setTooltip(U("Grabación en vivo: lo que toques con TAP, las teclas 1-5 o MIDI se escribe en el patrón"));
    // funciones del secuenciador
    static const char* FN[7] = { "PASOS", "ACCENT", "RATCHET", "PROB", "ODDS 1", "ODDS 2", "LOCK" };
    for (int i = 0; i < 7; ++i) { auto* b = fnB.add(new juce::TextButton(FN[i])); b->setClickingTogglesState(true); b->setRadioGroupId(77);
        b->onClick = [this, i] { fn = i; if (i != 6) lockStep = lockStep >= 0 && i == 6 ? lockStep : (i == 6 ? lockStep : -1); refreshAll(); }; content.addAndMakeVisible(b); }
    fnB[1]->setTooltip(U("Clic en un paso: acento")); fnB[2]->setTooltip(U("Clic en un paso: redoble x2 x3 x4 x5"));
    fnB[3]->setTooltip(U("Clic en un paso: probabilidad 90 / 50 / 25 / 10 %")); fnB[4]->setTooltip(U("Clic en un paso: suena 1 de cada 2, 3, 4 u 8 vueltas"));
    fnB[5]->setTooltip(U("Clic en un paso: suena 2 de 3, 3 de 4, 4 de 5 o 7 de 8 vueltas")); fnB[6]->setTooltip(U("Elige un paso y mueve los mandos de esa voz para fijar valores solo en ese paso (también clic derecho)"));
    for (int i = 0; i < 4; ++i) { auto* b = pageB.add(new juce::TextButton(juce::String(i * 16 + 1) + "-" + juce::String(i * 16 + 16))); b->setClickingTogglesState(true); b->setRadioGroupId(78);
        b->onClick = [this, i] { page = i; refreshAll(); }; content.addAndMakeVisible(b); }
    unlockB.onClick = [this] { proc.snapshot(); if (lockStep >= 0) proc.kit.clearLocks(cur, lockStep); else for (int i = 0; i < MAXLEN; ++i) proc.kit.clearLocks(cur, i); refreshAll(); };
    genB.onClick = [this] { proc.generate(genBox.getSelectedId() - 1); refreshAll(); };
    mutB.onClick = [this] { proc.mutate(); refreshAll(); };
    patRndB.onClick = [this] { proc.generateTrack(cur, genBox.getSelectedId() - 1); refreshAll(); };
    sndRndB.onClick = [this] { proc.randomVoice(cur); refreshAll(); };
    lckRndB.onClick = [this] { proc.randomLocks(cur); refreshAll(); };
    lckRndB.setTooltip(U("Locks al azar en esta pista: valores distintos de algunos mandos en parte de sus pasos (DESHACER lo quita)"));
    content.addAndMakeVisible(lckRndB);
    patRndB.setTooltip(U("Patrón nuevo solo para esta pista, con el estilo elegido en GENERAR"));
    sndRndB.setTooltip(U("Sonido nuevo solo para esta voz (algoritmo, modo y mandos al azar)"));
    content.addAndMakeVisible(patRndB); content.addAndMakeVisible(sndRndB);
    kitB.onClick = [this] { proc.randomKit(); refreshAll(); };
    clrTB.onClick = [this] { proc.clearTrack(cur); refreshAll(); };
    clrB.onClick = [this] { proc.clearAll(); refreshAll(); };
    undoB.onClick = [this] { proc.undo(); refreshAll(); };
    for (auto* b : { &unlockB, &genB, &mutB, &kitB, &clrTB, &clrB, &undoB, &prevB, &nextB }) content.addAndMakeVisible(b);
    // muestras
    loadB.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser>(U("Cargar sonido en el canal 5"), proc.lastDir.isDirectory() ? proc.lastDir : proc.libraryDir(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
            if (fc.getResult().existsAsFile()) { proc.loadFile(fc.getResult()); refreshAll(); } }); };
    rndB.onClick = [this] { if (!proc.loadRandom()) proc.say(U("No encuentro la Biblioteca (Escritorio\\Emuladores\\Biblioteca)")); refreshAll(); };
    noneB.onClick = [this] { proc.clearSample(); refreshAll(); };
    grabB.setClickingTogglesState(true);
    grabB.onClick = [this] { if (grabB.getToggleState()) proc.startRecording(); else proc.cancelRecording(); };
    grabB.setTooltip(U("Graba 1, 2 o 4 compases de la salida (remuestreo) o de la entrada y los trocea en pasos. Si está en PLAY empieza en el siguiente compás"));
    static const int SL[5] = { 4, 8, 16, 32, 0 };
    for (int i = 0; i < 5; ++i) { auto* b = sliceB.add(new juce::TextButton(i < 4 ? juce::String(SL[i]) : juce::String("AUTO")));
        b->onClick = [this, i] { if (i < 4) proc.sliceEqual(SL[i]); else proc.sliceAuto(); refreshAll(); }; content.addAndMakeVisible(b); }
    sliceB[4]->setTooltip(U("Trocea donde hay golpes (transitorios)"));
    for (auto* b : { &loadB, &rndB, &noneB, &grabB }) content.addAndMakeVisible(b);
    // ajustes de pista
    auto step = [this](std::function<void()> f) { return [this, f] { f(); if (proc.kit.eucOn[cur]) proc.kit.applyEuclid(cur); refreshAll(); }; };
    lenDn.onClick = step([this] { proc.kit.len[cur] = juce::jmax(1, proc.kit.len[cur] - 1); });
    lenUp.onClick = step([this] { proc.kit.len[cur] = juce::jmin(MAXLEN, proc.kit.len[cur] + 1); });
    spdDn.onClick = step([this] { proc.kit.speed[cur] = juce::jmax(0, proc.kit.speed[cur] - 1); });
    spdUp.onClick = step([this] { proc.kit.speed[cur] = juce::jmin(8, proc.kit.speed[cur] + 1); });
    dirB.onClick = step([this] { proc.kit.dir[cur] = (proc.kit.dir[cur] + 1) % 4; });
    shDn.onClick = step([this] { proc.kit.shuf[cur] = juce::jmax(0, proc.kit.shuf[cur] - 1); });
    shUp.onClick = step([this] { proc.kit.shuf[cur] = juce::jmin(15, proc.kit.shuf[cur] + 1); });
    ekDn.onClick = step([this] { proc.kit.eucK[cur] = juce::jmax(0, proc.kit.eucK[cur] - 1); if (!proc.kit.eucOn[cur]) { proc.snapshot(); proc.kit.eucOn[cur] = true; } });
    ekUp.onClick = step([this] { proc.kit.eucK[cur] = juce::jmin(proc.kit.len[cur].load(), proc.kit.eucK[cur] + 1); if (!proc.kit.eucOn[cur]) { proc.snapshot(); proc.kit.eucOn[cur] = true; } });
    erDn.onClick = step([this] { proc.kit.eucRot[cur] = (proc.kit.eucRot[cur] + proc.kit.len[cur] - 1) % juce::jmax(1, proc.kit.len[cur].load()); if (!proc.kit.eucOn[cur]) { proc.snapshot(); proc.kit.eucOn[cur] = true; } });
    erUp.onClick = step([this] { proc.kit.eucRot[cur] = (proc.kit.eucRot[cur] + 1) % juce::jmax(1, proc.kit.len[cur].load()); if (!proc.kit.eucOn[cur]) { proc.snapshot(); proc.kit.eucOn[cur] = true; } });
    eOnB.setClickingTogglesState(true); eOnB.onClick = [this] { proc.snapshot(); proc.kit.eucOn[cur] = eOnB.getToggleState(); if (proc.kit.eucOn[cur]) proc.kit.applyEuclid(cur); refreshAll(); };
    eOnB.setTooltip(U("Ritmo euclídeo: reparte PULSOS golpes lo más igualados posible en la LONGITUD de la pista; ROTAR los desplaza"));
    muteB.setClickingTogglesState(true); muteB.onClick = [this] { proc.kit.mute[cur] = muteB.getToggleState(); refreshAll(); };
    for (auto* b : { &lenDn, &lenUp, &spdDn, &spdUp, &dirB, &shDn, &shUp, &ekDn, &ekUp, &erDn, &erUp, &eOnB, &muteB }) content.addAndMakeVisible(b);
    // indicadores
    grMeter.get = [this] { return juce::jmin(1.f, proc.engine.gr.load() / 12.f); }; grMeter.c = juce::Colour(0xffffa23a);
    outMeter.get = [this] { const float v = proc.engine.outLvl.load(); return v <= 0 ? 0.f : juce::jlimit(0.f, 1.f, 1.f + juce::Decibels::gainToDecibels(v) / 36.f); };
    lfoMeter.get = [this] { return .5f + .5f * proc.engine.lfoNow.load(); }; lfoMeter.c = col::led;
    for (auto* c : std::initializer_list<juce::Component*> { &display, &grid, &wave, &grMeter, &outMeter, &lfoMeter }) content.addAndMakeVisible(c);

    setResizable(true, true); setResizeLimits(W / 2, H / 2, W * 2, H * 2); if (auto* c = getConstrainer()) c->setFixedAspectRatio((double) W / (double) H);
    setSize(W * 7 / 8, H * 7 / 8);
    setWantsKeyboardFocus(true);
    selTrack(0); refreshAll();
    startTimerHz(30);
}
// ---- lista de presets de fábrica + kits propios (id 1000+)
void TruenoEditor::rebuildPresetList() {
    auto files = proc.userKits(); bool same = files.size() == kitFiles.size(); for (int i = 0; same && i < files.size(); ++i) same = files[i] == kitFiles[i];
    if (!same || presetBox.getNumItems() == 0) {
        kitFiles = files; presetBox.clear(juce::dontSendNotification);
        presetBox.addSectionHeading(U("PRESETS"));
        for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem(proc.getProgramName(i), i + 1);
        presetBox.addSectionHeading(U("MIS KITS"));
        if (kitFiles.isEmpty()) { presetBox.addItem(U("(aún no hay: pulsa GUARDAR)"), 999); presetBox.setItemEnabled(999, false); }
        for (int i = 0; i < kitFiles.size(); ++i) presetBox.addItem(juce::String(i + 1) + U(" · ") + kitFiles[i].getFileNameWithoutExtension(), 1000 + i); // número = Program Change
    }
    presetBox.setSelectedId(currentItem(), juce::dontSendNotification);
}
int TruenoEditor::currentItem() const {
    if (proc.userKitName.isNotEmpty()) { for (int i = 0; i < kitFiles.size(); ++i) if (kitFiles[i].getFileNameWithoutExtension() == proc.userKitName) return 1000 + i; return 0; }
    return proc.currentPreset + 1;
}
void TruenoEditor::loadItem(int id) {
    if (id >= 1000 && id - 1000 < kitFiles.size()) { if (!proc.loadUserKit(kitFiles[id - 1000])) proc.say(U("No he podido abrir ese kit")); }
    else if (id >= 1 && id <= proc.getNumPrograms()) proc.loadPreset(id - 1);
    refreshAll();
}
void TruenoEditor::stepItem(int d) {
    juce::Array<int> ids; for (int i = 1; i <= proc.getNumPrograms(); ++i) ids.add(i); for (int i = 0; i < kitFiles.size(); ++i) ids.add(1000 + i);
    const int at = juce::jmax(0, ids.indexOf(currentItem())); loadItem(ids[(at + d + ids.size()) % ids.size()]);
}
// GUARDAR: si el kit ya tiene nombre, lo sobrescribe sin preguntar; si no, pide nombre (como GUARDAR COMO)
void TruenoEditor::quickSave() {
    if (proc.userKitName.isNotEmpty()) { proc.saveUserKit(proc.userKitName); refreshAll(); }
    else askSave(false);
}
void TruenoEditor::askName(const juce::String& title, const juce::String& msg, const juce::String& def, const juce::String& okText, std::function<void(juce::String)> done) {
    auto* w = new juce::AlertWindow(title, msg, juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("name", def, U("Nombre"));
    w->addButton(okText, 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton(U("Cancelar"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<TruenoEditor> safe(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([safe, w, done](int r) {
        if (r != 1 || safe == nullptr) return;
        const auto name = juce::File::createLegalFileName(w->getTextEditorContents("name").trim()); if (name.isNotEmpty()) done(name); }), true);
}
void TruenoEditor::askSave(bool asCopy) {
    juce::String def = proc.userKitName.isNotEmpty() ? (asCopy ? proc.userKitName + U(" 2") : proc.userKitName) : U("Mi kit ") + juce::String(kitFiles.size() + 1);
    if (asCopy) for (int n = 2; proc.kitsDir().getChildFile(def + ".trueno").existsAsFile() && proc.userKitName.isNotEmpty(); ++n) def = proc.userKitName + " " + juce::String(n + 1);
    juce::Component::SafePointer<TruenoEditor> safe(this);
    askName(asCopy ? U("Guardar como") : U("Guardar kit"),
            U("Se guardan los sonidos de las 5 voces, el patrón, los locks y la muestra del canal 5 con sus cortes.\nLa muestra se copia a Documentos\\Emuladores\\Trueno\\Kits\\Muestras para que no se pierda."),
            def, U("Guardar"), [safe](juce::String name) {
        if (safe == nullptr) return;
        auto doSave = [safe, name] { if (safe != nullptr) { safe->proc.saveUserKit(name); safe->refreshAll(); } };
        if (safe->proc.kitsDir().getChildFile(name + ".trueno").existsAsFile())
            juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, U("Ya existe"), U("Ya hay un kit llamado \"") + name + U("\". ¿Lo sustituyo?"), U("Sustituir"), U("Cancelar"), safe.getComponent(),
                juce::ModalCallbackFunction::create([doSave](int ok) { if (ok == 1) doSave(); }));
        else doSave(); });
}
void TruenoEditor::askRename() {
    if (proc.userKitName.isEmpty()) { proc.say(U("Primero guarda el kit (o carga uno de MIS KITS) para poder renombrarlo")); return; }
    juce::Component::SafePointer<TruenoEditor> safe(this);
    askName(U("Renombrar kit"), U("Nuevo nombre para \"") + proc.userKitName + U("\":"), proc.userKitName, U("Renombrar"), [safe](juce::String name) {
        if (safe == nullptr) return;
        if (safe->proc.kitsDir().getChildFile(name + ".trueno").existsAsFile()) { safe->proc.say(U("Ya hay un kit llamado ") + name); return; }
        safe->proc.renameUserKit(name); safe->refreshAll(); });
}

TruenoEditor::~TruenoEditor() { stopTimer(); setLookAndFeel(nullptr); }

void TruenoEditor::selTrack(int t) { if (t != cur) lockStep = -1; cur = t; refreshAll(); }

juce::String TruenoEditor::knobLabel(int t, int k) const {
    static const char* N[NK] = { "TUNE", "DECAY", "", "", "CUTOFF", "DRIVE", "FX SEND", "LEVEL" };
    const int a = juce::jlimit(0, 2, (int) proc.param(TruenoProcessor::sid(t, "algo")));
    if (k == P1) return U(P1N[t][a]); if (k == P2) return U(P2N[t][a]); return N[k];
}
juce::String TruenoEditor::algoText(int t) const {
    const int a = juce::jlimit(0, 2, (int) proc.param(TruenoProcessor::sid(t, "algo"))), m = juce::jlimit(0, 2, (int) proc.param(TruenoProcessor::sid(t, "mode")));
    return U(ALG[t][a]) + "\n" + U(MOD[t][a][m]);
}
juce::String TruenoEditor::valueText(int t, int k, float v) const {
    auto hz = [](float f) { return f >= 1000.f ? juce::String(f / 1000.f, 1) + " kHz" : juce::String(juce::roundToInt(f)) + " Hz"; };
    const int vcf = (int) proc.param(TruenoProcessor::sid(t, "vcf"));
    switch (k) {
        case TUNE: if (t == 4) return (v >= .5f ? "+" : "") + juce::String((v - .5f) * 48.f, 1) + " st";
                   if (t == 3) return "x" + juce::String(em(v, .5f, 2.2f), 2);
                   return hz(t == 0 ? em(v, 24.f, 260.f) : (t == 1 ? em(v, 45.f, 1300.f) : em(v, 40.f, 1200.f)));
        case DECAY: { if (v >= .985f) return t == 4 ? "ENTERO" : "DRONE"; const float s = t == 4 ? em(v, .02f, 6.f) : em(v, .012f, 5.f); return s < 1.f ? juce::String(juce::roundToInt(s * 1000)) + " ms" : juce::String(s, 2) + " s"; }
        case CUT: if (vcf == 0 && v >= .995f) return "ABIERTO"; if (vcf == 2 && v <= .005f) return "ABIERTO";
                  return hz(vcf == 0 ? em(v, 30.f, 20000.f) : (vcf == 1 ? em(v, 60.f, 12000.f) : em(v, 15.f, 12000.f)));
        case P2: if (t == 4) { const int n = juce::jmax(1, proc.kit.nsl.load()); return "trozo " + juce::String(juce::jlimit(0, n - 1, (int) (v * n * .9999f)) + 1) + "/" + juce::String(n); } break;
        case DRV: if (v < .003f) return "OFF"; break;
        default: break;
    }
    return juce::String(juce::roundToInt(v * 100)) + " %";
}

void TruenoEditor::refreshAll() {
    for (auto* k : knobs) k->refresh();
    for (auto* s : switches) s->repaint();
    for (int i = 0; i < fnB.size(); ++i) fnB[i]->setToggleState(fn == i, juce::dontSendNotification);
    for (int i = 0; i < pageB.size(); ++i) pageB[i]->setToggleState(page == i, juce::dontSendNotification);
    const int d = proc.kit.dir[cur]; dirB.setButtonText(d == 0 ? U("→ ADELANTE") : d == 1 ? U("← ATRÁS") : d == 2 ? U("↔ PING-PONG") : U("? AL AZAR"));
    eOnB.setToggleState(proc.kit.eucOn[cur], juce::dontSendNotification); muteB.setToggleState(proc.kit.mute[cur], juce::dontSendNotification);
    recB.setToggleState(proc.rec, juce::dontSendNotification);
    rebuildPresetList(); keepB.setToggleState(proc.keepPattern, juce::dontSendNotification);
    grid.repaint(); wave.repaint(); content.repaint();
}

void TruenoEditor::timerCallback() {
    if (proc.version.load() != lastVersion) { lastVersion = proc.version; refreshAll(); }
    else for (auto* k : knobs) k->refresh();
    if (proc.engine.patChanged.exchange(false)) grid.repaint();
    const int rs = proc.engine.recState; if (grabB.getToggleState() && rs == 0 && !proc.engine.recRequest) grabB.setToggleState(false, juce::dontSendNotification);
    grid.repaint(); display.repaint(); grMeter.repaint(); outMeter.repaint(); lfoMeter.repaint();
    if (proc.engine.sPlayPos >= 0 || rs != 0 || wave.isMouseOver()) wave.repaint();
    static int frame = 0; if (++frame % 6 == 0) content.repaint(juce::Rectangle<int>(16, 66, 1020, 140));
}

bool TruenoEditor::keyPressed(const juce::KeyPress& k) {
    const auto c = k.getTextCharacter();
    if (k == juce::KeyPress::spaceKey) { proc.setParam("run", proc.param("run") > .5f ? 0.f : 1.f); return true; }
    if (c >= '1' && c <= '5') { const int t = c - '1'; proc.engine.pushPad(t * 1000 + (k.getModifiers().isShiftDown() ? 100 : 80)); return true; }
    if (k.getModifiers().isCommandDown() && (c == 'z' || c == 'Z')) { proc.undo(); refreshAll(); return true; }
    if (k == juce::KeyPress::upKey) { selTrack((cur + NT - 1) % NT); return true; }
    if (k == juce::KeyPress::downKey) { selTrack((cur + 1) % NT); return true; }
    if (k == juce::KeyPress::escapeKey) { lockStep = -1; refreshAll(); return true; }
    return false;
}

bool TruenoEditor::isInterestedInFileDrag(const juce::StringArray& f) { for (auto& s : f) if (s.endsWithIgnoreCase(".wav") || s.endsWithIgnoreCase(".aif") || s.endsWithIgnoreCase(".aiff") || s.endsWithIgnoreCase(".flac") || s.endsWithIgnoreCase(".ogg") || s.endsWithIgnoreCase(".mp3")) return true; return false; }
void TruenoEditor::filesDropped(const juce::StringArray& f, int, int) { for (auto& s : f) if (proc.loadFile(juce::File(s))) break; selTrack(4); refreshAll(); }

void TruenoEditor::paint(juce::Graphics& g) { g.fillAll(juce::Colours::black); }

static void section(juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title) {
    g.setColour(col::ink.withAlpha(.85f)); g.drawRoundedRectangle(r.toFloat(), 6.f, 1.4f);
    if (title.isNotEmpty()) { g.setFont(juce::FontOptions(11.f, juce::Font::bold).withKerningFactor(.14f)); const int tw = juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(), title) + 14;
        g.setColour(col::panel); g.fillRect(r.getX() + 12, r.getY() - 7, tw, 14); g.setColour(col::ink); g.drawText(title, r.getX() + 12, r.getY() - 7, tw, 14, juce::Justification::centred); }
}

void TruenoEditor::drawPanel(juce::Graphics& g) {
    g.drawImageAt(bg, 0, 0);
    // tornillos
    for (auto p : { juce::Point<float>(8, 8), juce::Point<float>(W - 8.f, 8), juce::Point<float>(8, H - 8.f), juce::Point<float>(W - 8.f, H - 8.f) }) {
        g.setGradientFill(juce::ColourGradient(juce::Colours::white, p.x - 3, p.y - 3, juce::Colour(0xff7d8286), p.x + 3, p.y + 3, true)); g.fillEllipse(p.x - 5, p.y - 5, 10, 10);
        g.setColour(juce::Colour(0xff55595d)); g.drawLine(p.x - 3.5f, p.y + 2.f, p.x + 3.5f, p.y - 2.f, 1.2f); }
    // marca
    g.setColour(col::ink); g.setFont(juce::FontOptions(34.f, juce::Font::bold).withKerningFactor(.32f)); g.drawText("TRUENO", 22, 10, 260, 40, juce::Justification::centredLeft);
    g.setColour(col::red); g.fillRect(24, 50, 196, 3);
    g.setColour(col::ink); g.setFont(juce::FontOptions(12.f, juce::Font::bold).withKerningFactor(.2f)); g.drawText("TD-4   DRUM & DRONE SYNTHESIZER", 236, 14, 340, 16, juce::Justification::centredLeft);
    g.setColour(col::inkSoft); g.setFont(juce::FontOptions(11.f)); g.drawText(U("4 voces híbridas · VCF y drive analógicos · BBD · compresor óptico · muestras"), 236, 32, 395, 14, juce::Justification::centredLeft);
    g.setColour(col::ink); g.setFont(juce::FontOptions(10.f, juce::Font::bold)); g.drawText("PRESET / MIS KITS", 640, 8, 160, 12, juce::Justification::centredLeft);
    g.drawText("RELOJ", 1300, 8, 60, 12, juce::Justification::centredLeft);
    // columnas de voz
    for (int t = 0; t < NT; ++t) { auto r = colRect(t);
        section(g, r, "");
        g.setColour(t == cur ? col::red : col::ink); g.fillRoundedRectangle((float) r.getX() + 8, (float) r.getY() + 8, 26, 22, 3.f);
        g.setColour(col::panelHi); g.setFont(juce::FontOptions(16.f, juce::Font::bold)); g.drawText(juce::String(t + 1), r.getX() + 8, r.getY() + 8, 26, 22, juce::Justification::centred);
        g.setColour(col::ink); g.setFont(juce::FontOptions(13.f, juce::Font::bold).withKerningFactor(.15f)); g.drawText(TNAME[t], r.getX() + 42, r.getY() + 8, 150, 22, juce::Justification::centredLeft);
        // nombre de algoritmo y modo en una pequeña pantalla
        auto lr = juce::Rectangle<float>((float) r.getX() + 8, (float) r.getY() + 118, (float) r.getWidth() - 16, 30);
        g.setColour(juce::Colour(0xff0d0908)); g.fillRoundedRectangle(lr, 3.f);
        const auto at = algoText(t); g.setColour(col::led); g.setFont(juce::FontOptions(11.f, juce::Font::bold));
        g.drawText(at.upToFirstOccurrenceOf("\n", false, false), lr.withHeight(15.f).translated(0, 1), juce::Justification::centred);
        g.setColour(col::amber.withAlpha(.85f)); g.setFont(juce::FontOptions(10.f)); g.drawText(at.fromFirstOccurrenceOf("\n", false, false), lr.withTrimmedTop(15.f), juce::Justification::centred);
        // líneas de unión entre mandos como en la serigrafía
        g.setColour(col::ink.withAlpha(.25f)); for (int row = 1; row < 4; ++row) g.drawHorizontalLine(r.getY() + 152 + row * 87, (float) r.getX() + 12, (float) r.getRight() - 12);
    }
    section(g, { 1048, 66, 262, 186 }, "BBD DELAY"); section(g, { 1318, 66, 268, 186 }, "LFO");
    section(g, { 1048, 262, 262, 150 }, U("OPTO COMP")); section(g, { 1318, 262, 268, 150 }, "MASTER");
    section(g, { 1048, 422, 538, 144 }, "TEMPO");
    section(g, { 16, 580, 1570, 120 }, U("5 · MUESTRA  —  TROCEADOR AL VUELO"));
    section(g, { 16, 712, 1570, 266 }, U("SECUENCIADOR"));
    g.setColour(col::ink); g.setFont(juce::FontOptions(10.f, juce::Font::bold));
    g.drawText("WAVE", 1494, 74, 60, 12, juce::Justification::centredLeft); g.drawText("VOZ", 1494, 120, 60, 12, juce::Justification::centredLeft); g.drawText("DESTINO", 1494, 166, 80, 12, juce::Justification::centredLeft);
    g.drawText("GR", 1060, 386, 30, 12, juce::Justification::centredLeft); g.drawText("OUT", 1330, 386, 30, 12, juce::Justification::centredLeft); g.drawText("GROOVE", 1500, 272, 70, 12, juce::Justification::centredLeft);
    g.drawText("DESDE", 160, 664, 60, 12, juce::Justification::centredLeft); g.drawText(U("COMPASES"), 232, 664, 70, 12, juce::Justification::centredLeft);
    // ajustes de la pista elegida
    const int x = 1268; int y = 728;
    g.setColour(col::ink); g.setFont(juce::FontOptions(12.f, juce::Font::bold).withKerningFactor(.1f)); g.drawText("PISTA " + juce::String(cur + 1) + "  ·  " + TNAME[cur], x, y, 300, 16, juce::Justification::centredLeft);
    auto row = [&](int yy, const juce::String& l, const juce::String& v) { g.setColour(col::ink); g.setFont(juce::FontOptions(10.5f, juce::Font::bold)); g.drawText(l, x, yy, 100, 24, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff0d0908)); g.fillRoundedRectangle((float) x + 128, (float) yy + 1, 64, 22, 3.f); g.setColour(col::led); g.setFont(juce::FontOptions(13.f, juce::Font::bold)); g.drawText(v, x + 128, yy + 1, 64, 22, juce::Justification::centred); };
    row(750, "LONGITUD", juce::String(proc.kit.len[cur].load())); row(778, "VELOCIDAD", SPEED_TXT[juce::jlimit(0, 8, proc.kit.speed[cur].load())]);
    row(834, "SHUFFLE", juce::String(proc.kit.shuf[cur].load())); row(890, "PULSOS", juce::String(proc.kit.eucK[cur].load())); row(918, "ROTAR", juce::String(proc.kit.eucRot[cur].load()));
    g.setColour(col::ink); g.setFont(juce::FontOptions(10.5f, juce::Font::bold)); g.drawText(U("DIRECCIÓN"), x, 806, 100, 24, juce::Justification::centredLeft);
    g.setColour(col::inkSoft); g.setFont(juce::FontOptions(10.5f));
    g.drawFittedText(U("Clic: paso · Mayús+clic: acento · arrastra para pintar · clic derecho: lock del paso (los mandos de la voz guardan valores solo en ese paso; doble clic en un mando quita el lock) · "
                       "TAP o teclas 1-5 tocan · espacio PLAY · notas MIDI 36-40 tocan las voces y 48+ los trozos · en la onda: clic escucha un trozo, doble clic añade corte, arrastra cortes, clic derecho los quita"),
                     juce::Rectangle<int>(24, 982, 1550, 24), juce::Justification::centredLeft, 2, .8f);
}

void TruenoEditor::layoutVoices() {
    for (int t = 0; t < NT; ++t) { auto r = colRect(t);
        for (int s = 0; s < 3; ++s) switches[t * 3 + s]->setBounds(r.getX() + 10 + s * 62, r.getY() + 38, 58, 76);
        for (int k = 0; k < NK; ++k) knobs[t * NK + k]->setBounds(r.getX() + 12 + (k % 2) * 88, r.getY() + 152 + (k / 2) * 87, 84, 88); }
}

void TruenoEditor::resized() {
    content.setBounds(0, 0, W, H); content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W));
    layoutVoices();
    auto kb = [&](int j, int x, int y, int w, int h) { knobs[NT * NK + j]->setBounds(x, y, w, h); };
    kb(0, 1058, 84, 80, 90); kb(1, 1140, 84, 80, 90); kb(2, 1222, 84, 80, 90);                       // BBD
    kb(3, 1324, 78, 100, 112); kb(4, 1424, 84, 66, 92);                                              // LFO
    kb(5, 1056, 278, 62, 92); kb(6, 1118, 278, 62, 92); kb(7, 1180, 278, 62, 92); kb(8, 1242, 278, 62, 92); // compresor
    kb(9, 1326, 278, 84, 96); kb(10, 1410, 278, 84, 96);                                             // master
    kb(11, 1290, 432, 120, 128);                                                                     // tempo
    lWaveBox.setBounds(1494, 88, 86, 24); lVoiceBox.setBounds(1494, 134, 86, 24); lDestBox.setBounds(1494, 180, 86, 24);
    lSyncB.setBounds(1330, 212, 64, 28); lfoMeter.setBounds(1404, 220, 84, 12);
    dSyncB.setBounds(1062, 186, 90, 28); dVintB.setBounds(1158, 186, 100, 28);
    grMeter.setBounds(1090, 386, 200, 12); outMeter.setBounds(1362, 386, 210, 12); grooveBox.setBounds(1500, 288, 76, 24);
    display.setBounds(1060, 438, 220, 112); playB.setBounds(1420, 444, 76, 46); recB.setBounds(1500, 444, 76, 46); syncBox.setBounds(1300, 22, 110, 26); clkB.setBounds(1416, 20, 90, 30);
    // cabecera
    presetBox.setBounds(640, 22, 230, 26); prevB.setBounds(874, 20, 30, 30); nextB.setBounds(906, 20, 30, 30); saveB.setBounds(942, 20, 72, 30); saveAsB.setBounds(1016, 20, 92, 30); renameB.setBounds(1110, 20, 82, 30); keepB.setBounds(1194, 20, 100, 30);
    // muestras
    loadB.setBounds(28, 596, 78, 28); rndB.setBounds(110, 596, 70, 28); noneB.setBounds(184, 596, 70, 28); lofiB.setBounds(258, 596, 66, 28);
    for (int j = 0; j < 5; ++j) sliceB[j]->setBounds(28 + j * 60, 630, 56, 28);
    grabB.setBounds(28, 664, 124, 30); recSrcBox.setBounds(160, 676, 68, 20); recBarsBox.setBounds(232, 676, 60, 20);
    wave.setBounds(340, 592, 1236, 100);
    // funciones
    for (int j = 0; j < 7; ++j) fnB[j]->setBounds(28 + j * 74, 726, 70, 30);
    unlockB.setBounds(548, 726, 108, 30);
    for (int j = 0; j < 4; ++j) pageB[j]->setBounds(668 + j * 58, 726, 54, 30);
    genBox.setBounds(906, 729, 140, 24); genB.setBounds(1050, 726, 84, 30); mutB.setBounds(1138, 726, 64, 30);
        // segunda fila de acciones bajo los ajustes de pista
    kitB.setBounds(1268, 946, 74, 26); clrTB.setBounds(1346, 946, 80, 26); clrB.setBounds(1430, 946, 74, 26); undoB.setBounds(1508, 946, 70, 26);
    grid.setBounds(28, 764, 1226, 212);
    // ajustes de pista
    const int x = 1268;
    lenDn.setBounds(x + 100, 751, 26, 22); lenUp.setBounds(x + 194, 751, 26, 22);
    spdDn.setBounds(x + 100, 779, 26, 22); spdUp.setBounds(x + 194, 779, 26, 22);
    dirB.setBounds(x + 100, 807, 120, 22);
    shDn.setBounds(x + 100, 835, 26, 22); shUp.setBounds(x + 194, 835, 26, 22);
    eOnB.setBounds(x, 863, 112, 24); muteB.setBounds(x + 228, 751, 80, 40); patRndB.setBounds(x + 228, 795, 80, 40); sndRndB.setBounds(x + 228, 839, 80, 40); lckRndB.setBounds(x + 228, 883, 80, 40);
    ekDn.setBounds(x + 100, 891, 26, 22); ekUp.setBounds(x + 194, 891, 26, 22);
    erDn.setBounds(x + 100, 919, 26, 22); erUp.setBounds(x + 194, 919, 26, 22);
}
