#include "PluginEditor.h"
#include "Presets.h"
using namespace pkui;
using namespace perk;

namespace col {
    const juce::Colour bg(0xff121415), plate(0xff26292b), plate2(0xff17191a), edge(0xff3c4043), text(0xffe8e6e1), dim(0xffa9adb0),
                       red(0xffd83a24), amber(0xffffb02e), lockC(0xffbfd6ff), lcdBg(0xff0d1a2c), lcdFg(0xffdce9ff), cell(0xff3a3e41), cell2(0xff4a4f52);
}
static const char* const KEYS = "1234qwerasdfzxcv";
static const char* const PAGES[4] = { u8"SÍNTESIS", "EFECTOS", "RUTA", "MASTER" };
static const char* const SHAPES[4] = { "SEN", "TRI", "CUA", "AZAR" };
static const int ECHO_DIV[8] = { 1, 2, 3, 4, 6, 8, 12, 16 };

// ---------- aspecto
Look::Look() {
    setColour(juce::ComboBox::backgroundColourId, col::plate2); setColour(juce::ComboBox::textColourId, col::text);
    setColour(juce::ComboBox::outlineColourId, col::edge); setColour(juce::ComboBox::arrowColourId, col::red);
    setColour(juce::PopupMenu::backgroundColourId, col::plate2); setColour(juce::PopupMenu::textColourId, col::text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, col::red); setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour(juce::TextButton::textColourOffId, col::text); setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    setColour(juce::BubbleComponent::backgroundColourId, col::lcdBg); setColour(juce::TooltipWindow::textColourId, col::lcdFg);
}
void Look::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    const auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(2.f);
    const float r = juce::jmin(b.getWidth(), b.getHeight()) * .5f; const auto c = b.getCentre(); const float ang = a0 + pos * (a1 - a0);
    const bool locked = (bool) s.getProperties()["locked"];
    juce::Path bgArc; bgArc.addCentredArc(c.x, c.y, r - 2, r - 2, 0, a0, a1, true); g.setColour(juce::Colour(0xff0a0b0c)); g.strokePath(bgArc, juce::PathStrokeType(3.f));
    juce::Path arc; arc.addCentredArc(c.x, c.y, r - 2, r - 2, 0, a0, ang, true); g.setColour(locked ? col::lockC : col::red); g.strokePath(arc, juce::PathStrokeType(3.f));
    const float kr = r - 7;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff55595c), c.x - kr * .5f, c.y - kr * .7f, juce::Colour(0xff1a1c1d), c.x + kr * .6f, c.y + kr, true));
    g.fillEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2); g.setColour(juce::Colours::black); g.drawEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2, 1.f);
    g.setColour(col::text); g.drawLine(c.x + std::sin(ang) * kr * .25f, c.y - std::cos(ang) * kr * .25f, c.x + std::sin(ang) * kr * .9f, c.y - std::cos(ang) * kr * .9f, 2.2f);
}
void Look::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(1.f); const bool on = b.getToggleState();
    const auto c = b.getProperties()["accent"].isVoid() ? col::red : juce::Colour((juce::uint32) (juce::int64) b.getProperties()["accent"]);
    g.setGradientFill(juce::ColourGradient(on ? c : juce::Colour(0xff4a4e51), 0, r.getY(), on ? c.darker(.5f) : juce::Colour(0xff2b2e30), 0, r.getBottom(), false));
    g.fillRoundedRectangle(r, 4.f); if (over) { g.setColour(juce::Colours::white.withAlpha(.07f)); g.fillRoundedRectangle(r, 4.f); }
    g.setColour(juce::Colours::black.withAlpha(down ? .9f : .6f)); g.drawRoundedRectangle(r, 4.f, 1.f);
}
void Look::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) {
    auto r = juce::Rectangle<float>(0, 0, (float) w, (float) h); g.setColour(col::plate2); g.fillRoundedRectangle(r, 4.f);
    g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 4.f, 1.f);
    juce::Path p; const float ax = (float) w - 11, ay = (float) h * .5f; p.addTriangle(ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3); g.setColour(col::red); g.fillPath(p);
}

static void setupRotary(juce::Slider& s) {
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true); s.setMouseDragSensitivity(200);
}
Enc::Enc() { setupRotary(s); s.setRange(0, 1); s.onValueChange = [this] { if (set) set((float) s.getValue()); }; s.setDoubleClickReturnValue(false, 0);
    s.onDragStart = [] {}; addAndMakeVisible(s); }
