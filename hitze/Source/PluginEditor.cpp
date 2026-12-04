#include "PluginEditor.h"

using namespace juce;

// ================= Optik =================
HitzeLook::HitzeLook() {
    setColour(Slider::textBoxTextColourId, acc);
    setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour(Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour(Label::textColourId, mute);
    setColour(TextButton::textColourOffId, ink);
    setColour(TextButton::textColourOnId, acc);
    setColour(ComboBox::textColourId, ink);
    setColour(ComboBox::backgroundColourId, panel);
    setColour(ComboBox::outlineColourId, Colours::black);
    setColour(ComboBox::arrowColourId, mute);
    setColour(PopupMenu::backgroundColourId, panel);
    setColour(PopupMenu::textColourId, ink);
    setColour(PopupMenu::highlightedBackgroundColourId, acc);
    setColour(PopupMenu::highlightedTextColourId, Colours::black);
}

void HitzeLook::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) {
    const auto b = Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(4.0f);
    const float r = jmin(b.getWidth(), b.getHeight()) / 2.0f, cx = b.getCentreX(), cy = b.getCentreY();
    const float ang = a0 + pos * (a1 - a0);
    // Bogen
    Path track; track.addCentredArc(cx, cy, r - 2, r - 2, 0, a0, a1, true);
    g.setColour(Colour(0xff3a3a3a)); g.strokePath(track, PathStrokeType(3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    if (pos > 0.003f) { Path v; v.addCentredArc(cx, cy, r - 2, r - 2, 0, a0, ang, true); g.setColour(acc); g.strokePath(v, PathStrokeType(3.0f, PathStrokeType::curved, PathStrokeType::rounded)); }
    // Knopf
    const float kr = r * 0.72f;
    g.setColour(Colour(0xff141414)); g.fillEllipse(cx - kr - 2, cy - kr - 2, 2 * kr + 4, 2 * kr + 4);
    ColourGradient grad(Colour(0xff4a4a4a), cx - kr * 0.3f, cy - kr * 0.4f, Colour(0xff202020), cx + kr, cy + kr, true);
    g.setGradientFill(grad); g.fillEllipse(cx - kr, cy - kr, 2 * kr, 2 * kr);
    // Zeiger
    const float s = std::sin(ang), c = -std::cos(ang);
    g.setColour(ink); g.drawLine(cx + s * kr * 0.35f, cy + c * kr * 0.35f, cx + s * kr * 0.85f, cy + c * kr * 0.85f, 2.5f);
}

void HitzeLook::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    r.removeFromBottom(down ? 1.0f : 2.0f);
    g.setColour(Colours::black); g.fillRoundedRectangle(r.translated(0, down ? 1.0f : 2.0f), 5.0f);
    ColourGradient grad(over ? Colour(0xff3a3a3a) : Colour(0xff333333), 0, r.getY(), over ? Colour(0xff2b2b2b) : Colour(0xff262626), 0, r.getBottom(), false);
    g.setGradientFill(grad); g.fillRoundedRectangle(r, 5.0f);
    const bool on = b.getToggleState();
    g.setColour(on ? acc : Colours::black); g.drawRoundedRectangle(r, 5.0f, 1.0f);
    if (b.getProperties()["led"]) {
        const float d = 7.0f, lx = r.getX() + 10, ly = r.getCentreY() - d / 2;
        if (on) { g.setColour(led.withAlpha(0.35f)); g.fillEllipse(lx - 3, ly - 3, d + 6, d + 6); }
        g.setColour(on ? led : Colour(0xff3b2a24)); g.fillEllipse(lx, ly, d, d);
    }
}

void HitzeLook::drawButtonText(Graphics& g, TextButton& b, bool, bool) {
    g.setFont(label(13.0f));
    g.setColour(b.getToggleState() ? acc : ink);
    auto r = b.getLocalBounds().reduced(4, 0);
    if (b.getProperties()["led"]) r.removeFromLeft(18);
    g.drawFittedText(upper(b.getButtonText()), r, Justification::centred, 1, 0.8f);
}

Label* HitzeLook::createSliderTextBox(Slider& s) {
    auto* l = LookAndFeel_V4::createSliderTextBox(s);
    l->setFont(label(14.0f)); l->setJustificationType(Justification::centred);
    l->setColour(Label::textColourId, acc); l->setColour(Label::outlineColourId, Colours::transparentBlack);
    l->setColour(Label::backgroundColourId, Colours::transparentBlack);
    return l;
}

void HitzeLook::drawLabel(Graphics& g, Label& l) {
    // nur Text, ohne Rahmen (Wertanzeige unter den Reglern und Beschriftungen)
    if (l.isBeingEdited()) return;
    g.setColour(l.findColour(Label::textColourId).withMultipliedAlpha(l.isEnabled() ? 1.0f : 0.5f));
    g.setFont(l.getFont());
    g.drawFittedText(l.getText(), l.getLocalBounds().reduced(2, 0), l.getJustificationType(), 1, 0.8f);
}

void HitzeLook::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&) {
    const auto r = Rectangle<float>(0, 0, (float) w, (float) h).reduced(0.5f);
    g.setColour(oled); g.fillRoundedRectangle(r, 4.0f);
    g.setColour(Colours::black); g.drawRoundedRectangle(r, 4.0f, 1.0f);
    Path p; const float ax = (float) w - 16, ay = (float) h / 2;
    p.addTriangle(ax - 5, ay - 3, ax + 5, ay - 3, ax, ay + 3);
    g.setColour(mute); g.fillPath(p);
}

