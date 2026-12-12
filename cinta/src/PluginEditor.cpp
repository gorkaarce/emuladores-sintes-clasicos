#include "PluginEditor.h"
#include "Presets.h"
using namespace ctui;

namespace col {
    const juce::Colour bg(0xff17130f), panel(0xff2a241e), panel2(0xff201b16), edge(0xff4b4036), cream(0xffeee4cf), dim(0xffa89a84),
                       amber(0xffffb347), green(0xff7fd18b), screen(0xff0e0b08), wave(0xffd9b26a), red(0xffff5a3a);
    // colores de los pedales
    const juce::Colour tape(0xff7a5232), chorus(0xff3f6f8f), echo(0xff2f4a37), spring(0xff9a6a2a), cloud(0xff54467f), reverb(0xff3b4250), master(0xff35302a);
}
static juce::String U(const char* s) { return juce::String::fromUTF8(s); }

// ---------------- aspecto
Look::Look() {
    setColour(juce::ComboBox::backgroundColourId, col::screen); setColour(juce::ComboBox::textColourId, col::amber);
    setColour(juce::ComboBox::outlineColourId, col::edge); setColour(juce::ComboBox::arrowColourId, col::amber);
    setColour(juce::PopupMenu::backgroundColourId, col::panel2); setColour(juce::PopupMenu::textColourId, col::cream);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, col::amber); setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
    setColour(juce::TextButton::textColourOffId, col::cream); setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    setColour(juce::BubbleComponent::backgroundColourId, col::screen); setColour(juce::BubbleComponent::outlineColourId, col::edge);
    setColour(juce::TooltipWindow::textColourId, col::amber); setColour(juce::Label::textColourId, col::cream);
}

void Look::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    const auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(2.f);
    const float r = juce::jmin(b.getWidth(), b.getHeight()) * .5f; const auto c = b.getCentre(); const float ang = a0 + pos * (a1 - a0);
    const auto tick = s.getProperties()["tick"].isVoid() ? col::cream : juce::Colour((juce::uint32) (juce::int64) s.getProperties()["tick"]);
    g.setColour(tick.withAlpha(.6f));
    for (int i = 0; i <= 10; ++i) { const float a = a0 + (a1 - a0) * (float) i / 10.f;
        g.drawLine(c.x + std::sin(a) * r, c.y - std::cos(a) * r, c.x + std::sin(a) * (r - 3.5f), c.y - std::cos(a) * (r - 3.5f), i % 5 == 0 ? 1.5f : 1.f); }
    // arco de valor
    juce::Path arc; arc.addCentredArc(c.x, c.y, r - 1.f, r - 1.f, 0, a0, ang, true);
    g.setColour(col::amber.withAlpha(.55f)); g.strokePath(arc, juce::PathStrokeType(1.6f));
    const float kr = r - 6.f; // perilla cromada estilo eco de cinta
    g.setColour(juce::Colour(0xff0b0b0b)); g.fillEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe8e8e8), c.x - kr * .4f, c.y - kr * .6f, juce::Colour(0xff4a4a4a), c.x + kr * .6f, c.y + kr, true));
    g.fillEllipse(c.x - kr * .86f, c.y - kr * .86f, kr * 1.72f, kr * 1.72f);
    g.setColour(juce::Colour(0xff1c1c1c)); g.fillEllipse(c.x - kr * .62f, c.y - kr * .62f, kr * 1.24f, kr * 1.24f);
    g.setColour(col::cream); g.drawLine(c.x + std::sin(ang) * kr * .15f, c.y - std::cos(ang) * kr * .15f, c.x + std::sin(ang) * kr * .8f, c.y - std::cos(ang) * kr * .8f, 2.4f);
}

void Look::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(1.f); const bool on = b.getToggleState();
    const auto onC = b.getProperties()["onColour"].isVoid() ? col::amber : juce::Colour((juce::uint32) (juce::int64) b.getProperties()["onColour"]);
    g.setGradientFill(juce::ColourGradient(on ? onC : juce::Colour(0xff57504a), 0, r.getY(), on ? onC.darker(.5f) : juce::Colour(0xff332d28), 0, r.getBottom(), false));
    g.fillRoundedRectangle(r, 4.f);
    if (over) { g.setColour(juce::Colours::white.withAlpha(.08f)); g.fillRoundedRectangle(r, 4.f); }
    g.setColour(juce::Colours::black.withAlpha(down ? .9f : .6f)); g.drawRoundedRectangle(r, 4.f, 1.f);
}