void Enc::resized() { s.setBounds(getLocalBounds().withTrimmedBottom(30)); }
void Enc::paint(juce::Graphics& g) {
    auto b = getLocalBounds(); auto v = b.removeFromBottom(30);
    g.setColour(locked ? col::lockC : col::text); g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.drawFittedText(label, v.removeFromTop(15), juce::Justification::centred, 1, .7f);
    g.setColour(col::dim); g.setFont(juce::FontOptions(11.f)); g.drawFittedText(text, v, juce::Justification::centred, 1, .7f);
}
PKnob::PKnob(juce::AudioProcessorValueTreeState& st, const juce::String& id, const juce::String& l, bool bg) : label(l), big(bg) {
    setupRotary(s); s.setPopupDisplayEnabled(true, true, nullptr); addAndMakeVisible(s);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(st, id, s);
    s.setDoubleClickReturnValue(true, (double) st.getParameterRange(id).convertFrom0to1(st.getParameter(id)->getDefaultValue()));
}
void PKnob::resized() { s.setBounds(getLocalBounds().withTrimmedBottom(30)); }
void PKnob::paint(juce::Graphics& g) {
    auto v = getLocalBounds().removeFromBottom(30);
    g.setColour(col::text); g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.drawFittedText(label, v.removeFromTop(15), juce::Justification::centred, 1, .7f);
    g.setColour(col::dim); g.setFont(juce::FontOptions(11.f)); g.drawFittedText(s.getTextFromValue(s.getValue()), v, juce::Justification::centred, 1, .7f);
}
void Panel::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(.5f);
    g.setGradientFill(juce::ColourGradient(col::plate, 0, r.getY(), col::plate2, 0, r.getBottom(), false)); g.fillRoundedRectangle(r, 10.f);
    juce::Random rr(3); g.setColour(juce::Colours::white.withAlpha(.02f)); for (int i = 0; i < 80; ++i) g.drawHorizontalLine((int) (r.getY() + rr.nextFloat() * r.getHeight()), r.getX() + 6, r.getRight() - 6);
    g.setColour(juce::Colours::white.withAlpha(.13f)); g.drawHorizontalLine((int) r.getY() + 1, r.getX() + 10, r.getRight() - 10);
    g.setColour(juce::Colours::black.withAlpha(.7f)); g.drawRoundedRectangle(r, 10.f, 1.2f);
    g.setColour(col::dim); g.setFont(juce::FontOptions(12.f, juce::Font::bold)); g.drawText(title, r.reduced(14, 6).removeFromTop(16), juce::Justification::centredLeft);
}

// ---------- pantalla
void Lcd::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat(); auto& p = ed.proc; const int t = ed.cur;
    g.setColour(col::lcdBg); g.fillRoundedRectangle(r, 6.f); g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 6.f, 1.5f);
    const auto mono = juce::Font::getDefaultMonospacedFontName(); auto in = r.reduced(10, 6);
    g.setColour(col::lcdFg); g.setFont(juce::FontOptions(mono, 16.f, juce::Font::bold));
    auto row1 = in.removeFromTop(20);
    g.drawText("T" + juce::String(t + 1).paddedLeft('0', 2) + " " + p.names[t], row1, juce::Justification::centredLeft);
    g.drawText(juce::String(juce::roundToInt(p.param("sync") < .5f ? p.param("bpm") : (float) p.engine.bpmNow.load())) + " BPM", row1, juce::Justification::centredRight);
    g.setFont(juce::FontOptions(mono, 13.f, juce::Font::plain)); auto row2 = in.removeFromTop(18);
    g.drawText(juce::String::fromUTF8(MACH_NAME[p.kit.mach[t].load()]), row2, juce::Justification::centredLeft);
    const long a = p.engine.curAbs.load(); const int L = p.kit.len[t];
    g.drawText((a >= 0 ? juce::String((int) (a % L) + 1).paddedLeft('0', 2) : juce::String("--")) + "/" + juce::String(L), row2, juce::Justification::centred);
    { auto pr = row2.removeFromRight(90); g.setColour(col::lcdFg); g.fillRoundedRectangle(pr.reduced(0, 1), 3); g.setColour(col::lcdBg);
      g.drawText(juce::String::fromUTF8(PAGES[ed.page]), pr, juce::Justification::centred); }
    g.setColour(col::lcdFg.withAlpha(.8f)); auto row3 = in.removeFromTop(18);
    const int mode = (int) p.param("sync"); juce::String st = p.engine.playingNow.load() ? juce::String::fromUTF8("▶ ") : juce::String::fromUTF8("■ ");
    if (p.rec) st << "REC "; if (mode == 1) st << "HOST "; else if (mode == 2) st << "MIDI-IN ";
    if (ed.lockTarget() >= 0) st << "LOCK P" << (ed.lockTarget() + 1) << " ";
    st << p.status; g.drawText(st, row3, juce::Justification::centredLeft);
}
void Scope::pull() {
    auto& f = proc.engine.scopeFifo; int s1, z1, s2, z2; f.prepareToRead(f.getNumReady(), s1, z1, s2, z2);
    auto put = [this](float x) { buf[(size_t) w] = x; w = (w + 1) % (int) buf.size(); };
    for (int i = 0; i < z1; ++i) put(proc.engine.scopeBuf[(size_t) (s1 + i)]); for (int i = 0; i < z2; ++i) put(proc.engine.scopeBuf[(size_t) (s2 + i)]);
    f.finishedRead(z1 + z2); repaint();
}
void Scope::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat(); g.setColour(col::lcdBg); g.fillRoundedRectangle(r, 6.f);
    juce::Path p; const int n = (int) buf.size();
    for (int i = 0; i < n; ++i) { const float x = r.getX() + r.getWidth() * (float) i / (float) (n - 1), y = r.getCentreY() - juce::jlimit(-1.f, 1.f, buf[(size_t) ((w + i) % n)]) * r.getHeight() * .45f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y); }
    g.setColour(col::lcdFg); g.strokePath(p, juce::PathStrokeType(1.3f)); g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 6.f, 1.5f);
}