// ================= Anzeige =================
void HeatDisplay::update(const hitze::Params& prm, const String& title) {
    name = title;
    auto base = prm; base.eCut = 0; base.eDrv = 0; base.lCut = 0; base.analog = 0; base.mix = 1;
    const double sr = 48000;
    { // Kennlinie
        hitze::HeatDSP d; d.prepare(sr, 4); d.p = base;
        const int N = 9600; std::vector<double> L(N), R(N), in(N);
        for (int i = 0; i < N; ++i) in[(size_t) i] = L[(size_t) i] = R[(size_t) i] = 0.6 * std::sin(2 * hitze::kPi * 50 * i / sr);
        for (int i = 0; i < N; i += 128) d.process(L.data() + i, R.data() + i, jmin(128, N - i));
        curve.clear();
        for (int i = N - 960; i < N; ++i) curve.push_back({ (float) in[(size_t) (i - 100)], (float) L[(size_t) i] });
    }
    { // Obertöne
        hitze::HeatDSP d; d.prepare(sr, 4); d.p = base;
        constexpr int order = 13, F = 1 << order; const int N = F + 12288; const double f0 = sr * 171 / F;
        std::vector<double> L((size_t) N), R((size_t) N);
        for (int i = 0; i < N; ++i) L[(size_t) i] = R[(size_t) i] = 0.25 * std::sin(2 * hitze::kPi * f0 * i / sr);
        for (int i = 0; i < N; i += 128) d.process(L.data() + i, R.data() + i, jmin(128, N - i));
        std::vector<float> buf((size_t) (2 * F), 0.0f);
        for (int i = 0; i < F; ++i) {
            const double t = 2 * hitze::kPi * i / F;
            buf[(size_t) i] = (float) (L[(size_t) (N - F + i)] * (0.35875 - 0.48829 * std::cos(t) + 0.14128 * std::cos(2 * t) - 0.01168 * std::cos(3 * t)));
        }
        dsp::FFT fft(order); fft.performFrequencyOnlyForwardTransform(buf.data());
        auto pw = [&](int k) { double m = 0; for (int dd = -3; dd <= 3; ++dd) { const double v = buf[(size_t) (k * 171 + dd)]; m += v * v; } return m; };
        const double p1 = pw(1); double h = 0;
        for (int k = 1; k <= 10; ++k) { const double pk = pw(k); bars[k - 1] = (float) (10 * std::log10(pk / p1 + 1e-20)); if (k > 1) h += pk; }
        thd = std::sqrt(h / p1);
    }
    repaint();
}

