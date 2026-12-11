#include "PluginEditor.h"
#include "Presets.h"
using namespace crui;
using namespace cristal;

namespace col {
    const juce::Colour bg(0xff1b1714), plate(0xff2c2622), plate2(0xff1d1915), text(0xffefe6d6), dim(0xffb3a690), maroon(0xff9b2f45),
                       teal(0xff2f8f8a), cream(0xffe8dcc0), lcdBg(0xff121a05), lcdFg(0xffb9d45a), cell(0xff3a332d), cell2(0xff463e37);
}
static const char* const NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const char* const PC = "awsedftgyhujkolp;";
static const char* const COLN[15] = { "COARSE", "FINE", "DET", "NIVEL", "R1", "R2", "R3", "R4", "L1", "L2", "L3", "L4", "VEL", "AMS", "RS" };
static const int COLMIN[15] = { 0, 0, -7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, COLMAX[15] = { 31, 99, 7, 99, 99, 99, 99, 99, 99, 99, 99, 99, 7, 3, 7 };
static int& opVal(Op& o, int k) { switch (k) { case 0: return o.c; case 1: return o.f; case 2: return o.d; case 3: return o.ol; case 12: return o.vs; case 13: return o.ams; case 14: return o.rs;
    default: return k < 8 ? o.R[k - 4] : o.L[k - 8]; } }

// ---------- aspecto
Look::Look() {
    setColour(juce::ComboBox::backgroundColourId, col::plate2); setColour(juce::ComboBox::textColourId, col::text);
    setColour(juce::ComboBox::outlineColourId, col::plate); setColour(juce::ComboBox::arrowColourId, col::maroon);
    setColour(juce::PopupMenu::backgroundColourId, col::plate2); setColour(juce::PopupMenu::textColourId, col::text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, col::maroon); setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour(juce::TextButton::textColourOffId, col::text); setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    setColour(juce::TextEditor::backgroundColourId, col::lcdBg); setColour(juce::TextEditor::textColourId, col::lcdFg); setColour(juce::TextEditor::outlineColourId, col::plate);
    setColour(juce::Label::textColourId, col::text); setColour(juce::BubbleComponent::backgroundColourId, col::lcdBg); setColour(juce::TooltipWindow::textColourId, col::lcdFg);
}
void Look::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) {
    const auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(2.f);
    const float r = juce::jmin(b.getWidth(), b.getHeight()) * .5f; const auto c = b.getCentre(); const float ang = a0 + pos * (a1 - a0);
    g.setColour(col::dim.withAlpha(.5f));
    for (int i = 0; i <= 10; ++i) { const float a = a0 + (a1 - a0) * (float) i / 10.f; g.drawLine(c.x + std::sin(a) * r, c.y - std::cos(a) * r, c.x + std::sin(a) * (r - 3), c.y - std::cos(a) * (r - 3), 1.f); }
    const float kr = r - 6;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4a423b), c.x, c.y - kr, juce::Colour(0xff15120f), c.x, c.y + kr, false)); g.fillEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour(juce::Colours::black); g.drawEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2, 1.f);
    g.setColour(col::cream); g.drawLine(c.x + std::sin(ang) * kr * .3f, c.y - std::cos(ang) * kr * .3f, c.x + std::sin(ang) * kr * .92f, c.y - std::cos(ang) * kr * .92f, 2.4f);
}
void Look::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(1.f); const bool on = b.getToggleState();
    const auto ac = b.getProperties()["accent"].isVoid() ? col::maroon : juce::Colour((juce::uint32) (juce::int64) b.getProperties()["accent"]);
    g.setColour(on ? ac : juce::Colour(0xff3c3530)); g.fillRoundedRectangle(r, 3.f);
    g.setColour(juce::Colours::white.withAlpha(over ? .10f : .05f)); g.fillRoundedRectangle(r.removeFromTop(r.getHeight() * .45f), 3.f);
    g.setColour(juce::Colours::black.withAlpha(down ? .9f : .55f)); g.drawRoundedRectangle(b.getLocalBounds().toFloat().reduced(1.f), 3.f, 1.f);
}
void Look::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) {
    auto r = juce::Rectangle<float>(0, 0, (float) w, (float) h); g.setColour(col::plate2); g.fillRoundedRectangle(r, 3.f);
    g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 3.f, 1.f);
    juce::Path p; const float ax = (float) w - 11, ay = (float) h * .5f; p.addTriangle(ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3); g.setColour(col::maroon); g.fillPath(p);
}
static void rot(juce::Slider& s) { s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true); s.setMouseDragSensitivity(200); s.setWantsKeyboardFocus(false); }
PKnob::PKnob(juce::AudioProcessorValueTreeState& st, const juce::String& id, const juce::String& l) : label(l) {
    rot(s); addAndMakeVisible(s); att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(st, id, s);
    s.setDoubleClickReturnValue(true, (double) st.getParameterRange(id).convertFrom0to1(st.getParameter(id)->getDefaultValue())); s.onValueChange = [this] { repaint(); };
}
void PKnob::resized() { s.setBounds(getLocalBounds().withTrimmedBottom(30)); }
void PKnob::paint(juce::Graphics& g) { auto v = getLocalBounds().removeFromBottom(30);
    g.setColour(col::text); g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.drawFittedText(label, v.removeFromTop(15), juce::Justification::centred, 1, .7f);
    g.setColour(col::dim); g.setFont(juce::FontOptions(11.f)); g.drawFittedText(s.getTextFromValue(s.getValue()), v, juce::Justification::centred, 1, .7f); }
VKnob::VKnob(const juce::String& l, int maxV, std::function<int()> g, std::function<void(int)> st, int def) : label(l), get(std::move(g)), set(std::move(st)) {
    rot(s); s.setRange(0, maxV, 1); s.setDoubleClickReturnValue(true, def); s.onValueChange = [this] { set((int) s.getValue()); repaint(); }; addAndMakeVisible(s); }