// ---------- pads de pista (4×4)
void Pads::paint(juce::Graphics& g) {
    const float cw = (float) getWidth() / 4.f, ch = (float) getHeight() / 4.f; auto& p = ed.proc; const double now = juce::Time::getMillisecondCounterHiRes();
    for (int t = 0; t < 16; ++t) {
        const int tc = p.engine.trigCount[t].load(); if (tc != lastSeen[t]) { lastSeen[t] = tc; flashUntil[t] = now + 90; }
        auto r = juce::Rectangle<float>((float) (t % 4) * cw, (float) (t / 4) * ch, cw, ch).reduced(3.f);
        const bool sel = t == ed.cur, mu = p.kit.mute[t], fl = now < flashUntil[t];
        g.setGradientFill(juce::ColourGradient(sel ? juce::Colour(0xffe9ecee) : juce::Colour(0xff4a4e51), 0, r.getY(), sel ? juce::Colour(0xffb9bcbe) : juce::Colour(0xff2b2e30), 0, r.getBottom(), false));
        g.fillRoundedRectangle(r, 5.f); if (fl) { g.setColour(col::red.withAlpha(.75f)); g.fillRoundedRectangle(r, 5.f); }
        g.setColour(juce::Colours::black.withAlpha(.7f)); g.drawRoundedRectangle(r, 5.f, 1.f);
        g.setColour(mu ? col::red : juce::Colour(0xff6b1d12)); g.fillEllipse(r.getX() + 7, r.getY() + 7, 7, 7);
        g.setColour(sel ? juce::Colours::black : col::text); g.setFont(juce::FontOptions(13.f, juce::Font::bold));
        g.drawText(juce::String(t + 1) + " " + p.names[t], r.reduced(6, 4).withTrimmedLeft(12), juce::Justification::topLeft);
        g.setFont(juce::FontOptions(10.f)); g.setColour(sel ? juce::Colours::black.withAlpha(.6f) : col::dim);
        g.drawText(juce::String::charToString((juce::juce_wchar) KEYS[t]).toUpperCase() + (mu ? "  MUTE" : ""), r.reduced(6, 4), juce::Justification::bottomRight);
    }
}
void Pads::mouseDown(const juce::MouseEvent& e) {
    const int t = (int) ((float) e.y / ((float) getHeight() / 4.f)) * 4 + (int) ((float) e.x / ((float) getWidth() / 4.f)); if (t < 0 || t > 15) return;
    if (ed.muteMode) { ed.proc.kit.mute[t] = !ed.proc.kit.mute[t]; repaint(); return; }
    ed.selTrack(t); ed.proc.engine.pushPad(t, .8f);
}

// ---------- pasos
void Steps::paint(juce::Graphics& g) {
    auto& p = ed.proc; const int t = ed.cur, L = p.kit.len[t]; const float cw = (float) getWidth() / 16.f; const long a = p.engine.curAbs.load();
    for (int i = 0; i < 16; ++i) {
        const int idx = ed.spage * 16 + i; auto r = juce::Rectangle<float>((float) i * cw, 0, cw, (float) getHeight()).reduced(3.f);
        const int st = idx < MAXLEN ? (int) p.kit.st[t][idx].load() : 0; const bool out = idx >= L;
        g.setGradientFill(juce::ColourGradient((i / 4) % 2 ? juce::Colour(0xff55595c) : juce::Colour(0xff45494c), 0, r.getY(), juce::Colour(0xff222426), 0, r.getBottom(), false));
        g.fillRoundedRectangle(r, 5.f);
        auto led = r.removeFromTop(r.getHeight() * .45f).reduced(r.getWidth() * .25f, 6);
        g.setColour(st == 2 ? col::amber : (st == 1 ? col::red : juce::Colour(0xff3a1510))); g.fillRoundedRectangle(led, 3.f);
        if (st) { g.setColour((st == 2 ? col::amber : col::red).withAlpha(.25f)); g.fillRoundedRectangle(led.expanded(4), 5.f); }
        if (!out && p.kit.hasLocks(t, idx)) { g.setColour(col::lockC); g.fillRect(r.getRight() - 9, r.getY() + 2, 5.f, 5.f); }
        g.setColour(col::text); g.setFont(juce::FontOptions(12.f, juce::Font::bold)); g.drawText(juce::String(idx + 1), r, juce::Justification::centred);
        if (a >= 0 && !out && (int) (a % L) == idx) { g.setColour(juce::Colours::white); g.drawRoundedRectangle(juce::Rectangle<float>((float) i * cw, 0, cw, (float) getHeight()).reduced(3.f), 5.f, 2.f); }
        if (idx == ed.lockStep && ed.lockMode) { g.setColour(col::lockC); g.drawRoundedRectangle(juce::Rectangle<float>((float) i * cw, 0, cw, (float) getHeight()).reduced(2.f), 5.f, 2.f); }
        if (out) { g.setColour(juce::Colours::black.withAlpha(.7f)); g.fillRoundedRectangle(juce::Rectangle<float>((float) i * cw, 0, cw, (float) getHeight()).reduced(3.f), 5.f); }
    }
}
void Steps::mouseDown(const juce::MouseEvent& e) {
    auto& p = ed.proc; const int t = ed.cur; const int idx = ed.spage * 16 + (int) ((float) e.x / ((float) getWidth() / 16.f)); if (idx >= p.kit.len[t]) return;
    if (ed.lockMode || e.mods.isRightButtonDown()) { ed.lockMode = true; ed.lockStep = ed.lockStep == idx ? -1 : idx; ed.refreshAll(); return; }
    p.snapshot();
    if (ed.accMode) p.kit.st[t][idx] = p.kit.st[t][idx] == 2 ? 0 : 2;
    else { p.kit.st[t][idx] = p.kit.st[t][idx] ? 0 : 1; if (!p.kit.st[t][idx]) p.kit.clearLocks(t, idx); }
    ed.refreshAll();
}