void Look::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat(); const bool on = b.getToggleState();
    const float d = juce::jmin(r.getHeight() - 6.f, 40.f); const auto c = juce::Point<float>(r.getX() + d * .5f + 4.f, r.getCentreY() + (down ? 1.5f : 0.f));
    g.setColour(juce::Colour(0xff151515)); g.fillEllipse(c.x - d * .5f - 3, c.y - d * .5f - 3, d + 6, d + 6);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4f4f4), c.x - d * .2f, c.y - d * .3f, juce::Colour(0xff5a5a5a), c.x + d * .5f, c.y + d * .5f, true));
    g.fillEllipse(c.x - d * .5f, c.y - d * .5f, d, d);
    g.setColour(juce::Colour(0xff8a8a8a)); g.drawEllipse(c.x - d * .3f, c.y - d * .3f, d * .6f, d * .6f, 1.f);
    if (over) { g.setColour(juce::Colours::white.withAlpha(.12f)); g.fillEllipse(c.x - d * .5f, c.y - d * .5f, d, d); }
    const auto led = juce::Point<float>(c.x + d * .5f + 14.f, r.getCentreY());
    g.setColour(on ? col::red : juce::Colour(0xff4a1d15)); g.fillEllipse(led.x - 5, led.y - 5, 10, 10);
    if (on) { g.setColour(col::red.withAlpha(.3f)); g.fillEllipse(led.x - 10, led.y - 10, 20, 20); }
    g.setColour(col::cream); g.setFont(juce::FontOptions(12.f, juce::Font::bold));
    g.drawText(b.getButtonText(), r.withTrimmedLeft((int) (led.x + 10.f - r.getX())), juce::Justification::centredLeft);
}

void Look::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) {
    auto r = juce::Rectangle<float>(0, 0, (float) w, (float) h);
    g.setColour(col::screen); g.fillRoundedRectangle(r, 4.f); g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 4.f, 1.f);
    juce::Path p; const float ax = (float) w - 10.f, ay = (float) h * .5f; p.addTriangle(ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3); g.setColour(col::amber); g.fillPath(p);
}

// ---------------- controles
Knob::Knob(APVTS& s, const juce::String& id, const juce::String& l, juce::Colour t) : label(l), textC(t) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity(220); slider.setPopupDisplayEnabled(true, true, nullptr);
    slider.getProperties().set("tick", (juce::int64) t.getARGB());
    addAndMakeVisible(slider);
    att = std::make_unique<APVTS::SliderAttachment>(s, id, slider);
    slider.setDoubleClickReturnValue(true, (double) s.getParameterRange(id).convertFrom0to1(s.getParameter(id)->getDefaultValue()));
}
void Knob::resized() { slider.setBounds(getLocalBounds().withTrimmedBottom(16)); }
void Knob::paint(juce::Graphics& g) { g.setColour(textC); g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.drawFittedText(label, getLocalBounds().removeFromBottom(15), juce::Justification::centred, 1, .7f); }

Foot::Foot(APVTS& s, const juce::String& id, const juce::String& l) { setButtonText(l); setClickingTogglesState(true); att = std::make_unique<APVTS::ButtonAttachment>(s, id, *this); }
Tog::Tog(APVTS& s, const juce::String& id, const juce::String& l, juce::Colour on) {
    setButtonText(l); setClickingTogglesState(true); getProperties().set("onColour", (juce::int64) on.getARGB()); att = std::make_unique<APVTS::ButtonAttachment>(s, id, *this); }
Combo::Combo(APVTS& s, const juce::String& id) {
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(s.getParameter(id))) addItemList(p->choices, 1);
    att = std::make_unique<APVTS::ComboBoxAttachment>(s, id, *this); }