void VKnob::refresh() { if (!s.isMouseButtonDown()) s.setValue(get(), juce::dontSendNotification); repaint(); }
void VKnob::resized() { s.setBounds(getLocalBounds().withTrimmedBottom(30)); }
void VKnob::paint(juce::Graphics& g) { auto v = getLocalBounds().removeFromBottom(30);
    g.setColour(col::text); g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.drawFittedText(label, v.removeFromTop(15), juce::Justification::centred, 1, .7f);
    g.setColour(col::dim); g.setFont(juce::FontOptions(11.f)); g.drawFittedText(juce::String((int) s.getValue()), v, juce::Justification::centred, 1, .7f); }
void Panel::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(.5f);
    g.setGradientFill(juce::ColourGradient(col::plate, 0, r.getY(), col::plate2, 0, r.getBottom(), false)); g.fillRoundedRectangle(r, 8.f);
    g.setColour(col::maroon); g.fillRect(r.getX() + 12, r.getY() + 24, 30.f, 2.f);
    g.setColour(juce::Colours::black.withAlpha(.7f)); g.drawRoundedRectangle(r, 8.f, 1.2f);
    g.setColour(col::cream); g.setFont(juce::FontOptions(12.f, juce::Font::bold)); g.drawText(title, r.reduced(12, 5).removeFromTop(16), juce::Justification::centredLeft);
}

// ---------- pantallas
void Lcd::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat(); g.setColour(col::lcdBg); g.fillRoundedRectangle(r, 4.f); g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 4.f, 2.f);
    const auto mono = juce::Font::getDefaultMonospacedFontName(); auto in = r.reduced(10, 6); g.setColour(col::lcdFg);
    g.setFont(juce::FontOptions(mono, 17.f, juce::Font::bold));
    g.drawText(proc.patch.name.toUpperCase().paddedRight(' ', 16).substring(0, 16) + " ALG" + juce::String(proc.patch.alg).paddedLeft('0', 2) + " FB" + juce::String(proc.patch.fb), in.removeFromTop(22), juce::Justification::centredLeft);
    g.setFont(juce::FontOptions(mono, 14.f, juce::Font::plain));
    const int mode = (int) proc.param("sync"); const int fine = juce::roundToInt(proc.param("fine"));
    juce::String s = proc.engine.playingNow.load() ? juce::String::fromUTF8("▶ ") : juce::String::fromUTF8("■ ");
    s << juce::roundToInt(mode == 0 ? proc.param("bpm") : (float) proc.engine.bpmNow.load()) << " BPM  " << NN[(int) proc.param("root")] << (fine ? (fine > 0 ? "+" : "") + juce::String(fine) + "ct" : juce::String())
      << " " << juce::String::fromUTF8(SCALES[(int) proc.param("scale")].name) << (mode == 1 ? "  HOST" : mode == 2 ? "  MIDI-IN" : "") << (proc.engine.susNow.load() ? "  SUS" : "");
    g.drawText(s, in.removeFromTop(18), juce::Justification::centredLeft);
    g.setColour(col::lcdFg.withAlpha(.7f)); g.setFont(juce::FontOptions(12.f)); g.drawText(proc.status, in, juce::Justification::centredLeft);
}
void Scope::pull() {
    auto& f = proc.engine.scopeFifo; int s1, z1, s2, z2; f.prepareToRead(f.getNumReady(), s1, z1, s2, z2);
    auto put = [this](float x) { buf[(size_t) w] = x; w = (w + 1) % (int) buf.size(); };
    for (int i = 0; i < z1; ++i) put(proc.engine.scopeBuf[(size_t) (s1 + i)]); for (int i = 0; i < z2; ++i) put(proc.engine.scopeBuf[(size_t) (s2 + i)]);
    f.finishedRead(z1 + z2); repaint();
}
void Scope::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat(); g.setColour(col::lcdBg); g.fillRoundedRectangle(r, 4.f);
    juce::Path p; const int n = (int) buf.size();
    for (int i = 0; i < n; ++i) { const float x = r.getX() + r.getWidth() * (float) i / (float) (n - 1), y = r.getCentreY() - juce::jlimit(-1.f, 1.f, buf[(size_t) ((w + i) % n)]) * r.getHeight() * .45f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y); }
    g.setColour(col::lcdFg); g.strokePath(p, juce::PathStrokeType(1.3f)); g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 4.f, 2.f);
}

