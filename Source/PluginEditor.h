#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "PluginProcessor.h"

class HappoLook : public juce::LookAndFeel_V4
{
public:
    HappoLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                           juce::Slider&) override;
    void drawGroupComponentOutline (juce::Graphics&, int w, int h, const juce::String& text,
                                    const juce::Justification&, juce::GroupComponent&) override;
};

class HappoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HappoEditor (HappoProcessor&);
    ~HappoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    using Group = juce::GroupComponent;

    void timerCallback() override;
    Knob& knob (const char* pid, const juce::String& name, juce::Slider::SliderStyle style = juce::Slider::RotaryHorizontalVerticalDrag);
    void placeRow (juce::Rectangle<int> area, std::initializer_list<Knob*> ks);
    void updateEnablement();

    HappoProcessor& proc;
    HappoLook look;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::map<juce::String, Knob*> byId;

    Group gOsc, gFilter, gAmp, gFlags, gDist, gOut, gBand, gEq, gPhaser, gComp;
    juce::ComboBox filterBox, presetBox, distBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> distAtt;
    juce::Label filterLabel, title, hint;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterAtt;
    juce::TextButton learnSlide { "Opi" }, learnAccent { "Opi" };
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HappoEditor)
};
