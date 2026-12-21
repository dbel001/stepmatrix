#include "PluginEditor.h"

using namespace juce;

//==============================================================================
// Look and feel
//==============================================================================
MatrixLookAndFeel::MatrixLookAndFeel()
{
    setColour (Slider::textBoxTextColourId, UI::dark);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, UI::dark);
    setColour (ComboBox::textColourId, UI::yellow);
    setColour (ComboBox::arrowColourId, UI::yellow);
    setColour (PopupMenu::backgroundColourId, UI::dark);
    setColour (PopupMenu::textColourId, Colours::white);
    setColour (PopupMenu::highlightedBackgroundColourId, UI::yellow);
    setColour (PopupMenu::highlightedTextColourId, UI::dark);
    setColour (TextButton::buttonColourId, UI::panel);
    setColour (TextButton::buttonOnColourId, UI::yellow);
    setColour (TextButton::textColourOffId, UI::dark);
    setColour (TextButton::textColourOnId, UI::dark);
}

Font MatrixLookAndFeel::getComboBoxFont (ComboBox&) { return Font (FontOptions (14.0f)); }
Font MatrixLookAndFeel::getLabelFont (Label&)       { return Font (FontOptions (12.0f)); }
Font MatrixLookAndFeel::getTextButtonFont (TextButton&, int) { return Font (FontOptions (13.0f)); }

void MatrixLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                          float start, float end, Slider&)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float d = std::min (b.getWidth(), b.getHeight());
    auto r = b.withSizeKeepingCentre (d, d);
    const auto c = r.getCentre();
    const float rad = d * 0.5f;
    const float angle = start + pos * (end - start);

    Path track;
    track.addCentredArc (c.x, c.y, rad - 2.0f, rad - 2.0f, 0.0f, start, end, true);
    g.setColour (UI::cell);
    g.strokePath (track, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));

    if (pos > 0.002f)
    {
        Path v;
        v.addCentredArc (c.x, c.y, rad - 2.0f, rad - 2.0f, 0.0f, start, angle, true);
        g.setColour (UI::yellow);
        g.strokePath (v, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    const float kr = rad * 0.68f;
    g.setColour (Colours::white);
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (Colour (0x22000000));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

    Path p;
    p.addRoundedRectangle (-1.5f, -kr + 2.0f, 3.0f, kr * 0.5f, 1.5f);
    g.setColour (UI::dark);
    g.fillPath (p, AffineTransform::rotation (angle).translated (c.x, c.y));
}

void MatrixLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float sliderPos,
                                          float minPos, float maxPos,
                                          Slider::SliderStyle style, Slider& s)
{
    if (style == Slider::LinearVertical)
    {
        const float cx = (float) x + (float) w * 0.5f;
        const float top = (float) y + 6.0f, bottom = (float) (y + h) - 6.0f;
        g.setColour (UI::cell);
        g.fillRoundedRectangle (cx - 3.0f, top, 6.0f, bottom - top, 3.0f);
        g.setColour (UI::yellow);
        g.fillRoundedRectangle (cx - 3.0f, sliderPos, 6.0f, std::max (0.0f, bottom - sliderPos), 3.0f);

        auto thumb = Rectangle<float> (22.0f, 12.0f).withCentre ({ cx, sliderPos });
        g.setColour (Colours::white);
        g.fillRoundedRectangle (thumb, 4.0f);
        g.setColour (Colour (0x30000000));
        g.drawRoundedRectangle (thumb, 4.0f, 1.0f);
        g.setColour (UI::grey);
        g.fillRect (thumb.getCentreX() - 6.0f, thumb.getCentreY() - 0.5f, 12.0f, 1.0f);
    }
    else if (style == Slider::LinearHorizontal)
    {
        const float cy = (float) y + (float) h * 0.5f;
        const float left = (float) x + 6.0f, right = (float) (x + w) - 6.0f;
        g.setColour (UI::cell);
        g.fillRoundedRectangle (left, cy - 3.0f, right - left, 6.0f, 3.0f);
        g.setColour (UI::yellow);
        g.fillRoundedRectangle (left, cy - 3.0f, std::max (0.0f, sliderPos - left), 6.0f, 3.0f);

        auto thumb = Rectangle<float> (12.0f, 18.0f).withCentre ({ sliderPos, cy });
        g.setColour (Colours::white);
        g.fillRoundedRectangle (thumb, 4.0f);
        g.setColour (Colour (0x30000000));
        g.drawRoundedRectangle (thumb, 4.0f, 1.0f);
    }
    else
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, s);
    }
}

void MatrixLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto b = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (UI::dark);
    g.fillRoundedRectangle (b, 7.0f);
    Path arrow;
    arrow.addTriangle ((float) w - 18.0f, (float) h * 0.5f - 2.5f,
                       (float) w - 8.0f,  (float) h * 0.5f - 2.5f,
                       (float) w - 13.0f, (float) h * 0.5f + 3.0f);
    g.setColour (UI::yellow.withAlpha (0.85f));
    g.fillPath (arrow);
}

void MatrixLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (down ? UI::cell : (over ? Colours::white : UI::panel.brighter (0.4f)));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Colour (0x22000000));
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
    if (b.getToggleState())
    {
        g.setColour (UI::yellow);
        g.fillRoundedRectangle (r.getX() + r.getWidth() * 0.2f, r.getBottom() - 4.5f,
                                r.getWidth() * 0.6f, 3.0f, 1.5f);
    }
}

//==============================================================================
// LedButton
//==============================================================================
void LedButton::paintButton (Graphics& g, bool over, bool)
{
    auto b = getLocalBounds().toFloat().reduced (1.5f);
    const bool on = getToggleState();

    if (style == Dot)
    {
        const float d = std::min (b.getWidth(), b.getHeight()) - 6.0f;
        auto c = b.withSizeKeepingCentre (d, d);
        if (on)
        {
            g.setColour (UI::yellow.withAlpha (0.35f));
            g.fillEllipse (c.expanded (3.0f));
        }
        g.setColour (on ? UI::yellow : UI::cell);
        g.fillEllipse (c);
        g.setColour (Colour (0x33000000));
        g.drawEllipse (c, 1.0f);
        return;
    }

    g.setColour (over ? Colours::white : UI::panel.brighter (0.4f));
    g.fillRoundedRectangle (b, style == Big ? 16.0f : 9.0f);
    g.setColour (Colour (0x22000000));
    g.drawRoundedRectangle (b, style == Big ? 16.0f : 9.0f, 1.0f);

    g.setColour (on ? UI::dark : UI::grey);
    g.setFont (style == Big ? 16.0f : 13.0f);
    g.drawText (getButtonText(), getLocalBounds().reduced (14, 0),
                style == Big ? Justification::centredLeft : Justification::centredLeft);

    if (style == Big)
    {
        const float d = 12.0f;
        auto c = Rectangle<float> (d, d).withCentre ({ b.getRight() - 18.0f, b.getY() + 18.0f });
        if (on)
        {
            g.setColour (UI::yellow.withAlpha (0.35f));
            g.fillEllipse (c.expanded (3.0f));
        }
        g.setColour (on ? UI::yellow : UI::cell);
        g.fillEllipse (c);
    }
}

//==============================================================================
// Display (Main)
//==============================================================================
void ScopeDisplay::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (UI::dark);
    g.fillRoundedRectangle (b, 14.0f);

    const int step = proc.getCurrentStep();
    String active;
    for (int e = 0; e < SM::numFx; ++e)
        if (proc.isFxEnabled (e) && proc.getCell (e, step))
            active << SM::fxNames[e] << "   ";

    g.setColour (UI::yellow);
    g.setFont (14.0f);
    g.drawText ("ACTIVE: " + (active.isEmpty() ? String ("-") : active),
                20, 12, getWidth() - 40, 20, Justification::centredLeft);

    auto wb = Rectangle<float> (20.0f, 42.0f, b.getWidth() - 40.0f, b.getHeight() - 84.0f);
    const int N = 128;
    const int w0 = proc.waveW.load();
    const float bw = wb.getWidth() / (float) N;
    for (int k = 0; k < N; ++k)
    {
        const float v = std::min (1.0f, proc.waveHist[(size_t) ((w0 + k) % N)].load());
        const float hh = std::max (2.0f, v * wb.getHeight());
        g.setColour (UI::yellow.withAlpha (0.25f + 0.75f * (float) k / (float) N));
        g.fillRoundedRectangle (wb.getX() + (float) k * bw, wb.getCentreY() - hh * 0.5f, bw * 0.65f, hh, 1.0f);
    }

    // barra dei 16 step
    auto sb = Rectangle<float> (20.0f, b.getBottom() - 36.0f, b.getWidth() - 40.0f, 6.0f);
    const float sw = sb.getWidth() / (float) SM::numSteps;
    for (int s = 0; s < SM::numSteps; ++s)
    {
        g.setColour (s == step ? UI::yellow : Colour (0xff3a4254));
        g.fillRoundedRectangle (sb.getX() + (float) s * sw + 1.0f, sb.getY(), sw - 2.0f, sb.getHeight(), 2.0f);
    }

    static const char* lenNames[4] = { "1/2 BAR", "1 BAR", "2 BARS", "4 BARS" };
    const int li = jlimit (0, 3, (int) std::lround (proc.apvts.getRawParameterValue ("length")->load()));
    g.setColour (UI::yellow.withAlpha (0.8f));
    g.setFont (12.0f);
    g.drawText ("PATTERN " + String (lenNames[li]) + "  |  BPM " + String (proc.bpmShown.load(), 1)
                    + "  |  STEP " + String (step + 1) + "/16",
                20, getHeight() - 26, 500, 18, Justification::centredLeft);
    g.drawText (String (proc.srShown.load() / 1000.0, 1) + "kHz  32bit float",
                getWidth() - 220, getHeight() - 26, 200, 18, Justification::centredRight);
}