// ---------- diagrama del algoritmo
void AlgView::paint(juce::Graphics& g) {
    const auto& a = ALGS[juce::jlimit(1, 32, proc.patch.alg) - 1];
    int depth[7] {}; float xs[7] {}; bool placed[7] {}; int nextCol = 0;
    std::function<void(int, int)> place = [&](int op, int d) {
        if (placed[op]) { depth[op] = juce::jmax(depth[op], d); return; } placed[op] = true; depth[op] = d;
        if (a.nm[op] == 0) { xs[op] = (float) nextCol++; return; }
        float sx = 0; for (int k = 0; k < a.nm[op]; ++k) { place(a.mods[op][k], d + 1); sx += xs[a.mods[op][k]]; } xs[op] = sx / (float) a.nm[op]; };
    for (int k = 0; k < a.nc; ++k) place(a.car[k], 0);
    int maxD = 0; for (int i = 1; i <= 6; ++i) maxD = juce::jmax(maxD, depth[i]);
    const float W = (float) getWidth(), Hh = (float) getHeight(), bw = 30, bh = 22, colW = (W - 20) / juce::jmax(1, nextCol), rowH = (Hh - 20) / (float) (maxD + 1);
    auto pos = [&](int op) { return juce::Point<float>(10 + colW * (xs[op] + .5f), Hh - 10 - rowH * ((float) depth[op] + .5f)); };
    g.setColour(col::dim);
    for (int i = 1; i <= 6; ++i) for (int k = 0; k < a.nm[i]; ++k) { const auto p1 = pos(a.mods[i][k]), p2 = pos(i); g.drawLine(p1.x, p1.y + bh / 2, p2.x, p2.y - bh / 2, 1.5f); }
    { const auto pf = pos(a.fbF), pt = pos(a.fbT); g.setColour(col::maroon); juce::Path fp;
      fp.startNewSubPath(pf.x + bw / 2, pf.y); fp.lineTo(pf.x + bw / 2 + 8, pf.y); fp.lineTo(pf.x + bw / 2 + 8, pt.y - bh / 2 - 6); fp.lineTo(pt.x, pt.y - bh / 2 - 6); fp.lineTo(pt.x, pt.y - bh / 2);
      g.strokePath(fp, juce::PathStrokeType(1.5f)); }
    for (int i = 1; i <= 6; ++i) { const auto p = pos(i); juce::Rectangle<float> r(p.x - bw / 2, p.y - bh / 2, bw, bh); bool car = false; for (int k = 0; k < a.nc; ++k) if (a.car[k] == i) car = true;
        g.setColour(!proc.patch.ops[i - 1].on ? juce::Colour(0xff3a3530) : car ? col::teal : col::cream); g.fillRoundedRectangle(r, 3);
        g.setColour(car ? juce::Colours::white : juce::Colours::black); g.setFont(juce::FontOptions(13.f, juce::Font::bold)); g.drawText(juce::String(i), r, juce::Justification::centred); }
    g.setColour(col::teal); g.drawLine(10, Hh - 4, W - 10, Hh - 4, 1.f);
}

// ---------- tabla de operadores
static const float OP_HDR = 22;
static float colX(int c, float W) { // c: -3 ON, -2 TIPO, -1 FREC, 0..14 valores, 15 FIJA
    const float fixed = 44 + 44 + 86 + 54, cw = (W - fixed) / 15.f;
    if (c == -3) return 0; if (c == -2) return 44; if (c == -1) return 88; if (c <= 14) return 174 + cw * (float) c; return W - 54; }
bool OpTable::hit(juce::Point<int> p, int& row, int& colI) const {
    const float W = (float) getWidth(), rh = ((float) getHeight() - OP_HDR) / 6.f; row = (int) (((float) p.y - OP_HDR) / rh); if (p.y < OP_HDR || row < 0 || row > 5) return false;
    const float x = (float) p.x; if (x < 44) colI = -3; else if (x < 88) colI = -2; else if (x < 174) colI = -1; else if (x >= W - 54) colI = 15; else colI = juce::jlimit(0, 14, (int) ((x - 174) / ((W - 228) / 15.f)));
    return true;
}
void OpTable::paint(juce::Graphics& g) {
    const float W = (float) getWidth(), rh = ((float) getHeight() - OP_HDR) / 6.f; const auto& a = ALGS[juce::jlimit(1, 32, proc.patch.alg) - 1];
    g.setColour(col::dim); g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText("OP", juce::Rectangle<float>(0, 0, 44, OP_HDR), juce::Justification::centred); g.drawText("TIPO", juce::Rectangle<float>(44, 0, 44, OP_HDR), juce::Justification::centred);
    g.drawText("FREC", juce::Rectangle<float>(88, 0, 86, OP_HDR), juce::Justification::centred); g.drawText("FIJA", juce::Rectangle<float>(W - 54, 0, 54, OP_HDR), juce::Justification::centred);
    const float cw = (W - 228) / 15.f; for (int k = 0; k < 15; ++k) g.drawText(COLN[k], juce::Rectangle<float>(colX(k, W), 0, cw, OP_HDR), juce::Justification::centred);
    const auto mono = juce::Font::getDefaultMonospacedFontName();
    for (int i = 0; i < 6; ++i) {
        const auto& o = proc.patch.ops[i]; const float y = OP_HDR + rh * (float) i; bool car = false; for (int k = 0; k < a.nc; ++k) if (a.car[k] == i + 1) car = true;
        auto cell = [&](float x, float w) { return juce::Rectangle<float>(x, y, w, rh).reduced(1.5f); };
        g.setColour(o.on ? col::maroon : juce::Colour(0xff3c3530)); g.fillRoundedRectangle(cell(0, 44), 3); g.setColour(juce::Colours::white); g.setFont(juce::FontOptions(14.f, juce::Font::bold)); g.drawText(juce::String(i + 1), cell(0, 44), juce::Justification::centred);
        g.setColour(car ? col::teal : col::cell2); g.fillRoundedRectangle(cell(44, 44), 3); g.setColour(car ? juce::Colours::white : col::dim); g.setFont(juce::FontOptions(11.f, juce::Font::bold));
        g.drawText(car ? "PORT" : "MOD", cell(44, 44), juce::Justification::centred);
        const juce::String fr = o.fx ? juce::String(std::pow(10.0, o.c % 4) * std::pow(10.0, o.f / 100.0), 1) + " Hz" : "x" + juce::String((o.c == 0 ? .5 : o.c) * (1 + o.f / 100.0), 2);
        g.setColour(col::lcdBg); g.fillRoundedRectangle(cell(88, 86), 3); g.setColour(col::lcdFg); g.setFont(juce::FontOptions(mono, 13.f, juce::Font::bold)); g.drawText(fr, cell(88, 86), juce::Justification::centred);
        for (int k = 0; k < 15; ++k) { auto& op = const_cast<Op&>(o); const int v = opVal(op, k); const auto r = cell(colX(k, W), cw);
            g.setColour((dragRow == i && dragCol == k) ? col::cell2.brighter(.3f) : (k >= 4 && k < 12 ? col::cell2 : col::cell)); g.fillRoundedRectangle(r, 3);
            if (k == 3 || (k >= 8 && k < 12)) { g.setColour(col::teal.withAlpha(.35f)); g.fillRoundedRectangle(r.withWidth(r.getWidth() * (float) v / 99.f), 3); }
            g.setColour(o.on ? col::text : col::dim); g.setFont(juce::FontOptions(mono, 13.f, juce::Font::plain)); g.drawText(juce::String(v), r, juce::Justification::centred); }
        g.setColour(o.fx ? col::maroon : col::cell); g.fillRoundedRectangle(cell(W - 54, 54), 3); g.setColour(col::text); g.setFont(juce::FontOptions(12.f, juce::Font::bold)); g.drawText(o.fx ? "SI" : "NO", cell(W - 54, 54), juce::Justification::centred);
    }
}
void OpTable::mouseDown(const juce::MouseEvent& e) {
    int r, c; if (!hit(e.getPosition(), r, c)) return; auto& o = proc.patch.ops[r];
    if (c == -3) { o.on = o.on ? 0 : 1; proc.patchChanged(); repaint(); getParentComponent()->repaint(); return; }
    if (c == 15) { o.fx = o.fx ? 0 : 1; proc.patchChanged(); repaint(); return; }
    if (c >= 0) { dragRow = r; dragCol = c; startV = opVal(o, c); startY = e.y; }
}
void OpTable::mouseDrag(const juce::MouseEvent& e) {
    if (dragRow < 0) return; auto& o = proc.patch.ops[dragRow]; const float range = (float) (COLMAX[dragCol] - COLMIN[dragCol]);
    const int v = juce::jlimit(COLMIN[dragCol], COLMAX[dragCol], startV + (int) std::round((float) (startY - e.y) / (e.mods.isShiftDown() ? 12.f : juce::jmax(2.f, 160.f / range))));
    if (v != opVal(o, dragCol)) { opVal(o, dragCol) = v; proc.patchChanged(); repaint(); }
}
void OpTable::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) {
    int r, c; if (!hit(e.getPosition(), r, c) || c < 0 || c > 14) return; auto& o = proc.patch.ops[r];
    opVal(o, c) = juce::jlimit(COLMIN[c], COLMAX[c], opVal(o, c) + (w.deltaY > 0 ? 1 : -1)); proc.patchChanged(); repaint();
}
void OpTable::mouseDoubleClick(const juce::MouseEvent& e) {
    int r, c; if (!hit(e.getPosition(), r, c) || c < 0 || c > 14) return; const int* d = VOICES[0].ops[r];
    const int map[15] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 }; opVal(proc.patch.ops[r], c) = d[map[c]]; proc.patchChanged(); repaint();
}

