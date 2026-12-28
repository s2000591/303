#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "PluginProcessor.h"
#include "ui/Theme.h"
#include "ui/Tooltip.h"

// Julkaisuversio (release-haara, v1.0.0): Pumin teemamoottori (ui/Theme.h) ja pyöreät nupit teeman väreissä.
// Komponentin alue (properties "area") valitsee väriteemoissa korostusvärin; yksiväriteemoissa kaikki samalla värillä.
class HappoLook : public juce::LookAndFeel_V4
{
public:
    HappoLook();
    void refresh();   // teeman vaihdon jälkeen
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                           juce::Slider&) override;
    void drawGroupComponentOutline (juce::Graphics&, int w, int h, const juce::String& text,
                                    const juce::Justification&, juce::GroupComponent&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return hp::ui::mono (14.0f); }
    juce::Font getPopupMenuFont() override { return hp::ui::mono (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return hp::ui::mono (juce::jmin (14.0f, (float) h * 0.6f), true); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (hp::ui::mono (13.0f, true));
        return l;
    }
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
    void applyTheme();                    // teeman värit komponentteihin (myös testeille)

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
    // edellinen / seuraava -napit valikon viereen: vaihtoehdot läpi korvalla nopeasti
    struct Stepper { juce::ComboBox* box; juce::TextButton prev { juce::String::fromUTF8 ("\xe2\x97\x80") }, next { juce::String::fromUTF8 ("\xe2\x96\xb6") }; };
    std::vector<std::unique_ptr<Stepper>> steppers;
    void addStepper (juce::ComboBox& box);
    void placeWithSteppers (juce::ComboBox& box, juce::Rectangle<int> r);
    static void setArea (juce::Component& c, int area) { c.getProperties().set ("area", area); }

    HappoProcessor& proc;
    HappoLook look;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::map<juce::String, Knob*> byId;

    Group gOsc, gFilter, gAmp, gFlags, gDist, gOut, gBand, gEq, gPhaser, gComp, gSat;
    juce::ComboBox filterBox, presetBox, distBox, startBox, satBox, themeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> distAtt, startAtt, satAtt;
    juce::Label hint;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterAtt;
    juce::TextButton learnSlide { "LEARN" }, learnAccent { "LEARN" };
    juce::TooltipWindow tooltips { this, 500 };
    juce::Rectangle<int> titleArea;

    // slide- ja aksentti-LEDit: pysyvät päällä vähintään 90 ms, jotta lyhytkin isku näkyy
    struct Led { juce::Rectangle<int> r; juce::Colour on; int hold = 0; bool lit = false; };
    Led slideLed { {}, juce::Colour (0xff4cff7a) }, accentLed { {}, juce::Colour (0xffff4a2e) };
    void drawLed (juce::Graphics&, const Led&, const juce::String& text);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HappoEditor)
};
