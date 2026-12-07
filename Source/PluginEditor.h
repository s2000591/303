#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "PluginProcessor.h"
#include "ui/Tooltip.h"

class HappoLook : public juce::LookAndFeel_V4
{
public:
    HappoLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                           juce::Slider&) override;
    void drawGroupComponentOutline (juce::Graphics&, int w, int h, const juce::String& text,
                                    const juce::Justification&, juce::GroupComponent&) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override
        { return kh::ui::tooltipBounds (t, p, a); }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override { kh::ui::drawTooltip (*this, g, t, w, h); }
};

class HappoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HappoEditor (HappoProcessor&);
    ~HappoEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void pollNow() { timerCallback(); }   // testeille: lue LEDit heti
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
    // v0.7.0: edellinen / seuraava -napit valikon viereen (käyttäjä 5.12. / 7.12.): vaihtoehdot läpi korvalla nopeasti
    struct Stepper { juce::ComboBox* box; juce::TextButton prev { juce::String::fromUTF8 ("\xe2\x97\x80") }, next { juce::String::fromUTF8 ("\xe2\x96\xb6") }; };
    std::vector<std::unique_ptr<Stepper>> steppers;
    void addStepper (juce::ComboBox& box);
    void placeWithSteppers (juce::ComboBox& box, juce::Rectangle<int> r);

    HappoProcessor& proc;
    HappoLook look;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::map<juce::String, Knob*> byId;

    Group gOsc, gFilter, gAmp, gFlags, gDist, gOut, gBand, gEq, gPhaser, gComp, gSat;
    juce::ComboBox filterBox, presetBox, distBox, startBox, satBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> distAtt, startAtt, satAtt;
    juce::Label filterLabel, title, hint;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterAtt;
    juce::TextButton learnSlide { "Opi" }, learnAccent { "Opi" };
    juce::TooltipWindow tooltips { this, 500 };

    // slide- ja aksentti-LEDit: pysyvät päällä vähintään 90 ms, jotta lyhytkin isku näkyy
    struct Led { juce::Rectangle<int> r; juce::Colour on; int hold = 0; bool lit = false; };
    Led slideLed { {}, juce::Colour (0xff4cff7a) }, accentLed { {}, juce::Colour (0xffff4a2e) };
    void drawLed (juce::Graphics&, const Led&, const juce::String& text);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HappoEditor)
};
