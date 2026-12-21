#pragma once
#include "PluginProcessor.h"

namespace UI
{
inline const juce::Colour bg     (0xffe4e8ea);
inline const juce::Colour panel  (0xfff2f4f5);
inline const juce::Colour cell   (0xffd5d9dc);
inline const juce::Colour yellow (0xfff2e83a);
inline const juce::Colour dark   (0xff161b26);
inline const juce::Colour grey   (0xff8a9099);
}

//==============================================================================
class MatrixLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MatrixLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh,
                       juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool over, bool down) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
};

//==============================================================================
class LedButton : public juce::ToggleButton
{
public:
    enum Style { Big, Row, Dot };
    LedButton (const juce::String& text, Style s) : juce::ToggleButton (text), style (s) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    Style style;
};

//==============================================================================
class ScopeDisplay : public juce::Component
{
public:
    explicit ScopeDisplay (StepMatrixProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    StepMatrixProcessor& proc;
};

//==============================================================================
class MainPage : public juce::Component
{
public:
    explicit MainPage (StepMatrixProcessor&);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    StepMatrixProcessor& proc;
    ScopeDisplay scope;
    juce::Slider inKnob, outKnob;
    std::unique_ptr<LedButton> fxButtons[SM::numFx];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inA, outA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> btnA[SM::numFx];
};

//==============================================================================
class TablePage : public juce::Component
{
public:
    explicit TablePage (StepMatrixProcessor&);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void refreshAllButtons();
private:
    bool cellAt (juce::Point<int> p, int& row, int& step) const;
    juce::Rectangle<float> cellRect (int row, int step) const;

    StepMatrixProcessor& proc;
    juce::Rectangle<float> gridArea, timeline;
    bool paintValue = true;

    juce::ComboBox lengthBox;
    juce::TextButton allButtons[SM::numFx], randomizeButton { "RANDOMIZE" }, clearButton { "CLEAR" };
    std::unique_ptr<LedButton> rowButtons[SM::numFx];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lenA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> rowA[SM::numFx];
};

//==============================================================================
class FxPanel : public juce::Component
{
public:
    FxPanel (StepMatrixProcessor&, int fxIndex);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    int fx;
    LedButton led { "", LedButton::Dot };
    juce::ComboBox mode;
    juce::Slider k1, k2, s1, s2, mix;
    juce::Label n1, n2, n3, n4, mixLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ledA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a1, a2, a3, a4, aMix;
};

class FxPage : public juce::Component
{
public:
    explicit FxPage (StepMatrixProcessor&);
    void resized() override;
private:
    std::unique_ptr<FxPanel> panels[SM::numFx];
};

//==============================================================================
class StepMatrixEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StepMatrixEditor (StepMatrixProcessor&);
    ~StepMatrixEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showPage (int index);
    void stepPreset (int delta);

    MatrixLookAndFeel laf;
    StepMatrixProcessor& proc;

    MainPage mainPage;
    TablePage tablePage;
    FxPage fxPage;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::TextButton tabButtons[3];
    LedButton powerButton { "", LedButton::Dot };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerA;

    int currentPage = 0;
    float uiLevel = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StepMatrixEditor)
};