void Pedal::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(.5f);
    g.setGradientFill(juce::ColourGradient(colour.brighter(.15f), r.getX(), r.getY(), colour.darker(.45f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 12.f);
    juce::Random rr(11); g.setColour(juce::Colours::white.withAlpha(.02f)); // textura martilleada
    for (int i = 0; i < 260; ++i) g.fillEllipse(r.getX() + rr.nextFloat() * r.getWidth(), r.getY() + rr.nextFloat() * r.getHeight(), 3, 3);
    g.setColour(juce::Colours::black.withAlpha(.75f)); g.drawRoundedRectangle(r, 12.f, 1.4f);
    g.setColour(juce::Colours::white.withAlpha(.15f)); g.drawHorizontalLine((int) r.getY() + 1, r.getX() + 10, r.getRight() - 10);
    for (auto p : { juce::Point<float>(r.getX() + 8, r.getY() + 8), juce::Point<float>(r.getRight() - 8, r.getY() + 8),
                    juce::Point<float>(r.getX() + 8, r.getBottom() - 8), juce::Point<float>(r.getRight() - 8, r.getBottom() - 8) }) { // tornillos
        g.setColour(juce::Colour(0xff9a9a9a)); g.fillEllipse(p.x - 3, p.y - 3, 6, 6); g.setColour(juce::Colour(0xff444444)); g.drawLine(p.x - 2, p.y, p.x + 2, p.y, 1.f); }
    g.setColour(col::cream); g.setFont(juce::FontOptions(14.f, juce::Font::bold));
    g.drawText(title, r.reduced(16.f, 4.f).removeFromTop(20.f), juce::Justification::centredLeft);
    g.setColour(col::cream.withAlpha(.55f)); g.setFont(juce::FontOptions(10.f, juce::Font::italic));
    g.drawText(subtitle, r.reduced(16.f, 4.f).removeFromTop(20.f), juce::Justification::centredRight);
}

void Meter::paint(juce::Graphics& g) {
    const float v = proc.engine.outLevel.load(); shown = juce::jmax(v, shown * .9f);
    auto r = getLocalBounds().toFloat(); g.setColour(col::screen); g.fillRoundedRectangle(r, 4.f);
    const float db = 20.f * std::log10(juce::jmax(1e-5f, shown)), n = juce::jlimit(0.f, 1.f, (db + 48.f) / 48.f);
    auto bar = r.reduced(4.f); bar = bar.removeFromLeft(bar.getWidth() * n);
    g.setGradientFill(juce::ColourGradient(col::green, r.getX(), 0, shown > .89f ? col::red : col::amber, r.getRight(), 0, false));
    g.fillRoundedRectangle(bar, 2.f);
}

// ---------------- forma de onda de cada canal
static bool isAudio(const juce::String& f) { return f.endsWithIgnoreCase(".wav") || f.endsWithIgnoreCase(".aif") || f.endsWithIgnoreCase(".aiff") || f.endsWithIgnoreCase(".flac") || f.endsWithIgnoreCase(".ogg"); }
bool WaveView::isInterestedInFileDrag(const juce::StringArray& f) { for (auto& s : f) if (isAudio(s)) return true; return false; }
void WaveView::filesDropped(const juce::StringArray& f, int, int) {
    hover = false;
    for (auto& s : f) if (isAudio(s)) { proc.loadFile(deck, juce::File(s)); break; }
    repaint();
}
static float pf(CintaProcessor& p, const juce::String& id) { return p.apvts.getRawParameterValue(id)->load(); }

void WaveView::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(col::screen); g.fillRoundedRectangle(r, 5.f);
    const auto s = proc.getSample(deck); const juce::String n(deck + 1);
    const bool on = pf(proc, "on" + n) > .5f;
    if (!s) {
        g.setColour(col::dim.withAlpha(.8f)); g.setFont(juce::FontOptions(13.f));
        g.drawText(U("Arrastra aquí un sonido  ·  CARGAR  ·  AZAR (de tu Biblioteca)"), r, juce::Justification::centred);
    } else {
        const float st = pf(proc, "st" + n), ln = pf(proc, "ln" + n), a = st, b = st + ln * (1.f - st);
        const float x0 = r.getX() + a * r.getWidth(), x1 = r.getX() + b * r.getWidth();
        g.setColour(col::wave.withAlpha(.08f)); g.fillRect(juce::Rectangle<float>(x0, r.getY(), x1 - x0, r.getHeight()));
        const int w = (int) r.getWidth(); const float mid = r.getCentreY(), hh = r.getHeight() * .42f; const int P = (int) s->pmin.size();
        const float wear = proc.engine.deck[deck].uiWear.load();
        for (int x = 0; x < w; ++x) {
            const int k0 = x * P / w, k1 = juce::jmax(k0 + 1, (x + 1) * P / w); float mn = 0, mx = 0;
            for (int k = k0; k < k1 && k < P; ++k) { mn = juce::jmin(mn, s->pmin[(size_t) k]); mx = juce::jmax(mx, s->pmax[(size_t) k]); }
            const float fx = r.getX() + (float) x; const bool in = fx >= x0 && fx <= x1;
            g.setColour((in ? col::wave.interpolatedWith(juce::Colour(0xff6b4a2a), wear) : col::wave.withAlpha(.25f)).withMultipliedAlpha(on ? 1.f : .35f));
            g.drawVerticalLine(x + (int) r.getX(), mid - mx * hh, mid - mn * hh + 1.f);
        }
        g.setColour(col::amber.withAlpha(.5f)); g.drawVerticalLine((int) x0, r.getY(), r.getBottom()); g.drawVerticalLine((int) x1 - 1, r.getY(), r.getBottom());
        { // zona real, movida por el LFO
            const float ma = proc.engine.deck[deck].uiA.load(), mb = proc.engine.deck[deck].uiB.load();
            const float mx0 = r.getX() + ma * r.getWidth(), mx1 = r.getX() + mb * r.getWidth();
            g.setColour(juce::Colour(0xff7fd1c8).withAlpha(.12f)); g.fillRect(juce::Rectangle<float>(mx0, r.getY(), juce::jmax(1.f, mx1 - mx0), r.getHeight()));
            g.setColour(juce::Colour(0xff7fd1c8)); g.fillRect(mx0 - 1.f, r.getY(), 2.f, r.getHeight()); g.fillRect(mx1 - 1.f, r.getY(), 2.f, r.getHeight());
        }
        if (pf(proc, "gr" + n) > .5f) { g.setColour(juce::Colour(0xffc79bff)); g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.drawText("GRANULAR", r.reduced(8, 4), juce::Justification::bottomLeft); }
        const float pos = proc.engine.deck[deck].uiPos.load();
        if (pos >= 0 && on) { g.setColour(juce::Colours::white); g.drawVerticalLine((int) (r.getX() + pos * r.getWidth()), r.getY(), r.getBottom()); }
        g.setColour(col::cream); g.setFont(juce::FontOptions(12.f, juce::Font::bold));
        g.drawText(s->name, r.reduced(8, 4), juce::Justification::topLeft);
        g.setColour(col::dim); g.setFont(juce::FontOptions(11.f));
        const double secs = (double) s->len() / s->rate, loop = secs * (b - a);
        juce::String info = juce::String(loop, 2) + " s de " + juce::String(secs, 1) + " s";
        if (wear > .005f) info << "  ·  desgaste " << juce::roundToInt(wear * 100) << " %";
        g.drawText(info, r.reduced(8, 4), juce::Justification::topRight);
    }
    if (hover) { g.setColour(col::amber.withAlpha(.2f)); g.fillRoundedRectangle(r, 5.f); }
    g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(.5f), 5.f, 1.f);
}

