#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include <vector>
#include "Engine.h"

namespace hp
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

namespace id
{
    inline constexpr auto wave = "wave", sub = "sub", tune = "tune";
    inline constexpr auto filterType = "filterType", cutoff = "cutoff", reso = "reso", envMod = "envMod",
                          decay = "decay", accent = "accent", drive = "drive", acid = "acid", keyTrack = "keyTrack";
    inline constexpr auto ampDecay = "ampDecay", slideTime = "slideTime";
    inline constexpr auto slideKey = "slideKey", accentKey = "accentKey", accentVel = "accentVel";
    inline constexpr auto dist = "dist", tone = "tone", distMix = "distMix";
    inline constexpr auto volume = "volume";
}

// Uudet tyypit aina loppuun, jotta tallennetut indeksit pysyvät.
inline const juce::StringArray& filterTypeNames()
{
    static const juce::StringArray n { "Kumiankka (303)", "Villapaita", "Katkarapu LP", "Katkarapu BP", "Katkarapu HP" };
    return n;
}

// Nuotin nimi: Cubase/FL-tyyliin ei ole yhtä standardia, joten näytetään
// aina myös MIDI-numero. Tässä keski-C (60) = C3 kuten Cubasessa.
inline juce::String noteName (int n)
{
    if (n < 0) return "Pois";
    return juce::MidiMessage::getMidiNoteName (n, true, true, 3) + " (" + juce::String (n) + ")";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    auto fl = [&] (const char* pid, const char* name, NormalisableRange<float> r, float def, const char* unit = "",
                   std::function<String (float, int)> toText = nullptr)
    {
        auto attr = AudioParameterFloatAttributes().withLabel (unit);
        if (toText) attr = attr.withStringFromValueFunction (toText);
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { pid, 1 }, u8 (name), r, def, attr));
    };
    auto skewed = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };
    auto pct = [] (float x, int) { return String (roundToInt (x * 100.0f)) + " %"; };
    auto secs = [] (float x, int) { return x < 1.0f ? String (roundToInt (x * 1000.0f)) + " ms" : String (x, 2) + " s"; };

    // OSKILLAATTORI
    fl (id::wave, "Aalto", { 0.0f, 1.0f }, 0.0f, "", [] (float x, int) {
        return x < 0.02f ? String ("Saha") : x > 0.98f ? String ("Kantti") : String (roundToInt (x * 100.0f)) + " % kantti"; });
    fl (id::sub, "Sub", { 0.0f, 1.0f }, 0.0f, "", pct);
    fl (id::tune, "Viritys", { -12.0f, 12.0f }, 0.0f, "st", [] (float x, int) { return String (x, 2) + " st"; });

    // SUODIN
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::filterType, 1 }, u8 ("Suodin"),
                                                         filterTypeNames(), 0));
    fl (id::cutoff, "Cutoff", skewed (30.0f, 8000.0f, 500.0f), 400.0f, "Hz",
        [] (float x, int) { return x < 1000.0f ? String (roundToInt (x)) + " Hz" : String (x / 1000.0f, 2) + " kHz"; });
    fl (id::reso, "Resonanssi", { 0.0f, 1.0f }, 0.75f, "", pct);
    fl (id::envMod, "Env Mod", { 0.0f, 1.0f }, 0.55f, "", pct);
    fl (id::decay, "Decay", skewed (0.05f, 3.0f, 0.5f), 0.5f, "s", secs);
    fl (id::accent, "Aksentti", { 0.0f, 1.0f }, 0.65f, "", pct);
    fl (id::drive, "Drive", { 0.0f, 1.0f }, 0.0f, "", pct);
    fl (id::acid, "Happo", { 0.0f, 1.0f }, 1.0f, "", pct);
    fl (id::keyTrack, "Seuranta", { 0.0f, 1.0f }, 0.0f, "", pct);

    // VCA JA SLIDE
    fl (id::ampDecay, "VCA-decay", skewed (0.05f, 10.0f, 1.5f), 3.0f, "s",
        [secs] (float x, int n) { return x >= 9.9f ? String (u8 ("∞")) : secs (x, n); });
    fl (id::slideTime, "Slide-aika", skewed (0.005f, 0.5f, 0.06f), 0.06f, "s", secs);
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { id::slideKey, 1 }, u8 ("Slide-nuotti"), -1, 127, 12,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int n, int) { return noteName (n); })));
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { id::accentKey, 1 }, u8 ("Aksenttinuotti"), -1, 127, 14,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int n, int) { return noteName (n); })));
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { id::accentVel, 1 }, u8 ("Aksentti-velocity"), 1, 128, 100,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int n, int) {
            return n >= 128 ? String ("Pois") : String (u8 ("≥ ")) + String (n); })));

    // SÄRÖ (RAT-tyyppinen)
    fl (id::dist, "Särö", { 0.0f, 1.0f }, 0.55f, "", pct);
    fl (id::tone, "Sävy", { 0.0f, 1.0f }, 0.55f, "", pct);
    fl (id::distMix, "Särö-mix", { 0.0f, 1.0f }, 0.0f, "", pct);

    fl (id::volume, "Voimakkuus", { -36.0f, 6.0f }, 0.0f, "dB", [] (float x, int) { return String (x, 1) + " dB"; });
    return { v.begin(), v.end() };
}

struct Preset
{
    const char* name;
    std::map<const char*, float> values; // vain oletuksista poikkeavat
};

inline const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> p {
        { "Perus 303", {} },
        { "Squelch", { { id::reso, 0.92f }, { id::envMod, 0.75f }, { id::cutoff, 250.0f }, { id::decay, 0.35f }, { id::accent, 0.85f } } },
        { "RAT-happo",
          { { id::reso, 0.85f }, { id::envMod, 0.6f }, { id::cutoff, 300.0f }, { id::dist, 0.7f }, { id::tone, 0.45f }, { id::distMix, 1.0f } } },
        { "Villapaita-happo", { { id::filterType, 1.0f }, { id::reso, 0.85f }, { id::acid, 1.0f }, { id::drive, 0.4f } } },
        { "Villapaita paksu", { { id::filterType, 1.0f }, { id::reso, 0.6f }, { id::acid, 0.0f }, { id::drive, 0.3f },
                                { id::envMod, 0.4f }, { id::sub, 0.4f }, { id::volume, -10.0f } } },
        { "Goa-rulla", { { id::filterType, 1.0f }, { id::acid, 0.3f }, { id::reso, 0.55f }, { id::cutoff, 180.0f },
                         { id::envMod, 0.45f }, { id::decay, 0.18f }, { id::ampDecay, 0.25f }, { id::volume, -2.0f } } },
        { "Kantti-chip", { { id::wave, 1.0f }, { id::filterType, 2.0f }, { id::reso, 0.3f }, { id::cutoff, 2500.0f },
                           { id::envMod, 0.2f }, { id::decay, 0.15f }, { id::ampDecay, 0.4f }, { id::volume, -14.0f } } },
        { "Katkarapu BP", { { id::filterType, 3.0f }, { id::reso, 0.8f }, { id::drive, 0.5f }, { id::cutoff, 600.0f } } },
        { "Drone-ulina", { { id::filterType, 1.0f }, { id::acid, 0.0f }, { id::reso, 0.8f }, { id::envMod, 0.0f },
                           { id::ampDecay, 10.0f }, { id::sub, 0.6f }, { id::cutoff, 700.0f }, { id::dist, 0.4f },
                           { id::tone, 0.3f }, { id::distMix, 0.5f }, { id::volume, -9.0f } } },
    };
    return p;
}
} // namespace hp