//==============================================================================
// Main page
//==============================================================================
MainPage::MainPage (StepMatrixProcessor& p) : proc (p), scope (p)
{
    addAndMakeVisible (scope);

    auto setupKnob = [this] (Slider& s)
    {
        s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 18);
        s.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (s);
    };
    setupKnob (inKnob);
    setupKnob (outKnob);
    inA  = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "in", inKnob);
    outA = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "out", outKnob);

    for (int e = 0; e < SM::numFx; ++e)
    {
        fxButtons[e] = std::make_unique<LedButton> (SM::fxNames[e], LedButton::Big);
        fxButtons[e]->setClickingTogglesState (true);
        addAndMakeVisible (*fxButtons[e]);
        btnA[e] = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (
            proc.apvts, SM::pid (e, "on"), *fxButtons[e]);
    }
}

void MainPage::paint (Graphics& g)
{
    g.setColour (UI::dark);
    g.setFont (14.0f);
    g.drawText ("INPUT", inKnob.getX(), inKnob.getY() - 26, inKnob.getWidth(), 20, Justification::centred);
    g.drawText ("OUTPUT", outKnob.getX(), outKnob.getY() - 26, outKnob.getWidth(), 20, Justification::centred);
}

void MainPage::resized()
{
    scope.setBounds (10, 8, getWidth() - 20, 200);
    inKnob.setBounds (30, 270, 150, 170);
    outKnob.setBounds (getWidth() - 180, 270, 150, 170);

    const int bw = 150, bh = 84, gap = 22;
    const int totalW = 4 * bw + 3 * gap;
    const int x0 = (getWidth() - totalW) / 2;
    for (int e = 0; e < SM::numFx; ++e)
    {
        const int col = e % 4, row = e / 4;
        fxButtons[e]->setBounds (x0 + col * (bw + gap), 250 + row * (bh + gap), bw, bh);
    }
}

//==============================================================================
// Table page
//==============================================================================
TablePage::TablePage (StepMatrixProcessor& p) : proc (p)
{
    lengthBox.addItem ("1/2 BAR", 1);
    lengthBox.addItem ("1 BAR", 2);
    lengthBox.addItem ("2 BARS", 3);
    lengthBox.addItem ("4 BARS", 4);
    addAndMakeVisible (lengthBox);
    lenA = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "length", lengthBox);

    for (int e = 0; e < SM::numFx; ++e)
    {
        rowButtons[e] = std::make_unique<LedButton> (SM::fxNames[e], LedButton::Row);
        rowButtons[e]->setClickingTogglesState (true);
        addAndMakeVisible (*rowButtons[e]);
        rowA[e] = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (
            proc.apvts, SM::pid (e, "on"), *rowButtons[e]);

        allButtons[e].setButtonText ("ALL");
        allButtons[e].onClick = [this, e]
        {
            bool all = true;
            for (int s = 0; s < SM::numSteps; ++s) all = all && proc.getCell (e, s);
            for (int s = 0; s < SM::numSteps; ++s) proc.setCell (e, s, ! all);
            refreshAllButtons();
            repaint();
        };
        addAndMakeVisible (allButtons[e]);
    }

    randomizeButton.onClick = [this] { proc.randomize(); refreshAllButtons(); repaint(); };
    clearButton.onClick     = [this] { proc.clearGrid();  refreshAllButtons(); repaint(); };
    addAndMakeVisible (randomizeButton);
    addAndMakeVisible (clearButton);
}