// ---------- rejilla de todas las pistas
void PatGrid::paint(juce::Graphics& g) {
    auto& p = ed.proc; const float rh = (float) getHeight() / 16.f, nameW = 84, mW = 28, cw = ((float) getWidth() - nameW - mW) / 16.f; const long a = p.engine.curAbs.load();
    for (int t = 0; t < 16; ++t) {
        const float y = (float) t * rh; const int L = p.kit.len[t];
        auto nr = juce::Rectangle<float>(0, y, nameW, rh).reduced(1.5f); g.setColour(t == ed.cur ? juce::Colour(0xffe9ecee) : juce::Colour(0xff34383b)); g.fillRoundedRectangle(nr, 3);
        g.setColour(t == ed.cur ? juce::Colours::black : col::text); g.setFont(juce::FontOptions(11.f)); g.drawText(juce::String(t + 1).paddedLeft('0', 2) + " " + p.names[t], nr.reduced(5, 0), juce::Justification::centredLeft);
        auto mr = juce::Rectangle<float>(nameW, y, mW, rh).reduced(1.5f); g.setColour(p.kit.mute[t] ? col::red : juce::Colour(0xff34383b)); g.fillRoundedRectangle(mr, 3);
        g.setColour(col::text); g.drawText("M", mr, juce::Justification::centred);
        for (int i = 0; i < 16; ++i) {
            const int idx = ed.spage * 16 + i; auto r = juce::Rectangle<float>(nameW + mW + (float) i * cw, y, cw, rh).reduced(1.5f);
            const int st = p.kit.st[t][idx]; g.setColour(st == 2 ? col::amber : st == 1 ? col::red : ((i / 4) % 2 ? col::cell2 : col::cell)); g.fillRoundedRectangle(r, 2.5f);
            if (st && p.kit.hasLocks(t, idx)) { g.setColour(col::lockC); g.fillRect(r.getRight() - 5, r.getY() + 2, 3.f, 3.f); }
            if (a >= 0 && idx < L && (int) (a % L) == idx) { g.setColour(juce::Colours::white); g.drawRoundedRectangle(r, 2.5f, 1.6f); }
            if (idx >= L) { g.setColour(juce::Colours::black.withAlpha(.75f)); g.fillRoundedRectangle(r, 2.5f); }
        }
    }
}
void PatGrid::mouseDown(const juce::MouseEvent& e) {
    auto& p = ed.proc; const float rh = (float) getHeight() / 16.f, nameW = 84, mW = 28, cw = ((float) getWidth() - nameW - mW) / 16.f;
    const int t = (int) ((float) e.y / rh); if (t < 0 || t > 15) return;
    if ((float) e.x < nameW) { ed.selTrack(t); return; }
    if ((float) e.x < nameW + mW) { p.kit.mute[t] = !p.kit.mute[t]; ed.refreshAll(); return; }
    const int idx = ed.spage * 16 + (int) (((float) e.x - nameW - mW) / cw); if (idx < 0 || idx >= MAXLEN || idx >= p.kit.len[t]) return;
    p.snapshot(); p.kit.st[t][idx] = (uint8_t) ((p.kit.st[t][idx] + 1) % 3); if (!p.kit.st[t][idx]) p.kit.clearLocks(t, idx); ed.refreshAll();
}