// ---------- rejilla del secuenciador
void SeqGrid::paint(juce::Graphics& g) {
    auto& p = ed.proc; const Params P = p.params(); const float rh = (float) getHeight() / (ROWS + 2), cw = ((float) getWidth() - LABEL_W) / 16.f;
    const int L = p.engine.seq.len, now = p.engine.uiStep.load(); const int sl = SCALES[P.scale].n;
    for (int r = 0; r < ROWS + 2; ++r) {
        const float y = (float) r * rh; const int deg = ROWS - 1 - r;
        g.setColour(col::dim); g.setFont(juce::FontOptions(11.f, juce::Font::bold));
        if (r < ROWS) { const int m = p.engine.degNote(deg, P); g.setColour(deg % sl == 0 ? col::cream : col::dim); g.drawText(juce::String(NN[m % 12]) + juce::String(m / 12 - 1), juce::Rectangle<float>(0, y, LABEL_W - 6, rh), juce::Justification::centredRight); }
        else g.drawText(r == ROWS ? "VEL" : "DUR", juce::Rectangle<float>(0, y, LABEL_W - 6, rh), juce::Justification::centredRight);
        for (int i = 0; i < 16; ++i) {
            const int idx = ed.page * 16 + i; auto c = juce::Rectangle<float>(LABEL_W + (float) i * cw, y, cw, rh).reduced(1.2f); const bool out = idx >= L;
            if (r < ROWS) { const bool on = p.engine.seq.d[idx] == deg;
                g.setColour(on ? col::teal : (deg % sl == 0 ? col::cell2 : ((i / 4) % 2 ? col::cell : col::cell.darker(.15f)))); g.fillRoundedRectangle(c, 2.5f);
                if (on && p.engine.seq.v[idx] >= .95f) { g.setColour(col::cream); g.drawRoundedRectangle(c, 2.5f, 1.2f); } }
            else if (r == ROWS) { g.setColour(col::cell); g.fillRoundedRectangle(c, 2.5f); const float v = p.engine.seq.v[idx]; g.setColour(col::maroon); g.fillRoundedRectangle(c.withTrimmedTop(c.getHeight() * (1.f - v)), 2.5f); }
            else { g.setColour(col::cell); g.fillRoundedRectangle(c, 2.5f); const float gg = p.engine.seq.g[idx]; g.setColour(col::teal.withAlpha(.7f));
                g.fillRoundedRectangle(c.withWidth(c.getWidth() * juce::jmin(1.f, gg / 1.6f)), 2.5f); if (gg >= 1.6f) { g.setColour(col::text); g.drawText(juce::String::fromUTF8("∞"), c, juce::Justification::centred); } }
            if (idx == now && r < ROWS) { g.setColour(juce::Colours::white.withAlpha(.18f)); g.fillRoundedRectangle(c, 2.5f); }
            if (out) { g.setColour(juce::Colours::black.withAlpha(.7f)); g.fillRoundedRectangle(c, 2.5f); }
        }
    }
}
void SeqGrid::mouseDown(const juce::MouseEvent& e) {
    auto& p = ed.proc; const float rh = (float) getHeight() / (ROWS + 2), cw = ((float) getWidth() - LABEL_W) / 16.f;
    const int r = (int) ((float) e.y / rh), i = (int) (((float) e.x - LABEL_W) / cw); if (i < 0 || i > 15 || r < 0 || r >= ROWS + 2) return;
    const int idx = ed.page * 16 + i; if (idx >= p.engine.seq.len) return; p.snapshot(); auto& S = p.engine.seq;
    if (r < ROWS) { const int deg = ROWS - 1 - r; S.d[idx] = S.d[idx] == deg ? -1 : deg;
        if (S.d[idx] >= 0 && !p.engine.playingNow.load()) { const int m = p.engine.degNote(deg, p.params()); ed.noteOn(m, S.v[idx]); juce::Timer::callAfterDelay(250, [&ed = ed, m] { ed.noteOff(m); }); } }
    else if (r == ROWS) { const float v = S.v[idx]; S.v[idx] = v < .6f ? .75f : v < .9f ? 1.f : .45f; }
    else { const float gg = S.g[idx]; S.g[idx] = gg < .45f ? .6f : gg < .8f ? 1.f : gg < 1.3f ? 1.6f : .3f; }
    repaint();
}