void HeatDisplay::paint(Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(Colours::black); g.fillRoundedRectangle(r, 8.0f);
    g.setColour(HitzeLook::oled); g.fillRoundedRectangle(r.reduced(2.0f), 7.0f);
    const auto pix = Colour(0xffe8e6e0), mid = Colour(0xff9a978f), grid = Colour(0xff1b1b1b);
    g.setFont(HitzeLook::mono(17.0f)); g.setColour(pix);
    g.drawText(HitzeLook::upper(name), r.reduced(14, 8).removeFromTop(22), Justification::topLeft);
    const float top = 40, bot = r.getHeight() - 26, half = r.getWidth() * 0.46f;
    // Kennlinie
    if (!curve.empty()) {
        const float cx = half / 2 + 8, cy = (top + bot) / 2, sx = (half - 30) / 2 / 0.6f;
        float my = 0.05f; for (auto& p : curve) my = jmax(my, std::abs(p.y));
        const float sy = (bot - top) / 2 / my;
        g.setColour(grid); g.fillRect(16.0f, cy, half - 16, 1.0f); g.fillRect(cx, top, 1.0f, bot - top);
        Path path; bool first = true;
        for (auto& p : curve) { const float X = cx + p.x * sx, Y = cy - p.y * sy; if (first) path.startNewSubPath(X, Y); else path.lineTo(X, Y); first = false; }
        g.setColour(pix); g.strokePath(path, PathStrokeType(2.0f));
        g.setColour(mid); g.setFont(HitzeLook::mono(15.0f)); g.drawText("KENNLINIE 50 HZ", Rectangle<float>(0, r.getHeight() - 22, half + 16, 18), Justification::centred);
    }
    // Obertöne
    const float x0 = half + 20, bw = (r.getWidth() - x0 - 12) / 10;
    for (int i = 0; i < 10; ++i) {
        const float v = jmax(0.0f, 1 + jmax(-100.0f, bars[i]) / 100), h = v * (bot - top);
        g.setColour(i == 0 ? pix : (i % 2 ? HitzeLook::acc : mid));
        g.fillRect(x0 + i * bw + bw * 0.2f, bot - h, bw * 0.6f, h);
    }
    g.setColour(mid); g.setFont(HitzeLook::mono(15.0f));
    g.drawText("OBERTOENE  K " + String(thd * 100, thd < 0.01 ? 2 : 1).replace(".", ",") + " %", Rectangle<float>(x0, r.getHeight() - 22, r.getWidth() - x0, 18), Justification::centred);
}

// ================= Editor =================
HitzeEditor::Knob& HitzeEditor::addKnob(const String& id, const String& label) {
    auto* k = knobs.add(new Knob());
    k->slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle(Slider::TextBoxBelow, true, 90, 20);
    k->slider.setRotaryParameters(-2.36f + MathConstants<float>::twoPi, 2.36f + MathConstants<float>::twoPi, true);
    k->slider.setDoubleClickReturnValue(true, (double) proc.apvts.getParameterRange(id).convertFrom0to1(proc.apvts.getParameter(id)->getDefaultValue()));
    k->name.setText(HitzeLook::upper(label), dontSendNotification);
    k->name.setFont(HitzeLook::label(13.0f)); k->name.setJustificationType(Justification::centred);
    addAndMakeVisible(k->slider); addAndMakeVisible(k->name);
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, k->slider);
    byId[id] = k;
    return *k;
}

void HitzeEditor::addChoice(ChoiceRow& row, const String& id, const StringArray& names) {
    row.paramId = id;
    for (int i = 0; i < names.size(); ++i) {
        auto* b = row.buttons.add(new TextButton(names[i]));
        b->onClick = [this, id, i] { setChoice(id, i); };
        addAndMakeVisible(b);
    }
}

void HitzeEditor::setChoice(const String& id, int index) {
    if (auto* p = proc.apvts.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float) index)); p->endChangeGesture(); }
}