// ---------- editor
PerkEditor::PerkEditor(PerkProcessor& p) : AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&look); addAndMakeVisible(content);
    genB.setButtonText(juce::String::fromUTF8("Generar patrón")); clrB.setButtonText(juce::String::fromUTF8("Borrar patrón"));
    auto P = [this](const char* key, const char* t) { auto* x = panels.add(new Panel(juce::String::fromUTF8(t))); content.addAndMakeVisible(x); C[key] = x; };
    P("tr", "TRANSPORTE"); P("gl", "GLOBAL"); P("gen", "GENERADOR ALEATORIO"); P("enc", "PISTA"); P("pads", "PISTAS"); P("stp", "PASOS"); P("grid", u8"VISTA DE PATRÓN");
    auto K = [this](const char* id, const char* l, bool big = false) { auto* k = pknobs.add(new PKnob(proc.apvts, id, juce::String::fromUTF8(l), big)); content.addAndMakeVisible(k); C[id] = k; };
    K("bpm", "TEMPO", true); K("swing", "SWING"); K("acc", "ACENTO"); K("comp", "COMPR."); K("vol", "VOLUMEN");
    K("prob", "PROBAB."); K("rat", "REDOBLE"); K("mut", u8"EVOLUCIÓN"); K("rlk", "LOCKS AZAR");
    for (int i = 0; i < 8; ++i) {
        auto* e = encs.add(new Enc()); content.addAndMakeVisible(e);
        e->get = [this, i]() -> float { if (page == 3) return proc.param(("mas" + std::to_string(i)).c_str()); const int pi = page * 8 + i, ls = lockTarget();
            if (ls >= 0) { const float l = proc.kit.lk[cur][ls][pi]; if (!isNone(l)) return l; } return proc.kit.P[cur][pi]; };
        e->set = [this, i](float v) { if (page == 3) { proc.setParam(("mas" + std::to_string(i)).c_str(), v); return; } const int pi = page * 8 + i, ls = lockTarget();
            if (ls >= 0) { proc.kit.lk[cur][ls][pi] = v; if (!proc.kit.st[cur][ls]) proc.kit.st[cur][ls] = 1; } else proc.kit.P[cur][pi] = v; };
        e->s.onDragStart = [this] { if (page < 3) proc.snapshot(); };
        e->s.setDoubleClickReturnValue(false, 0);
    }
    // combos
    rebuildPresetList();
    presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0 && id != currentItem()) loadItem(id); };
    prevB.onClick = [this] { stepItem(-1); };
    nextB.onClick = [this] { stepItem(1); };
    saveB.onClick = [this] { quickSave(); }; saveAsB.onClick = [this] { askSave(true); }; renameB.onClick = [this] { askRename(); };
    saveB.setTooltip(juce::String::fromUTF8("Guarda el kit cargado de MIS KITS (si es nuevo, pide nombre)"));
    saveAsB.setTooltip(juce::String::fromUTF8("Guarda una copia con otro nombre"));
    renameB.setTooltip(juce::String::fromUTF8("Cambia el nombre del kit cargado"));
    kitBox.addItemList(PerkProcessor::kitNames(), 1); kitBox.setTextWhenNothingSelected("KIT: elige uno");
    kitBox.onChange = [this] { const int i = kitBox.getSelectedItemIndex(); if (i >= 0 && i != proc.currentKit) { proc.loadKit(i); refreshAll(); } };
    for (int m = 0; m < NUM_MACH; ++m) machBox.addItem(juce::String::fromUTF8(MACH_NAME[m]), m + 1);
    machBox.onChange = [this] { const int m = machBox.getSelectedId() - 1; if (m >= 0 && m != proc.kit.mach[cur]) { proc.setMachine(cur, m); refreshAll(); } };
    styleBox.addItemList({ "IDM", "Electro", "Techno", "Minimal", "Breakbeat" }, 1); styleBox.setSelectedItemIndex(0, juce::dontSendNotification);
    syncBox.addItemList({ "Reloj interno", "Reloj host", "Reloj MIDI" }, 1); syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "sync", syncBox);
    baseBox.addItemList({ "Pads MIDI desde C1", "Pads MIDI desde C2", "Pads MIDI desde C3" }, 1); baseAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "midiBase", baseBox);
    // botones
    for (auto* b : { &playB, &clkB, &keepB }) b->setClickingTogglesState(true);
    playAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, "run", playB);
    clkAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, "clockOut", clkB);
    keepAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, "keepKit", keepB);
    recB.setClickingTogglesState(true); recB.onClick = [this] { proc.rec = recB.getToggleState(); };
    genB.onClick = [this] { proc.generate(styleBox.getSelectedItemIndex()); refreshAll(); };
    mutB.onClick = [this] { proc.mutate(); refreshAll(); }; lkB.onClick = [this] { proc.randLocks(cur); refreshAll(); };
    sndB.onClick = [this] { proc.snapshot(); proc.randSound(cur, 1.f); refreshAll(); }; kitRB.onClick = [this] { proc.randKit(); refreshAll(); };
    clrTB.onClick = [this] { proc.clearTrack(cur); refreshAll(); }; clrB.onClick = [this] { proc.clearAll(); refreshAll(); }; undoB.onClick = [this] { proc.undo(); refreshAll(); };
    genB.getProperties().set("accent", (juce::int64) col::red.getARGB()); genB.setToggleState(true, juce::dontSendNotification); genB.setClickingTogglesState(false);
    lenDn.onClick = [this] { proc.kit.len[cur] = juce::jmax(1, proc.kit.len[cur] - 1); spage = juce::jmin(spage, (proc.kit.len[cur] - 1) / 16); refreshAll(); };
    lenUp.onClick = [this] { proc.kit.len[cur] = juce::jmin(MAXLEN, proc.kit.len[cur] + 1); refreshAll(); };
    for (auto* b : { &accB, &lockB, &muteB }) b->setClickingTogglesState(true);
    accB.getProperties().set("accent", (juce::int64) col::amber.getARGB()); lockB.getProperties().set("accent", (juce::int64) 0xff5f7fb0);
    accB.onClick = [this] { accMode = accB.getToggleState(); };
    lockB.onClick = [this] { lockMode = lockB.getToggleState(); lockStep = -1; refreshAll(); };
    muteB.onClick = [this] { muteMode = muteB.getToggleState(); };
    unlockB.onClick = [this] { proc.snapshot(); const int s = lockTarget(); if (s >= 0) proc.kit.clearLocks(cur, s); else for (int i = 0; i < MAXLEN; ++i) proc.kit.clearLocks(cur, i); refreshAll(); };
    for (int i = 0; i < 4; ++i) {
        auto* b = pageB.add(new juce::TextButton(juce::String::fromUTF8(PAGES[i]))); b->setRadioGroupId(11); b->setClickingTogglesState(true); b->onClick = [this, i] { setPage(i); };
        auto* s = spageB.add(new juce::TextButton(juce::String(i + 1))); s->onClick = [this, i] { if (i * 16 < proc.kit.len[cur]) { spage = i; refreshAll(); } };
        auto* h = shapeB.add(new juce::TextButton(SHAPES[i])); h->setRadioGroupId(12); h->setClickingTogglesState(true); h->onClick = [this, i] { proc.kit.shape[cur] = i; };
        for (auto* x : { b, s, h }) { content.addAndMakeVisible(x); x->setWantsKeyboardFocus(false); }
    }
    pageB[0]->setToggleState(true, juce::dontSendNotification);
    lenLbl.setJustificationType(juce::Justification::centred); lenLbl.setColour(juce::Label::textColourId, col::text); lenLbl.setFont(juce::FontOptions(14.f, juce::Font::bold));
    for (auto* c : std::initializer_list<juce::Component*> { &saveB, &saveAsB, &renameB, &presetBox, &kitBox, &machBox, &styleBox, &syncBox, &baseBox, &prevB, &nextB, &playB, &recB, &clkB, &keepB,
            &genB, &mutB, &lkB, &sndB, &kitRB, &clrTB, &clrB, &undoB, &lenDn, &lenUp, &accB, &lockB, &unlockB, &muteB, &lenLbl, &lcd, &scope, &pads, &steps, &grid }) {
        content.addAndMakeVisible(c); c->setWantsKeyboardFocus(false); }
    for (auto* k : pknobs) k->s.setWantsKeyboardFocus(false); for (auto* e : encs) e->s.setWantsKeyboardFocus(false);
    setWantsKeyboardFocus(true);
    setResizable(true, true); setResizeLimits(W / 2, H / 2, W * 2, H * 2); if (auto* c = getConstrainer()) c->setFixedAspectRatio((double) W / (double) H);
    setSize(W, H); refreshAll(); startTimerHz(30);
    juce::MessageManager::callAsync([sp = juce::Component::SafePointer<PerkEditor>(this)] { if (sp) sp->grabKeyboardFocus(); });
}
PerkEditor::~PerkEditor() { stopTimer(); setLookAndFeel(nullptr); }