// ---------- teclado
static const int WH[7] = { 0, 2, 4, 5, 7, 9, 11 };
static bool isWhite(int n) { const int pc = n % 12; for (int w : WH) if (w == pc) return true; return false; }
static juce::Rectangle<float> keyRect(int n, float W, float H) {
    const float ww = W / 15.f; int wi = 0; for (int k = 0; k < n; ++k) if (isWhite(k)) ++wi;
    if (isWhite(n)) return { (float) wi * ww, 0, ww - 2, H };
    return { (float) wi * ww - ww * .32f, 0, ww * .62f, H * .6f };
}
int Piano::keyAt(juce::Point<float> p) const {
    for (int n = 0; n <= 24; ++n) if (!isWhite(n) && keyRect(n, (float) getWidth(), (float) getHeight()).contains(p)) return n;
    for (int n = 0; n <= 24; ++n) if (isWhite(n) && keyRect(n, (float) getWidth(), (float) getHeight()).contains(p)) return n;
    return -1;
}
void Piano::paint(juce::Graphics& g) {
    const float W = (float) getWidth(), H = (float) getHeight(); const int base = 12 * (ed.proc.kOct + 1);
    auto isDown = [&](int n) { const int m = base + n; return m >= 0 && m < 128 && (ed.proc.engine.heldMask[m / 32].load() >> (m % 32) & 1); };
    for (int pass = 0; pass < 2; ++pass) for (int n = 0; n <= 24; ++n) { if (isWhite(n) != (pass == 0)) continue; auto r = keyRect(n, W, H); const bool d = isDown(n);
        if (pass == 0) { g.setColour(d ? col::teal.brighter(.4f) : col::cream); g.fillRoundedRectangle(r, 3); g.setColour(juce::Colours::black.withAlpha(.5f)); g.drawRoundedRectangle(r, 3, 1); }
        else { g.setColour(d ? col::teal : juce::Colour(0xff15120f)); g.fillRoundedRectangle(r, 2); }
        if (n < 17) { g.setColour(pass == 0 ? juce::Colours::black.withAlpha(.5f) : col::dim); g.setFont(juce::FontOptions(11.f, juce::Font::bold));
            g.drawText(n == 16 ? juce::String::fromUTF8("Ñ") : juce::String::charToString((juce::juce_wchar) PC[n]).toUpperCase(), r.removeFromBottom(18), juce::Justification::centred); } }
}
void Piano::mouseDown(const juce::MouseEvent& e) { down = keyAt(e.position); if (down >= 0) ed.noteOn(12 * (ed.proc.kOct + 1) + down, .8f); }
void Piano::mouseUp(const juce::MouseEvent&) { if (down >= 0) ed.noteOff(12 * (ed.proc.kOct + 1) + down); down = -1; }