void TablePage::refreshAllButtons()
{
    for (int e = 0; e < SM::numFx; ++e)
    {
        bool all = true;
        for (int s = 0; s < SM::numSteps; ++s) all = all && proc.getCell (e, s);
        allButtons[e].setToggleState (all, dontSendNotification);
    }
}

void TablePage::resized()
{
    lengthBox.setBounds (10, 10, 130, 36);
    timeline = { 190.0f, 10.0f, (float) getWidth() - 200.0f, 36.0f };
    gridArea = { 205.0f, 66.0f, (float) getWidth() - 215.0f, 352.0f };

    const float rowH = gridArea.getHeight() / (float) SM::numFx;
    for (int e = 0; e < SM::numFx; ++e)
    {
        const int y = (int) (gridArea.getY() + (float) e * rowH);
        rowButtons[e]->setBounds (10, y + 4, 140, (int) rowH - 8);
        allButtons[e].setBounds (156, y + 8, 40, (int) rowH - 16);
    }
    randomizeButton.setBounds (10, (int) gridArea.getBottom() + 14, 130, 34);
    clearButton.setBounds (148, (int) gridArea.getBottom() + 14, 70, 34);
}

Rectangle<float> TablePage::cellRect (int row, int step) const
{
    const float gap = 10.0f;
    const float cw = (gridArea.getWidth() - 3.0f * gap) / (float) SM::numSteps;
    const float ch = gridArea.getHeight() / (float) SM::numFx;
    return { gridArea.getX() + (float) step * cw + (float) (step / 4) * gap,
             gridArea.getY() + (float) row * ch, cw, ch };
}

bool TablePage::cellAt (Point<int> p, int& row, int& step) const
{
    for (int r = 0; r < SM::numFx; ++r)
        for (int s = 0; s < SM::numSteps; ++s)
            if (cellRect (r, s).contains (p.toFloat())) { row = r; step = s; return true; }
    return false;
}

void TablePage::paint (Graphics& g)
{
    // timeline scura con playhead
    g.setColour (UI::dark);
    g.fillRoundedRectangle (timeline, 10.0f);
    for (int s = 0; s <= SM::numSteps; ++s)
    {
        const float x = timeline.getX() + 12.0f + (timeline.getWidth() - 24.0f) * (float) s / (float) SM::numSteps;
        const float len = (s % 4 == 0) ? 14.0f : 7.0f;
        g.setColour (Colour (0xff4a5266));
        g.fillRect (x - 0.5f, timeline.getBottom() - 6.0f - len, 1.0f, len);
    }
    const float px = timeline.getX() + 12.0f + (timeline.getWidth() - 24.0f) * proc.patternPos.load();
    g.setColour (UI::yellow);
    g.fillRect (px - 1.0f, timeline.getY() + 4.0f, 2.0f, timeline.getHeight() - 8.0f);

    // celle
    const int cur = proc.getCurrentStep();
    for (int r = 0; r < SM::numFx; ++r)
        for (int s = 0; s < SM::numSteps; ++s)
        {
            auto c = cellRect (r, s).reduced (3.0f);
            const bool on = proc.getCell (r, s);
            const bool enabled = proc.isFxEnabled (r);
            g.setColour (on ? (enabled ? UI::yellow : UI::yellow.withAlpha (0.4f)) : UI::cell);
            g.fillRoundedRectangle (c, 6.0f);
            if (s == cur)
            {
                g.setColour (UI::dark.withAlpha (0.55f));
                g.drawRoundedRectangle (c, 6.0f, 1.5f);
            }
        }

    // piccole parentesi sopra ogni gruppo da 4 step
    g.setColour (Colour (0x33000000));
    for (int grp = 0; grp < 4; ++grp)
    {
        auto a = cellRect (0, grp * 4);
        auto z = cellRect (0, grp * 4 + 3);
        g.fillRect (a.getX() + 3.0f, gridArea.getY() - 8.0f, z.getRight() - a.getX() - 6.0f, 1.5f);
    }
}

void TablePage::mouseDown (const MouseEvent& e)
{
    int r, s;
    if (cellAt (e.getPosition(), r, s))
    {
        paintValue = ! proc.getCell (r, s);
        proc.setCell (r, s, paintValue);
        refreshAllButtons();
        repaint();
    }
}

