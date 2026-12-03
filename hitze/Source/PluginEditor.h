#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "PluginProcessor.h"

// Optik im Stil eines dunklen Hardware-Geräts: Drehregler mit orangem Bogen, Tasten mit LED
class HitzeLook : public juce::LookAndFeel_V4 {
public:
    static inline const juce::Colour body { 0xff1c1c1c }, panel { 0xff242424 }, line { 0xff363636 }, ink { 0xffe4e2dc },
        mute { 0xff8d8b86 }, acc { 0xffff6a2b }, led { 0xffff4d1a }, oled { 0xff050505 };
    HitzeLook();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return label(13.0f); }
    juce::Label* createSliderTextBox(juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return label(14.0f); }
    void drawLabel(juce::Graphics&, juce::Label&) override;
    static juce::String upper(const juce::String& s) { return s.toUpperCase().replace(juce::String::fromUTF8("\xc3\xa4"), juce::String::fromUTF8("\xc3\x84")).replace(juce::String::fromUTF8("\xc3\xb6"), juce::String::fromUTF8("\xc3\x96")).replace(juce::String::fromUTF8("\xc3\xbc"), juce::String::fromUTF8("\xc3\x9c")); }
    static juce::Font label(float size) { return juce::Font(juce::FontOptions(size, juce::Font::bold)); }
    static juce::Font mono(float size) { return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), size, juce::Font::plain)); }
};

// Kennlinie bei 50 Hz und Obertonspektrum bei 1 kHz, offline gemessen mit einer eigenen Instanz
class HeatDisplay : public juce::Component {
public:
    void update(const hitze::Params& p, const juce::String& title);
    void paint(juce::Graphics&) override;
private:
    std::vector<juce::Point<float>> curve;
    float bars[10] {};
    double thd = 0;
    juce::String name;
};

class HitzeEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit HitzeEditor(HitzeProcessor&);
    ~HitzeEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct Knob {
        juce::Slider slider;
        juce::Label name;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    struct ChoiceRow {
        juce::String paramId;
        juce::OwnedArray<juce::TextButton> buttons;
    };
    void timerCallback() override;
    Knob& addKnob(const juce::String& id, const juce::String& label);
    void addChoice(ChoiceRow& row, const juce::String& id, const juce::StringArray& names);
    void setChoice(const juce::String& id, int index);
    void layoutKnobs(juce::Rectangle<int> area, std::initializer_list<Knob*> knobs);

    HitzeProcessor& proc;
    HitzeLook look;
    HeatDisplay display;
    juce::OwnedArray<Knob> knobs;
    std::map<juce::String, Knob*> byId;
    ChoiceRow circuits, filters, lfoShapes, overs;
    juce::TextButton onButton { "An" }, compButton { "Pegelausgleich" };
    juce::ComboBox presetBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> compAtt;
    hitze::Params lastShown; bool shownOnce = false;
    juce::Rectangle<int> secDrive, secFilter, secEq, secEnv, secLfo;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HitzeEditor)
};