HitzeEditor::HitzeEditor(HitzeProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&look);
    addAndMakeVisible(display);

    addChoice(circuits, ids::circuit, HitzeProcessor::circuitNames());
    addChoice(filters, ids::filterType, HitzeProcessor::filterNames());
    addChoice(lfoShapes, ids::lfoShape, { "Sinus", "Dreieck", String::fromUTF8("S\xc3\xa4ge"), "Rechteck", "Zufall" });
    addChoice(overs, ids::oversampling, { String::fromUTF8("2\xc3\x97"), String::fromUTF8("4\xc3\x97"), String::fromUTF8("8\xc3\x97") });

    addKnob(ids::drive, "Drive"); addKnob(ids::mix, "Mix"); addKnob(ids::volume, String::fromUTF8("Lautst.")); addKnob(ids::analog, "Analog");
    addKnob(ids::cutoff, "Freq"); addKnob(ids::resonance, "Reso"); addKnob(ids::freqPan, "F-Pan");
    addKnob(ids::bass, "Bass"); addKnob(ids::bassFreq, "Bass Fr"); addKnob(ids::treble, String::fromUTF8("H\xc3\xb6hen")); addKnob(ids::trebleFreq, String::fromUTF8("H\xc3\xb6hen Fr"));
    addKnob(ids::envAttack, "Attack"); addKnob(ids::envRelease, "Release"); addKnob(ids::envToFilter, String::fromUTF8("\xe2\x86\x92 Filter")); addKnob(ids::envToDrive, String::fromUTF8("\xe2\x86\x92 Drive"));
    addKnob(ids::lfoRate, "Tempo"); addKnob(ids::lfoToFilter, String::fromUTF8("\xe2\x86\x92 Filter"));

    onButton.getProperties().set("led", true);
    onButton.onClick = [this] { if (auto* b = proc.apvts.getParameter(ids::bypass)) { const bool by = b->getValue() > 0.5f; b->beginChangeGesture(); b->setValueNotifyingHost(by ? 0.0f : 1.0f); b->endChangeGesture(); } };
    addAndMakeVisible(onButton);
    compButton.getProperties().set("led", true); compButton.setClickingTogglesState(true);
    compAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, ids::levelComp, compButton);
    addAndMakeVisible(compButton);

    // Presets nach Kategorien in Untermenüs
    for (int c = 0; c < hitze::kNumPresetCategories; ++c) {
        PopupMenu sub;
        for (int i = 0; i < hitze::kNumPresets; ++i)
            if (hitze::kPresets[i].cat == c) sub.addItem(i + 1, String::fromUTF8(hitze::kPresets[i].name));
        presetBox.getRootMenu()->addSubMenu(String::fromUTF8(hitze::kPresetCategories[c]), sub);
    }
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0) proc.setCurrentProgram(id - 1); };
    presetBox.setTextWhenNothingSelected("Preset");
    addAndMakeVisible(presetBox);

    setSize(1000, 640);
    startTimerHz(30);
    timerCallback();
}

HitzeEditor::~HitzeEditor() { stopTimer(); setLookAndFeel(nullptr); }

void HitzeEditor::timerCallback() {
    auto syncRow = [this](ChoiceRow& row) {
        const int v = (int) proc.apvts.getRawParameterValue(row.paramId)->load();
        for (int i = 0; i < row.buttons.size(); ++i) if (row.buttons[i]->getToggleState() != (i == v)) row.buttons[i]->setToggleState(i == v, dontSendNotification);
    };
    syncRow(circuits); syncRow(filters); syncRow(lfoShapes); syncRow(overs);
    const bool on = proc.apvts.getRawParameterValue(ids::bypass)->load() < 0.5f;
    if (onButton.getToggleState() != on) { onButton.setToggleState(on, dontSendNotification); onButton.setButtonText(on ? "An" : "Aus"); }
    const bool fOn = (int) proc.apvts.getRawParameterValue(ids::filterType)->load() != 0;
    for (auto* id : { &ids::cutoff, &ids::resonance, &ids::freqPan }) { auto* k = byId[*id]; k->slider.setAlpha(fOn ? 1.0f : 0.35f); k->name.setAlpha(fOn ? 1.0f : 0.35f); }

    const auto q = proc.currentParams();
    const bool changed = !shownOnce || !(q == lastShown);
    if (changed) {
        lastShown = q; shownOnce = true;
        auto title = HitzeProcessor::circuitNames()[q.circ];
        if (q.ftype) title += " / " + HitzeProcessor::filterNames()[q.ftype];
        display.update(q, title);
    }
}

void HitzeEditor::paint(Graphics& g) {
    g.fillAll(Colour(0xff121212));
    auto body = getLocalBounds().reduced(10).toFloat();
    g.setColour(Colours::black); g.fillRoundedRectangle(body.translated(0, 3), 12.0f);
    g.setColour(HitzeLook::body); g.fillRoundedRectangle(body, 12.0f);
    g.setFont(HitzeLook::label(26.0f)); g.setColour(HitzeLook::ink);
    g.drawText("HITZE", 28, 20, 140, 32, Justification::centredLeft);
    g.setFont(HitzeLook::label(13.0f)); g.setColour(HitzeLook::mute);
    g.drawText(String::fromUTF8("ANALOGE S\xc3\x84TTIGUNG"), 120, 22, 200, 30, Justification::centredLeft);
    auto section = [&](Rectangle<int> r, const String& t) {
        g.setColour(HitzeLook::panel); g.fillRoundedRectangle(r.toFloat(), 9.0f);
        g.setColour(Colours::black); g.drawRoundedRectangle(r.toFloat(), 9.0f, 1.0f);
        g.setColour(HitzeLook::mute); g.setFont(HitzeLook::label(13.0f));
        g.drawText(t, r.getX() + 12, r.getY() + 6, r.getWidth() - 24, 16, Justification::centredLeft);
    };
    section(secDrive, "DRIVE"); section(secFilter, "FILTER"); section(secEq, "EQ"); section(secEnv, String::fromUTF8("H\xc3\x9cLLKURVENFOLGER")); section(secLfo, "LFO");
    g.setColour(HitzeLook::mute); g.setFont(HitzeLook::label(13.0f));
    g.drawText("SCHALTUNG", circuits.buttons[0]->getX(), circuits.buttons[0]->getY() - 20, 200, 16, Justification::centredLeft);
}