void PerkEditor::selTrack(int t) { cur = t; lockStep = -1; spage = juce::jmin(spage, (proc.kit.len[t] - 1) / 16); refreshAll(); }
void PerkEditor::setPage(int p) { page = p; for (int i = 0; i < 4; ++i) pageB[i]->setToggleState(i == p, juce::dontSendNotification); refreshAll(); }

void PerkEditor::refreshAll() {
    const int m = proc.kit.mach[cur];
    machBox.setSelectedId(m + 1, juce::dontSendNotification);
    rebuildPresetList();
    if (proc.currentKit >= 0) kitBox.setSelectedItemIndex(proc.currentKit, juce::dontSendNotification); else kitBox.setSelectedId(0, juce::dontSendNotification);
    for (int i = 0; i < 4; ++i) { shapeB[i]->setToggleState(proc.kit.shape[cur] == i, juce::dontSendNotification); spageB[i]->setEnabled(i * 16 < proc.kit.len[cur]); spageB[i]->setToggleState(i == spage, juce::dontSendNotification); }
    lockB.setToggleState(lockMode, juce::dontSendNotification);
    lenLbl.setText(juce::String(proc.kit.len[cur]), juce::dontSendNotification);
    const int ls = lockTarget();
    for (int i = 0; i < 8; ++i) {
        auto* e = encs[i]; const int pi = page * 8 + i;
        e->label = juce::String::fromUTF8(page == 0 ? MACH_LABEL[m][i] : page == 1 ? FX_LABEL[i] : page == 2 ? RT_LABEL[i] : MAS_LABEL[i]);
        e->locked = page < 3 && ls >= 0 && !isNone(proc.kit.lk[cur][ls][pi]);
        const float v = e->get();
        if (page == 3) e->text = i == 0 ? juce::String(ECHO_DIV[juce::jlimit(0, 7, (int) (v * 7.99f))]) + "/16" : i == 4 ? juce::String(.4f + v * 7.5f, 1) + " s" : juce::String(juce::roundToInt(v * 100)) + " %";
        else e->text = juce::String(juce::roundToInt(v * 127));
        e->refresh();
    }
    lcd.repaint(); steps.repaint(); grid.repaint(); pads.repaint();
}