void WaveView::mouseDown(const juce::MouseEvent& e) { a0 = juce::jlimit(0.f, 1.f, (float) e.x / (float) getWidth()); }
void WaveView::mouseDrag(const juce::MouseEvent& e) {
    if (!proc.getSample(deck)) return;
    const float x = juce::jlimit(0.f, 1.f, (float) e.x / (float) getWidth()); const float a = juce::jmin(a0, x), b = juce::jmax(a0, x);
    if (b - a < .003f) return; const juce::String n(deck + 1);
    proc.setParam("st" + n, a); proc.setParam("ln" + n, a < .999f ? (b - a) / (1.f - a) : 1.f); repaint();
}
void WaveView::mouseDoubleClick(const juce::MouseEvent&) { const juce::String n(deck + 1); proc.setParam("st" + n, 0); proc.setParam("ln" + n, 1); }

// ---------------- fila de canal
DeckRow::DeckRow(CintaProcessor& p, int d, Look&) : proc(p), deck(d),
    on(p.apvts, "on" + juce::String(d + 1), "CANAL " + juce::String(d + 1), col::amber),
    solo(p.apvts, "solo" + juce::String(d + 1), "SOLO", col::green),
    rev(p.apvts, "rv" + juce::String(d + 1), "REV", juce::Colour(0xff6fb7ff)),
    gran(p.apvts, "gr" + juce::String(d + 1), "GRANO", juce::Colour(0xffc79bff)), wave(p, d) {
    for (auto* c : std::initializer_list<juce::Component*> { &on, &solo, &rev, &gran, &modB, &load, &rnd, &wave }) addAndMakeVisible(c);
    modB.setClickingTogglesState(true); modB.getProperties().set("onColour", (juce::int64) juce::Colour(0xff7fd1c8).getARGB());
    modB.setTooltip(U("Cambia las perillas a LFO del inicio/final y granos")); modB.onClick = [this] { showMod(modB.getToggleState()); };
    gran.setTooltip(U("Modo granular: lanza granos dentro de la zona del bucle"));
    {
        const juce::String n(d + 1);
        const char* mids[8] = { "lfoRate", "lfoShape", "lfoSt", "lfoEn", "scan", "gSize", "gDens", "gSpray" };
        const char* mlbl[8] = { "LFO vel.", "LFO forma", "LFO inicio", "LFO final", "Avance", "Grano", "Densidad", "Dispersión" };
        for (int k = 0; k < 8; ++k) addChildComponent(modKnobs.add(new Knob(p.apvts, mids[k] + n, U(mlbl[k]), k < 4 ? juce::Colour(0xff7fd1c8) : juce::Colour(0xffc79bff))));
    }
    const juce::String n(d + 1);
    const char* ids[7] = { "vol", "pan", "spd", "flt", "st", "ln", "fx" };
    const char* lbl[7] = { "Volumen", "Pan", "Velocidad", "Filtro", "Inicio", "Longitud", "Efectos" };
    for (int k = 0; k < 7; ++k) addAndMakeVisible(knobs.add(new Knob(p.apvts, ids[k] + n, U(lbl[k]), col::cream)));
    load.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser>("Cargar sonido en el canal " + juce::String(deck + 1), proc.lastDir, "*.wav;*.aif;*.aiff;*.flac;*.ogg");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
            if (fc.getResult().existsAsFile()) proc.loadFile(deck, fc.getResult()); });
    };
    rnd.onClick = [this] {
        if (!proc.loadRandom(deck, 0))
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Cinta TL-4",
                U("No encuentro la Biblioteca (Escritorio\\Emuladores\\Biblioteca). Carga un sonido con CARGAR y AZAR usará esa carpeta."));
    };
    rnd.setTooltip("Carga un sonido al azar de tu Biblioteca");
}
void DeckRow::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(.5f);
    g.setGradientFill(juce::ColourGradient(col::panel, 0, r.getY(), col::panel2, 0, r.getBottom(), false)); g.fillRoundedRectangle(r, 8.f);
    g.setColour(juce::Colours::black.withAlpha(.7f)); g.drawRoundedRectangle(r, 8.f, 1.2f);
}
void DeckRow::resized() {
    auto r = getLocalBounds().reduced(8, 4);
    auto left = r.removeFromLeft(92);
    on.setBounds(left.removeFromTop(23)); left.removeFromTop(3);
    auto row = left.removeFromTop(23); solo.setBounds(row.removeFromLeft(45)); row.removeFromLeft(2); rev.setBounds(row);
    left.removeFromTop(3); row = left.removeFromTop(23); gran.setBounds(row.removeFromLeft(53)); row.removeFromLeft(2); modB.setBounds(row);
    left.removeFromTop(3); row = left.removeFromTop(23); load.setBounds(row.removeFromLeft(53)); row.removeFromLeft(2); rnd.setBounds(row);
    r.removeFromLeft(8);
    auto kn = r.removeFromRight(7 * 60), kn2 = kn;
    for (int k = 0; k < 7; ++k) knobs[k]->setBounds(kn.removeFromLeft(60).withTrimmedTop(2));
    for (int k = 0; k < 8; ++k) modKnobs[k]->setBounds(kn2.removeFromLeft(52).withTrimmedTop(2).withSizeKeepingCentre(54, kn2.getHeight() - 2));
    r.removeFromRight(8); wave.setBounds(r);
}