void HitzeEditor::layoutKnobs(Rectangle<int> area, std::initializer_list<Knob*> list) {
    area = area.withTrimmedTop(24).reduced(6, 4);
    const int w = area.getWidth() / (int) list.size();
    for (auto* k : list) {
        auto cell = area.removeFromLeft(w);
        k->name.setBounds(cell.removeFromTop(16));
        k->slider.setBounds(cell.reduced(2, 0));
    }
}

void HitzeEditor::resized() {
    auto r = getLocalBounds().reduced(22, 18);
    // Kopfzeile
    auto top = r.removeFromTop(40);
    onButton.setBounds(top.removeFromRight(86).reduced(0, 3));
    top.removeFromRight(8);
    compButton.setBounds(top.removeFromRight(170).reduced(0, 3));
    top.removeFromRight(8);
    for (int i = overs.buttons.size() - 1; i >= 0; --i) { overs.buttons[i]->setBounds(top.removeFromRight(48).reduced(2, 3)); }
    top.removeFromRight(10);
    presetBox.setBounds(top.removeFromRight(230).reduced(0, 4));
    r.removeFromTop(12);
    // Anzeige und Schaltungen
    auto mid = r.removeFromTop(220);
    display.setBounds(mid.removeFromLeft(470));
    mid.removeFromLeft(14);
    auto circ = mid.removeFromTop(100).withTrimmedTop(20);
    const int cw = circ.getWidth() / 4;
    for (int i = 0; i < 8; ++i) circuits.buttons[i]->setBounds(circ.getX() + (i % 4) * cw, circ.getY() + (i / 4) * 40, cw - 6, 36);
    auto fl = mid.withTrimmedTop(16);
    for (int i = 0; i < 8; ++i) filters.buttons[i]->setBounds(fl.getX() + (i % 4) * cw, fl.getY() + (i / 4) * 40, cw - 6, 36);
    r.removeFromTop(12);
    // Reglerreihen
    auto row1 = r.removeFromTop(150);
    secDrive = row1.removeFromLeft(row1.getWidth() * 4 / 11); row1.removeFromLeft(8);
    secFilter = row1.removeFromLeft(row1.getWidth() * 3 / 7); row1.removeFromLeft(8);
    secEq = row1;
    layoutKnobs(secDrive, { byId[ids::drive], byId[ids::mix], byId[ids::volume], byId[ids::analog] });
    layoutKnobs(secFilter, { byId[ids::cutoff], byId[ids::resonance], byId[ids::freqPan] });
    layoutKnobs(secEq, { byId[ids::bass], byId[ids::bassFreq], byId[ids::treble], byId[ids::trebleFreq] });
    r.removeFromTop(10);
    auto row2 = r;
    secEnv = row2.removeFromLeft(row2.getWidth() / 2); row2.removeFromLeft(8);
    secLfo = row2;
    layoutKnobs(secEnv, { byId[ids::envAttack], byId[ids::envRelease], byId[ids::envToFilter], byId[ids::envToDrive] });
    auto lfoArea = secLfo;
    auto shapes = lfoArea.withTrimmedTop(24).removeFromRight(lfoArea.getWidth() / 2).reduced(8, 4);
    const int sh = shapes.getHeight() / 5;
    for (int i = 0; i < 5; ++i) lfoShapes.buttons[i]->setBounds(shapes.getX(), shapes.getY() + i * sh, shapes.getWidth(), sh - 4);
    layoutKnobs(lfoArea.withWidth(lfoArea.getWidth() / 2), { byId[ids::lfoRate], byId[ids::lfoToFilter] });
}