// ---- lista: presets de fábrica (id 1..) + MIS KITS (id 1000+, numerados como su Program Change)
void PerkEditor::rebuildPresetList() {
    auto files = proc.userKits(); bool same = files.size() == kitFiles.size(); for (int i = 0; same && i < files.size(); ++i) same = files[i] == kitFiles[i];
    if (!same || presetBox.getNumItems() == 0) {
        kitFiles = files; presetBox.clear(juce::dontSendNotification);
        presetBox.addSectionHeading("PRESETS");
        for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem(proc.getProgramName(i), i + 1);
        presetBox.addSectionHeading("MIS KITS");
        if (kitFiles.isEmpty()) { presetBox.addItem(juce::String::fromUTF8("(aún no hay: pulsa GUARDAR)"), 999); presetBox.setItemEnabled(999, false); }
        for (int i = 0; i < kitFiles.size(); ++i) presetBox.addItem(juce::String(i + 1) + juce::String::fromUTF8(" · ") + kitFiles[i].getFileNameWithoutExtension(), 1000 + i);
    }
    presetBox.setSelectedId(currentItem(), juce::dontSendNotification);
}
int PerkEditor::currentItem() const {
    if (proc.userKitName.isNotEmpty()) { for (int i = 0; i < kitFiles.size(); ++i) if (kitFiles[i].getFileNameWithoutExtension() == proc.userKitName) return 1000 + i; return 0; }
    return proc.currentPreset + 1;
}
void PerkEditor::loadItem(int id) {
    if (id >= 1000 && id - 1000 < kitFiles.size()) proc.loadUserKit(kitFiles[id - 1000]);
    else if (id >= 1 && id <= proc.getNumPrograms()) proc.loadPreset(id - 1);
    refreshAll();
}
void PerkEditor::stepItem(int d) {
    juce::Array<int> ids; for (int i = 1; i <= proc.getNumPrograms(); ++i) ids.add(i); for (int i = 0; i < kitFiles.size(); ++i) ids.add(1000 + i);
    const int at = juce::jmax(0, ids.indexOf(currentItem())); loadItem(ids[(at + d + ids.size()) % ids.size()]);
}
void PerkEditor::quickSave() {
    if (proc.userKitName.isNotEmpty()) { proc.saveUserKit(proc.userKitName); refreshAll(); }
    else askSave(false);
}
void PerkEditor::askName(const juce::String& title, const juce::String& msg, const juce::String& def, const juce::String& okText, std::function<void(juce::String)> done) {
    auto* w = new juce::AlertWindow(title, msg, juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("name", def, "Nombre");
    w->addButton(okText, 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton("Cancelar", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<PerkEditor> safe(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([safe, w, done](int r) {
        if (r != 1 || safe == nullptr) return;
        const auto name = juce::File::createLegalFileName(w->getTextEditorContents("name").trim()); if (name.isNotEmpty()) done(name); }), true);
}
void PerkEditor::askSave(bool asCopy) {
    juce::String def = proc.userKitName.isNotEmpty() ? (asCopy ? proc.userKitName + " 2" : proc.userKitName) : "Mi kit " + juce::String(kitFiles.size() + 1);
    if (asCopy) for (int n = 2; proc.kitsDir().getChildFile(def + ".perkusio").existsAsFile() && proc.userKitName.isNotEmpty(); ++n) def = proc.userKitName + " " + juce::String(n + 1);
    juce::Component::SafePointer<PerkEditor> safe(this);
    askName(asCopy ? juce::String::fromUTF8("Guardar como") : juce::String::fromUTF8("Guardar kit"),
            juce::String::fromUTF8("Se guardan las 16 pistas (máquina, sonido y nombre), el patrón, los locks, los mutes, el tempo y los efectos.\nCarpeta: Documentos\\Emuladores\\Perkusio\\Kits"),
            def, "Guardar", [safe](juce::String name) {
        if (safe == nullptr) return;
        auto doSave = [safe, name] { if (safe != nullptr) { safe->proc.saveUserKit(name); safe->refreshAll(); } };
        if (safe->proc.kitsDir().getChildFile(name + ".perkusio").existsAsFile())
            juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, "Ya existe", juce::String::fromUTF8("Ya hay un kit llamado \"") + name + juce::String::fromUTF8("\". ¿Lo sustituyo?"), "Sustituir", "Cancelar", safe.getComponent(),
                juce::ModalCallbackFunction::create([doSave](int ok) { if (ok == 1) doSave(); }));
        else doSave(); });
}
void PerkEditor::askRename() {
    if (proc.userKitName.isEmpty()) { proc.status = juce::String::fromUTF8("Primero guarda el kit (o carga uno de MIS KITS) para poder renombrarlo"); return; }
    juce::Component::SafePointer<PerkEditor> safe(this);
    askName("Renombrar kit", juce::String::fromUTF8("Nuevo nombre para \"") + proc.userKitName + "\":", proc.userKitName, "Renombrar", [safe](juce::String name) {
        if (safe == nullptr) return;
        if (safe->proc.kitsDir().getChildFile(name + ".perkusio").existsAsFile()) { safe->proc.status = juce::String::fromUTF8("Ya hay un kit llamado ") + name; return; }
        safe->proc.renameUserKit(name); safe->refreshAll(); });
}

void PerkEditor::timerCallback() {
    scope.pull(); lcd.repaint(); pads.repaint();
    static long lastAbs = -2; const long a = proc.engine.curAbs.load(); if (a != lastAbs) { lastAbs = a; steps.repaint(); grid.repaint(); }
    if (proc.engine.patChanged.exchange(false) || proc.presetChanged.exchange(false)) refreshAll();
    for (int i = 0; i < 8; ++i) if (encs[i]->s.isMouseButtonDown()) { refreshAll(); break; }
    recB.setToggleState(proc.rec, juce::dontSendNotification);
}

bool PerkEditor::keyPressed(const juce::KeyPress& k) {
    if (k.getKeyCode() == juce::KeyPress::spaceKey) { proc.setParam("run", proc.param("run") > .5f ? 0.f : 1.f); return true; }
    if (k.getKeyCode() == juce::KeyPress::upKey) { selTrack((cur + 15) % 16); return true; }
    if (k.getKeyCode() == juce::KeyPress::downKey) { selTrack((cur + 1) % 16); return true; }
    const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase(k.getTextCharacter());
    for (int t = 0; t < 16; ++t) if (ch == (juce::juce_wchar) KEYS[t]) return true;
    return false;
}
bool PerkEditor::keyStateChanged(bool) {
    bool used = false;
    for (int t = 0; t < 16; ++t) {
        const char c = KEYS[t]; const bool d = juce::KeyPress::isKeyCurrentlyDown(c) || (c >= 'a' && c <= 'z' && juce::KeyPress::isKeyCurrentlyDown(c - 32));
        if (d && !keyDown[t]) { const bool sh = juce::ModifierKeys::getCurrentModifiers().isShiftDown(); proc.engine.pushPad(t, sh ? 1.1f : .8f); if (!muteMode) cur = t; used = true; refreshAll(); }
        keyDown[t] = d;
    }
    return used;
}

void PerkEditor::paint(juce::Graphics& g) {
    g.fillAll(col::bg); g.addTransform(juce::AffineTransform::scale((float) getWidth() / (float) W));
    g.setColour(col::text); g.setFont(juce::FontOptions(30.f, juce::Font::bold)); g.drawText("PERKUSIO", 20, 8, 170, 36, juce::Justification::centredLeft);
    g.setColour(col::red); g.drawText("-16", 178, 8, 70, 36, juce::Justification::centredLeft);
    g.setColour(col::dim); g.setFont(juce::FontOptions(11.f)); g.drawText(juce::String::fromUTF8("CAJA DE RITMOS · 16 PISTAS · LOCKS POR PASO"), 22, 44, 330, 14, juce::Justification::centredLeft);
    g.drawText("KIT", 300, 2, 60, 14, juce::Justification::centredLeft); g.drawText("PRESET / MIS KITS", 560, 2, 160, 14, juce::Justification::centredLeft);
    g.drawText(juce::String::fromUTF8("Teclado: 1234 QWER ASDF ZXCV tocan las pistas (Mayús = acento) · ↑↓ pista · espacio PLAY · clic derecho en un paso = lock"), 20, H - 16, 900, 14, juce::Justification::centredLeft);
}

void PerkEditor::resized() {
    content.setBounds(0, 0, W, H); content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W));
    auto at = [this](const char* id, int x, int y, int w, int h) { if (auto* c = C[id]) c->setBounds(x, y, w, h); };
    // cabecera
    kitBox.setBounds(300, 18, 230, 28); keepB.setBounds(300, 48, 120, 20);
    presetBox.setBounds(560, 18, 240, 28); prevB.setBounds(804, 18, 28, 28); nextB.setBounds(836, 18, 28, 28);
    saveB.setBounds(560, 49, 88, 22); saveAsB.setBounds(652, 49, 108, 22); renameB.setBounds(764, 49, 100, 22);
    lcd.setBounds(876, 8, 300, 66); scope.setBounds(1186, 8, 164, 66);
    // fila 1
    at("tr", 10, 84, 300, 176);
    playB.setBounds(24, 110, 86, 44); recB.setBounds(116, 110, 86, 44); clkB.setBounds(208, 110, 88, 44);
    playB.getProperties().set("accent", (juce::int64) 0xff2e9a48);
    syncBox.setBounds(24, 166, 272, 28); baseBox.setBounds(24, 202, 272, 28);
    at("gl", 320, 84, 410, 176); { int x = 332; for (auto id : { "bpm", "swing", "acc", "comp", "vol" }) { at(id, x, 108, 76, 140); x += 78; } }
    at("gen", 740, 84, 610, 176);
    styleBox.setBounds(754, 108, 130, 28); genB.setBounds(890, 108, 180, 28);
    mutB.setBounds(754, 142, 100, 26); lkB.setBounds(858, 142, 106, 26); sndB.setBounds(968, 142, 106, 26);
    kitRB.setBounds(754, 172, 100, 26); clrTB.setBounds(858, 172, 106, 26); clrB.setBounds(968, 172, 106, 26); undoB.setBounds(754, 202, 100, 26);
    { int x = 1082; for (auto id : { "prob", "rat", "mut", "rlk" }) { at(id, x, 100, 66, 120); x += 66; } }
    // fila 2
    at("enc", 10, 270, 900, 206);
    machBox.setBounds(24, 296, 190, 28);
    for (int i = 0; i < 4; ++i) { shapeB[i]->setBounds(224 + i * 52, 296, 50, 28); pageB[i]->setBounds(452 + i * 112, 296, 108, 28); }
    for (int i = 0; i < 8; ++i) encs[i]->setBounds(24 + i * 110, 332, 104, 136);
    at("pads", 920, 270, 430, 206); pads.setBounds(930, 292, 410, 176);
    // fila 3
    at("stp", 10, 486, 1340, 108); steps.setBounds(20, 508, 900, 78);
    for (int i = 0; i < 4; ++i) spageB[i]->setBounds(930 + i * 36, 510, 32, 28);
    lenDn.setBounds(1080, 510, 28, 28); lenLbl.setBounds(1108, 510, 40, 28); lenUp.setBounds(1148, 510, 28, 28);
    accB.setBounds(930, 548, 80, 30); lockB.setBounds(1014, 548, 70, 30); unlockB.setBounds(1088, 548, 120, 30); muteB.setBounds(1212, 548, 70, 30);
    // fila 4
    at("grid", 10, 604, 1340, 276); grid.setBounds(20, 626, 1320, 248);
}