void TablePage::mouseDrag (const MouseEvent& e)
{
    int r, s;
    if (cellAt (e.getPosition(), r, s) && proc.getCell (r, s) != paintValue)
    {
        proc.setCell (r, s, paintValue);
        refreshAllButtons();
        repaint();
    }
}

//==============================================================================
// FX page
//==============================================================================
FxPanel::FxPanel (StepMatrixProcessor& proc, int fxIndex) : fx (fxIndex)
{
    led.setClickingTogglesState (true);
    addAndMakeVisible (led);
    ledA = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, SM::pid (fx, "on"), led);

    for (int i = 0; i < 3; ++i) mode.addItem (SM::modeNames[fx][i], i + 1);
    addAndMakeVisible (mode);
    modeA = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, SM::pid (fx, "mode"), mode);

    auto knob = [this] (Slider& s)
    {
        s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (Slider::TextBoxBelow, false, 54, 16);
        s.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (s);
    };
    auto fader = [this] (Slider& s)
    {
        s.setSliderStyle (Slider::LinearVertical);
        s.setTextBoxStyle (Slider::TextBoxBelow, false, 52, 16);
        addAndMakeVisible (s);
    };
    knob (k1); knob (k2); fader (s1); fader (s2);
    mix.setSliderStyle (Slider::LinearHorizontal);
    mix.setTextBoxStyle (Slider::TextBoxRight, false, 44, 18);
    addAndMakeVisible (mix);

    a1 = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, SM::pid (fx, "p0"), k1);
    a2 = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, SM::pid (fx, "p1"), k2);
    a3 = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, SM::pid (fx, "p2"), s1);
    a4 = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, SM::pid (fx, "p3"), s2);
    aMix = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, SM::pid (fx, "mix"), mix);

    auto name = [this] (Label& l, const char* t)
    {
        l.setText (t, dontSendNotification);
        l.setJustificationType (Justification::centred);
        l.setColour (Label::textColourId, UI::dark);
        addAndMakeVisible (l);
    };
    name (n1, SM::paramNames[fx][0]);
    name (n2, SM::paramNames[fx][1]);
    name (n3, SM::paramNames[fx][2]);
    name (n4, SM::paramNames[fx][3]);
    name (mixLabel, "MIX");
}

void FxPanel::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (UI::panel);
    g.fillRoundedRectangle (b, 14.0f);
    g.setColour (Colour (0x22000000));
    g.drawRoundedRectangle (b, 14.0f, 1.0f);

    g.setColour (UI::dark);
    g.setFont (14.0f);
    g.drawText (SM::fxNames[fx], 14, 8, getWidth() - 50, 22, Justification::centredLeft);
}

void FxPanel::resized()
{
    auto r = getLocalBounds().reduced (8);
    led.setBounds (r.removeFromTop (24).removeFromRight (24));
    r.removeFromTop (4);
    mode.setBounds (r.removeFromTop (26));
    r.removeFromTop (8);

    auto kn = r.removeFromTop (100);
    k1.setBounds (kn.removeFromLeft (kn.getWidth() / 2));
    k2.setBounds (kn);

    auto nl = r.removeFromTop (16);
    n1.setBounds (nl.removeFromLeft (nl.getWidth() / 2));
    n2.setBounds (nl);
    r.removeFromTop (6);

    auto sl = r.removeFromTop (196);
    s1.setBounds (sl.removeFromLeft (sl.getWidth() / 2));
    s2.setBounds (sl);

    auto nl2 = r.removeFromTop (16);
    n3.setBounds (nl2.removeFromLeft (nl2.getWidth() / 2));
    n4.setBounds (nl2);
    r.removeFromTop (8);

    mixLabel.setBounds (r.removeFromTop (14));
    mix.setBounds (r.removeFromTop (24));
}

FxPage::FxPage (StepMatrixProcessor& p)
{
    for (int e = 0; e < SM::numFx; ++e)
    {
        panels[e] = std::make_unique<FxPanel> (p, e);
        addAndMakeVisible (*panels[e]);
    }
}

void FxPage::resized()
{
    const int gap = 6;
    const int w = (getWidth() - 7 * gap) / SM::numFx;
    for (int e = 0; e < SM::numFx; ++e)
        panels[e]->setBounds (e * (w + gap), 0, w, getHeight());
}