// ---------- editor
CristalEditor::CristalEditor(CristalProcessor& p) : AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&look); addAndMakeVisible(content);
    auto P = [this](const char* key, const char* t) { auto* x = panels.add(new Panel(juce::String::fromUTF8(t))); content.addAndMakeVisible(x); C[key] = x; };
    P("alg", "ALGORITMO"); P("mac", "MACROS Y LFO"); P("ped", "EFECTOS"); P("ops", "OPERADORES"); P("seq", "SECUENCIADOR DE MELODÍAS"); P("key", "TECLADO"); P("tun", "AFINACIÓN AL DRONE");
    auto K = [this](const char* id, const char* l) { auto* k = pknobs.add(new PKnob(proc.apvts, id, juce::String::fromUTF8(l))); content.addAndMakeVisible(k); C[id] = k; };
    for (auto [id, l] : std::vector<std::pair<const char*, const char*>> { { "mbr", "BRILLO" }, { "mdec", "DECAY" }, { "msus", "SUSTAIN" }, { "vol", "VOLUMEN" },
            { "chR", "VEL" }, { "chD", "PROF" }, { "chM", "MEZCLA" }, { "dlT", "TIEMPO" }, { "dlF", "REPET." }, { "dlM", "MEZCLA " }, { "rvS", "TAMAÑO" }, { "rvT", "TONO" }, { "rvM", "MEZCLA  " },
            { "bpm", "TEMPO" }, { "swing", "SWING" }, { "prob", "PROBAB." }, { "evo", "EVOLUCIÓN" }, { "hum", "HUMANIZAR" }, { "fine", "FINO" } }) K(id, l);
    auto V = [this](const char* key, const char* l, int mx, std::function<int()> g, std::function<void(int)> s, int d) { auto* k = vknobs.add(new VKnob(juce::String::fromUTF8(l), mx, g, s, d)); content.addAndMakeVisible(k); C[key] = k; };
    V("spd", "LFO VEL", 99, [this] { return proc.patch.spd; }, [this](int v) { proc.patch.spd = v; proc.patchChanged(); }, 35);
    V("dly", "LFO RETAR", 99, [this] { return proc.patch.dly; }, [this](int v) { proc.patch.dly = v; proc.patchChanged(); }, 0);
    V("pmd", "PMD", 99, [this] { return proc.patch.pmd; }, [this](int v) { proc.patch.pmd = v; proc.patchChanged(); }, 3);
    V("amd", "AMD", 99, [this] { return proc.patch.amd; }, [this](int v) { proc.patch.amd = v; proc.patchChanged(); }, 0);
    V("pms", "PMS", 7, [this] { return proc.patch.pms; }, [this](int v) { proc.patch.pms = v; proc.patchChanged(); }, 3);
    // combos
    for (int i = 0; i < proc.getNumPrograms(); ++i) voiceBox.addItem(proc.getProgramName(i), i + 1);
    voiceBox.onChange = [this] { const int i = voiceBox.getSelectedItemIndex(); if (i >= 0 && i != proc.currentVoice) { proc.loadVoice(i); refreshAll(); } };
    prevB.onClick = [this] { proc.loadVoice((proc.currentVoice + NUM_VOICES - 1) % NUM_VOICES); refreshAll(); }; nextB.onClick = [this] { proc.loadVoice((proc.currentVoice + 1) % NUM_VOICES); refreshAll(); };
    lfoBox.addItemList({ juce::String::fromUTF8("Triángulo"), juce::String::fromUTF8("Sierra ↓"), juce::String::fromUTF8("Sierra ↑"), "Cuadrada", "Seno", "S&H" }, 1);
    lfoBox.onChange = [this] { proc.patch.wave = lfoBox.getSelectedItemIndex(); proc.patchChanged(); };
    patBox.setTextWhenNothingSelected(juce::String::fromUTF8("Patrones…")); for (int i = 0; i < NUM_PATTERNS; ++i) patBox.addItem(juce::String::fromUTF8(PATTERNS[i].name), i + 1);
    patBox.onChange = [this] { const int i = patBox.getSelectedItemIndex(); if (i >= 0) { proc.loadPattern(i); page = 0; patBox.setSelectedId(0, juce::dontSendNotification); refreshAll(); } };
    auto attachC = [this](juce::ComboBox& b, const char* id) { if (auto* pc = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(id))) b.addItemList(pc->choices, 1);
        cAtt.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, id, b)); };
    attachC(scaleBox, "scale"); attachC(rootBox, "root"); attachC(divBox, "div"); attachC(syncBox, "sync"); attachC(modeBox, "midiMode");
    styleBox.addItemList({ "Arpegio", "Cascada", "Ostinato minimalista", "Destellos", "Aleatorio" }, 1); styleBox.setSelectedItemIndex(0, juce::dontSendNotification);
    // botones
    auto attachB = [this](juce::TextButton& b, const char* id, juce::uint32 accent) { b.setClickingTogglesState(true); b.getProperties().set("accent", (juce::int64) accent);
        bAtt.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, id, b)); };
    attachB(dacB, "dac", 0xff9b2f45); attachB(chB, "chOn", 0xff2f8f8a); attachB(dlB, "dlOn", 0xff2f8f8a); attachB(rvB, "rvOn", 0xff2f8f8a);
    attachB(runB, "run", 0xff2e9a48); attachB(clkB, "clockOut", 0xff9b2f45); attachB(folB, "follow", 0xff2f8f8a);
    panicB.onClick = [this] { proc.engine.panicReq = true; };
    algDn.onClick = [this] { proc.patch.alg = juce::jmax(1, proc.patch.alg - 1); proc.patchChanged(); refreshAll(); }; algUp.onClick = [this] { proc.patch.alg = juce::jmin(32, proc.patch.alg + 1); proc.patchChanged(); refreshAll(); };
    fbDn.onClick = [this] { proc.patch.fb = juce::jmax(0, proc.patch.fb - 1); proc.patchChanged(); refreshAll(); }; fbUp.onClick = [this] { proc.patch.fb = juce::jmin(7, proc.patch.fb + 1); proc.patchChanged(); refreshAll(); };
    ocDn.onClick = [this] { proc.setParam("oct", juce::jmax(0.f, proc.param("oct") - 1)); refreshAll(); }; ocUp.onClick = [this] { proc.setParam("oct", juce::jmin(4.f, proc.param("oct") + 1)); refreshAll(); };
    lnDn.onClick = [this] { proc.engine.seq.len = juce::jmax(1, proc.engine.seq.len - 1); if (proc.engine.seq.len <= 16) page = 0; refreshAll(); };
    lnUp.onClick = [this] { proc.engine.seq.len = juce::jmin(MAXSTEPS, proc.engine.seq.len + 1); refreshAll(); };
    pg1.onClick = [this] { page = 0; refreshAll(); }; pg2.onClick = [this] { if (proc.engine.seq.len > 16) page = 1; refreshAll(); };
    genB.onClick = [this] { proc.generate(styleBox.getSelectedItemIndex()); refreshAll(); }; mutB.onClick = [this] { proc.mutate(); refreshAll(); };
    clrB.onClick = [this] { proc.clearSeq(); refreshAll(); }; undoB.onClick = [this] { proc.undo(); refreshAll(); };
    genB.getProperties().set("accent", (juce::int64) 0xff2f8f8a); genB.setToggleState(true, juce::dontSendNotification);
    kDn.onClick = [this] { proc.kOct = juce::jmax(1, proc.kOct - 1); refreshAll(); }; kUp.onClick = [this] { proc.kOct = juce::jmin(6, proc.kOct + 1); refreshAll(); };
    susB.setClickingTogglesState(true); susB.getProperties().set("accent", (juce::int64) 0xff2f8f8a); susB.onClick = [this] { proc.engine.sustainUi = susB.getToggleState(); };
    hzEd.setInputRestrictions(8, "0123456789.,"); hzEd.setTextToShowWhenEmpty("Hz del drone", col::dim); hzEd.setJustification(juce::Justification::centred);
    hzEd.onReturnKey = [this] { proc.tuneToHz(hzEd.getText().replace(",", ".").getDoubleValue()); refreshAll(); };
    hzB.onClick = [this] { proc.tuneToHz(hzEd.getText().replace(",", ".").getDoubleValue()); refreshAll(); };
    fine0.onClick = [this] { proc.setFine(0); refreshAll(); };
    for (auto* l : { &algV, &fbV, &ocV, &lnV, &kV, &hzLbl }) { l->setJustificationType(juce::Justification::centred); l->setFont(juce::FontOptions(15.f, juce::Font::bold)); content.addAndMakeVisible(l); }
    hzLbl.setFont(juce::FontOptions(13.f)); hzLbl.setColour(juce::Label::textColourId, col::dim);
    hzLbl.setText(juce::String::fromUTF8("Activa Seguir Lirio-8 y pulsa AFINAR CRISTAL en el Lirio-8 (MIDI CC102/103, canal 16)"), juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &voiceBox, &lfoBox, &patBox, &scaleBox, &rootBox, &divBox, &syncBox, &styleBox, &modeBox, &prevB, &nextB, &dacB, &panicB, &algDn, &algUp, &fbDn, &fbUp,
            &chB, &dlB, &rvB, &runB, &clkB, &ocDn, &ocUp, &lnDn, &lnUp, &pg1, &pg2, &genB, &mutB, &clrB, &undoB, &kDn, &kUp, &susB, &folB, &hzB, &fine0, &lcd, &scope, &alg, &ops, &grid, &piano }) {
        content.addAndMakeVisible(c); c->setWantsKeyboardFocus(false); }
    content.addAndMakeVisible(hzEd);
    setWantsKeyboardFocus(true);
    setResizable(true, true); setResizeLimits(W / 2, H / 2, W * 2, H * 2); if (auto* c = getConstrainer()) c->setFixedAspectRatio((double) W / (double) H);
    setSize(W, H); refreshAll(); startTimerHz(30);
    juce::MessageManager::callAsync([sp = juce::Component::SafePointer<CristalEditor>(this)] { if (sp) sp->grabKeyboardFocus(); });
}
CristalEditor::~CristalEditor() { stopTimer(); setLookAndFeel(nullptr); }