void DeckRow::showMod(bool m) { for (auto* k : knobs) k->setVisible(!m); for (auto* k : modKnobs) k->setVisible(m); }

// ---------------- editor
void CintaEditor::addKnob(Pedal& p, const juce::String& id, const juce::String& label, int c, int row) {
    auto* k = knobs.add(new Knob(proc.apvts, id, label, col::cream)); p.addAndMakeVisible(k);
    k->setBounds(10 + c * 62, 54 + row * 86, 60, 84);
}

CintaEditor::CintaEditor(CintaProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&look); setWantsKeyboardFocus(true);
    for (int d = 0; d < 4; ++d) addAndMakeVisible(decks.add(new DeckRow(p, d, look)));

    auto mk = [this](const char* t, const char* sub, juce::Colour c) { auto* pd = pedals.add(new Pedal(U(t), U(sub), c)); addAndMakeVisible(pd); return pd; };
    auto foot = [this](Pedal* pd, const juce::String& id, const juce::String& l) { auto* f = feet.add(new Foot(proc.apvts, id, l)); pd->addAndMakeVisible(f); return f; };
    auto combo = [this](Pedal* pd, const juce::String& id) { auto* c = combos.add(new Combo(proc.apvts, id)); pd->addAndMakeVisible(c); return c; };

    auto* tp = mk("CINTA", "wow · saturación", col::tape);
    combo(tp, "tModel")->setBounds(12, 26, 112, 22); tp->addAndMakeVisible(restoreB); restoreB.setBounds(128, 26, 62, 22);
    restoreB.setTooltip(U("Restaura las cintas desintegradas")); restoreB.onClick = [this] { proc.engine.resetWear = true; };
    addKnob(*tp, "wow", "Wow", 0, 0); addKnob(*tp, "flut", "Flutter", 1, 0); addKnob(*tp, "sat", U("Saturación"), 2, 0);
    addKnob(*tp, "hiss", "Siseo", 0, 1); addKnob(*tp, "age", "Edad", 1, 1); addKnob(*tp, "dis", "Desintegrar", 2, 1);
    foot(tp, "tOn", "ON");

    auto* ch = mk("CORO", "", col::chorus);
    addKnob(*ch, "cRate", "Velocidad", 0, 0); addKnob(*ch, "cDepth", "Profundidad", 1, 0); addKnob(*ch, "cMix", "Mezcla", 0, 1);
    foot(ch, "cOn", "ON");

    auto* ec = mk("ECO DE CINTA", "", col::echo);
    combo(ec, "eModel")->setBounds(12, 26, 178, 22);
    addKnob(*ec, "eRate", "Ritmo", 0, 0); addKnob(*ec, "eInt", "Intensidad", 1, 0); addKnob(*ec, "eVol", "Nivel", 2, 0);
    addKnob(*ec, "eBass", "Graves", 0, 1); addKnob(*ec, "eTreb", "Agudos", 1, 1); addKnob(*ec, "eWow", "Wow", 2, 1);
    foot(ec, "eOn", "ON");
    combo(ec, "eHeads")->setBounds(112, 248, 78, 22);
    headsLbl.setText("Cabezales", juce::dontSendNotification); headsLbl.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    headsLbl.setJustificationType(juce::Justification::centredLeft); ec->addAndMakeVisible(headsLbl); headsLbl.setBounds(110, 230, 80, 16);

    auto* sp = mk("MUELLE", "", col::spring);
    addKnob(*sp, "mDec", "Decay", 0, 0); addKnob(*sp, "mTone", "Tono", 1, 0); addKnob(*sp, "mMix", "Mezcla", 0, 1);
    foot(sp, "mOn", "ON");

    auto* cl = mk("NUBE", "granular", col::cloud);
    frzB = std::make_unique<Tog>(proc.apvts, "nFrz", "CONGELAR", juce::Colour(0xff9fd8ff)); cl->addAndMakeVisible(*frzB); frzB->setBounds(12, 26, 178, 22);
    addKnob(*cl, "nSize", U("Tamaño"), 0, 0); addKnob(*cl, "nDens", "Densidad", 1, 0); addKnob(*cl, "nSpread", U("Dispersión"), 2, 0);
    addKnob(*cl, "nPitch", "Tono", 0, 1); addKnob(*cl, "nMix", "Mezcla", 1, 1);
    foot(cl, "nOn", "ON");

    auto* rv = mk("REVERB", "", col::reverb);
    addKnob(*rv, "rSize", U("Tamaño"), 0, 0); addKnob(*rv, "rMix", "Mezcla", 1, 0);
    foot(rv, "rOn", "ON");

    auto* ms = mk("SALIDA", "", col::master);
    addKnob(*ms, "inGain", "Entrada", 0, 0); addKnob(*ms, "out", "Salida", 0, 1);
    ms->addAndMakeVisible(meter);

    // barra superior
    playB = std::make_unique<Tog>(proc.apvts, "play", "PLAY", col::green); addAndMakeVisible(*playB);
    midiBox = std::make_unique<Combo>(proc.apvts, "midiMode"); addAndMakeVisible(*midiBox);
    for (int i = 0; i < NUM_PRESETS; ++i) presetBox.addItem(U(PRESETS[i].name), i + 1);
    presetBox.onChange = [this] { const int i = presetBox.getSelectedId() - 1; if (i >= 0 && i != proc.currentPreset) proc.loadPreset(i); };
    prevB.onClick = [this] { proc.loadPreset((proc.currentPreset + NUM_PRESETS - 1) % NUM_PRESETS); };
    nextB.onClick = [this] { proc.loadPreset((proc.currentPreset + 1) % NUM_PRESETS); };
    fillB.onClick = [this] { proc.fillRandom(); };
    fillB.setTooltip(U("Carga drones y texturas al azar de tu Biblioteca en los 4 canales"));
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &prevB, &nextB, &fillB }) addAndMakeVisible(c);

    presetBox.setSelectedId(proc.currentPreset + 1, juce::dontSendNotification);
    setSize(W, H);
    startTimerHz(30);
}
CintaEditor::~CintaEditor() { stopTimer(); setLookAndFeel(nullptr); }