//==============================================================================
// Editor
//==============================================================================
StepMatrixEditor::StepMatrixEditor (StepMatrixProcessor& p)
    : AudioProcessorEditor (&p), proc (p), mainPage (p), tablePage (p), fxPage (p)
{
    setLookAndFeel (&laf);
    setSize (1060, 640);

    addAndMakeVisible (mainPage);
    addAndMakeVisible (tablePage);
    addAndMakeVisible (fxPage);

    for (int i = 0; i < StepMatrixProcessor::getNumPresets(); ++i)
        presetBox.addItem (StepMatrixProcessor::getPresetName (i), i + 1);
    presetBox.setSelectedItemIndex (proc.getPresetIndex(), dontSendNotification);
    presetBox.onChange = [this] { proc.loadPreset (presetBox.getSelectedItemIndex()); tablePage.refreshAllButtons(); };
    addAndMakeVisible (presetBox);

    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    powerButton.setClickingTogglesState (true);
    addAndMakeVisible (powerButton);
    powerA = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "power", powerButton);

    const char* names[3] = { "MAIN", "TABLE", "FX" };
    for (int i = 0; i < 3; ++i)
    {
        tabButtons[i].setButtonText (names[i]);
        tabButtons[i].setClickingTogglesState (true);
        tabButtons[i].setRadioGroupId (101);
        tabButtons[i].onClick = [this, i] { showPage (i); };
        addAndMakeVisible (tabButtons[i]);
    }
    tabButtons[0].setToggleState (true, dontSendNotification);
    showPage (0);
    tablePage.refreshAllButtons();

    startTimerHz (30);
}

StepMatrixEditor::~StepMatrixEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void StepMatrixEditor::showPage (int index)
{
    currentPage = index;
    mainPage.setVisible (index == 0);
    tablePage.setVisible (index == 1);
    fxPage.setVisible (index == 2);
    repaint();
}

void StepMatrixEditor::stepPreset (int delta)
{
    const int n = StepMatrixProcessor::getNumPresets();
    proc.loadPreset ((proc.getPresetIndex() + delta + n) % n);
    presetBox.setSelectedItemIndex (proc.getPresetIndex(), dontSendNotification);
    tablePage.refreshAllButtons();
}

void StepMatrixEditor::timerCallback()
{
    if (presetBox.getSelectedItemIndex() != proc.getPresetIndex())
        presetBox.setSelectedItemIndex (proc.getPresetIndex(), dontSendNotification);

    uiLevel = std::max (proc.outLevel.load(), uiLevel * 0.85f);

    if (currentPage == 0) mainPage.repaint();
    if (currentPage == 1) tablePage.repaint();
    repaint (0, 600, getWidth(), 40);
}

void StepMatrixEditor::resized()
{
    presetBox.setBounds (560, 22, 300, 38);
    prevButton.setBounds (868, 22, 38, 38);
    nextButton.setBounds (910, 22, 38, 38);
    powerButton.setBounds (968, 20, 44, 44);

    const juce::Rectangle<int> pages (20, 82, getWidth() - 40, 478);
    mainPage.setBounds (pages);
    tablePage.setBounds (pages);
    fxPage.setBounds (pages);

    tabButtons[0].setBounds (getWidth() / 2 - 215, 570, 130, 32);
    tabButtons[1].setBounds (getWidth() / 2 - 65, 570, 130, 32);
    tabButtons[2].setBounds (getWidth() / 2 + 85, 570, 130, 32);
}

void StepMatrixEditor::paint (Graphics& g)
{
    g.fillAll (UI::bg);

    // logo
    Path star;
    star.addStar ({ 52.0f, 42.0f }, 8, 7.0f, 24.0f, 0.0f);
    g.setColour (UI::dark);
    g.fillPath (star);
    g.setFont (FontOptions (36.0f, Font::bold));
    g.drawText ("MATRIX", 90, 20, 320, 44, Justification::centredLeft);

    // footer
    g.setFont (FontOptions (13.0f, Font::bold));
    g.setColour (UI::dark);
    g.drawText ("STEPMATRIX", 24, 610, 200, 20, Justification::centredLeft);
    g.drawText ("OUTPUT", getWidth() - 330, 610, 60, 20, Justification::centredRight);

    const int segs = 16;
    const float db = Decibels::gainToDecibels (uiLevel, -60.0f);
    const int lit = jlimit (0, segs, (int) std::lround ((db + 60.0f) / 60.0f * (float) segs));
    for (int i = 0; i < segs; ++i)
    {
        g.setColour (i < lit ? UI::yellow : UI::cell);
        g.fillRoundedRectangle ((float) (getWidth() - 260 + i * 14), 614.0f, 11.0f, 12.0f, 2.0f);
    }
}