void CristalEditor::refreshAll() {
    voiceBox.setSelectedItemIndex(proc.currentVoice, juce::dontSendNotification); lfoBox.setSelectedItemIndex(proc.patch.wave, juce::dontSendNotification);
    algV.setText(juce::String(proc.patch.alg), juce::dontSendNotification); fbV.setText(juce::String(proc.patch.fb), juce::dontSendNotification);
    ocV.setText(juce::String(2 + (int) proc.param("oct")), juce::dontSendNotification); lnV.setText(juce::String(proc.engine.seq.len.load()), juce::dontSendNotification);
    kV.setText(juce::String(proc.kOct), juce::dontSendNotification);
    pg1.setToggleState(page == 0, juce::dontSendNotification); pg2.setToggleState(page == 1, juce::dontSendNotification); pg2.setEnabled(proc.engine.seq.len > 16);
    for (auto* k : vknobs) k->refresh();
    lcd.repaint(); alg.repaint(); ops.repaint(); grid.repaint(); piano.repaint();
}

void CristalEditor::timerCallback() {
    scope.pull(); lcd.repaint(); piano.repaint();
    static int lastStep = -2; const int s = proc.engine.uiStep.load(); if (s != lastStep) { lastStep = s; grid.repaint(); }
    if (proc.uiRefresh.exchange(false) || proc.engine.seqChanged.exchange(false)) refreshAll();
    susB.setToggleState(proc.engine.susNow.load(), juce::dontSendNotification);
}

bool CristalEditor::keyPressed(const juce::KeyPress& k) {
    if (hzEd.hasKeyboardFocus(true)) return false;
    if (k.getKeyCode() == juce::KeyPress::spaceKey) { proc.setParam("run", proc.param("run") > .5f ? 0.f : 1.f); return true; }
    const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase(k.getTextCharacter());
    if (ch == 'z') { proc.kOct = juce::jmax(1, proc.kOct - 1); refreshAll(); return true; }
    if (ch == 'x') { proc.kOct = juce::jmin(6, proc.kOct + 1); refreshAll(); return true; }
    for (int n = 0; n < 17; ++n) if (ch == (juce::juce_wchar) PC[n]) return true;
    if (ch == 0xf1 || ch == 0xd1) return true;
    return false;
}
bool CristalEditor::keyStateChanged(bool) {
    if (hzEd.hasKeyboardFocus(true)) return false;
    bool used = false; const int base = 12 * (proc.kOct + 1);
    for (int n = 0; n < 17; ++n) { const char c = PC[n]; const bool d = juce::KeyPress::isKeyCurrentlyDown(c) || (c >= 'a' && c <= 'z' && juce::KeyPress::isKeyCurrentlyDown(c - 32));
        if (d != kd[n]) { kd[n] = d; if (d) noteOn(base + n, juce::ModifierKeys::getCurrentModifiers().isShiftDown() ? 1.f : .8f); else noteOff(base + n); used = true; } }
    return used;
}