void CintaEditor::paint(juce::Graphics& g) {
    g.fillAll(col::bg);
    g.setColour(col::cream); g.setFont(juce::FontOptions(26.f, juce::Font::bold)); g.drawText("CINTA TL-4", 18, 10, 200, 34, juce::Justification::centredLeft);
    g.setColour(col::dim); g.setFont(juce::FontOptions(12.f)); g.drawText(U("4 bucles de cinta · pedalera de ecos"), 196, 10, 260, 34, juce::Justification::centredLeft);
    g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.drawText("MIDI", 1040, 10, 40, 34, juce::Justification::centredRight);
}

void CintaEditor::resized() {
    playB->setBounds(450, 12, 86, 32);
    prevB.setBounds(552, 14, 28, 28); presetBox.setBounds(582, 14, 250, 28); nextB.setBounds(834, 14, 28, 28);
    fillB.setBounds(874, 14, 150, 28);
    midiBox->setBounds(1086, 14, 136, 28);
    for (int d = 0; d < 4; ++d) decks[d]->setBounds(10, 58 + d * 112, W - 20, 106);
    const int widths[7] = { 202, 140, 202, 140, 202, 140, 80 };
    int total = 0; for (int w : widths) total += w; total += 6 * 12;
    int x = (W - total) / 2; const int y = 58 + 4 * 112 + 4;
    for (int i = 0; i < 7; ++i) { pedals[i]->setBounds(x, y, widths[i], H - y - 8); x += widths[i] + 12; }
    for (auto* f : feet) f->setBounds(10, 232, 100, 46);
    meter.setBounds(10, 246, 60, 16);
}

bool CintaEditor::keyPressed(const juce::KeyPress& k) {
    if (k == juce::KeyPress::spaceKey) { proc.setParam("play", pf(proc, "play") > .5f ? 0.f : 1.f); return true; }
    return false;
}

void CintaEditor::timerCallback() {
    for (auto* d : decks) d->wave.repaint();
    meter.repaint();
    if (proc.version.load() != lastVersion) { lastVersion = proc.version.load(); presetBox.setSelectedId(proc.currentPreset + 1, juce::dontSendNotification); }
}