void CristalEditor::paint(juce::Graphics& g) {
    g.fillAll(col::bg); g.addTransform(juce::AffineTransform::scale((float) getWidth() / (float) W));
    g.setColour(col::cream); g.setFont(juce::FontOptions(32.f, juce::Font::bold)); g.drawText("CRISTAL", 20, 6, 170, 38, juce::Justification::centredLeft);
    g.setColour(col::maroon); g.drawText("FM-6", 168, 6, 100, 38, juce::Justification::centredLeft);
    g.setColour(col::dim); g.setFont(juce::FontOptions(11.f)); g.drawText(juce::String::fromUTF8("SINTETIZADOR FM · 6 OPERADORES · 32 ALGORITMOS"), 22, 44, 320, 14, juce::Justification::centredLeft);
    g.drawText("VOZ", 330, 2, 60, 14, juce::Justification::centredLeft);
    // franja de colores del panel
    g.setColour(col::maroon); g.fillRect(0, 70, W, 3); g.setColour(col::teal); g.fillRect(0, 73, W, 2);
    g.setColour(col::dim); g.setFont(juce::FontOptions(11.f));
    g.drawText(juce::String::fromUTF8("Teclado: A W S E D F T G Y H U J K O L P Ñ = notas · Z/X octava · Mayús = fuerte · espacio RUN"), 20, H - 15, 900, 13, juce::Justification::centredLeft);
}

void CristalEditor::resized() {
    content.setBounds(0, 0, W, H); content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W));
    auto at = [this](const char* id, int x, int y, int w, int h) { if (auto* c = C[id]) c->setBounds(x, y, w, h); };
    // cabecera
    voiceBox.setBounds(330, 18, 260, 30); prevB.setBounds(594, 18, 30, 30); nextB.setBounds(628, 18, 30, 30);
    dacB.setBounds(672, 18, 110, 30); panicB.setBounds(788, 18, 80, 30);
    lcd.setBounds(880, 6, 320, 62); scope.setBounds(1208, 6, 142, 62);
    // fila 1
    at("alg", 10, 82, 290, 222); algDn.setBounds(110, 88, 26, 22); algV.setBounds(136, 88, 36, 22); algUp.setBounds(172, 88, 26, 22);
    alg.setBounds(20, 116, 270, 150); fbDn.setBounds(110, 274, 26, 22); fbV.setBounds(136, 274, 36, 22); fbUp.setBounds(172, 274, 26, 22);
    at("mac", 310, 82, 480, 222);
    { int x = 322; for (auto id : { "mbr", "mdec", "msus", "vol" }) { at(id, x, 106, 70, 94); x += 72; } lfoBox.setBounds(612, 128, 166, 28); }
    { int x = 322; for (auto id : { "spd", "dly", "pmd", "amd", "pms" }) { at(id, x, 204, 70, 94); x += 72; } }
    at("ped", 800, 82, 550, 222);
    { const char* g[3][3] = { { "chR", "chD", "chM" }, { "dlT", "dlF", "dlM" }, { "rvS", "rvT", "rvM" } }; juce::TextButton* b[3] = { &chB, &dlB, &rvB };
      for (int k = 0; k < 3; ++k) { const int gx = 812 + k * 180; b[k]->setBounds(gx, 110, 168, 28); for (int j = 0; j < 3; ++j) at(g[k][j], gx + j * 56, 150, 56, 94); } }
    // fila 2
    at("ops", 10, 312, 1340, 214); ops.setBounds(20, 338, 1320, 180);
    // fila 3
    at("seq", 10, 534, 1340, 268);
    { int x = 20; for (auto id : { "bpm", "swing", "prob", "evo", "hum" }) { at(id, x, 556, 76, 94); x += 78; } }
    runB.setBounds(414, 560, 140, 44); clkB.setBounds(414, 610, 140, 30);
    patBox.setBounds(20, 656, 176, 28); scaleBox.setBounds(200, 656, 170, 28); rootBox.setBounds(374, 656, 110, 28); divBox.setBounds(488, 656, 76, 28);
    ocDn.setBounds(20, 690, 26, 28); ocV.setBounds(46, 690, 34, 28); ocUp.setBounds(80, 690, 26, 28);
    lnDn.setBounds(116, 690, 26, 28); lnV.setBounds(142, 690, 34, 28); lnUp.setBounds(176, 690, 26, 28);
    pg1.setBounds(212, 690, 64, 28); pg2.setBounds(280, 690, 64, 28); syncBox.setBounds(352, 690, 212, 28);
    styleBox.setBounds(20, 726, 176, 28); genB.setBounds(200, 726, 96, 28); mutB.setBounds(300, 726, 84, 28); clrB.setBounds(388, 726, 84, 28); undoB.setBounds(476, 726, 88, 28);
    modeBox.setBounds(20, 762, 260, 28);
    grid.setBounds(580, 548, 760, 246);
    // fila 4
    at("key", 10, 810, 900, 156); piano.setBounds(20, 836, 780, 122);
    kDn.setBounds(810, 840, 28, 28); kV.setBounds(838, 840, 34, 28); kUp.setBounds(872, 840, 28, 28); susB.setBounds(810, 880, 90, 70);
    at("tun", 920, 810, 430, 156);
    at("fine", 932, 834, 76, 94); fine0.setBounds(932, 930, 76, 26);
    hzEd.setBounds(1020, 840, 150, 30); hzB.setBounds(1176, 840, 80, 30); folB.setBounds(1020, 878, 236, 30);
    hzLbl.setBounds(1018, 914, 326, 44); hzLbl.setMinimumHorizontalScale(.6f);
}
