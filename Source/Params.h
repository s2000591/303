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
    inline constexpr auto wave = "wave", sub = "sub", tune = "tune", oscStart = "oscStart";
    inline constexpr auto filterType = "filterType", cutoff = "cutoff", reso = "reso", envMod = "envMod",
                          decay = "decay", accent = "accent", drive = "drive", acid = "acid", keyTrack = "keyTrack";
    inline constexpr auto ampDecay = "ampDecay", slideTime = "slideTime";
    inline constexpr auto slideKey = "slideKey", accentKey = "accentKey", accentVel = "accentVel";
    inline constexpr auto dist = "dist", tone = "tone", distMix = "distMix", distType = "distType";
    inline constexpr auto bandFreq = "bandFreq", bandFocus = "bandFocus";
    inline constexpr auto eqLow = "eqLow", eqMid = "eqMid", eqHigh = "eqHigh";
    inline constexpr auto phAmount = "phAmount", phRate = "phRate", phFeedback = "phFeedback";
    inline constexpr auto mbSquash = "mbSquash", mbScream = "mbScream";
    inline constexpr auto satModel = "satModel", satDrive = "satDrive", satChar = "satChar", satTone = "satTone", satMix = "satMix";
    inline constexpr auto volume = "volume";
}

// Uudet tyypit aina loppuun, jotta tallennetut indeksit pysyvät.
inline const juce::StringArray& filterTypeNames()
{
    static const juce::StringArray n { "Rubber Duck (303)", "Wool Sweater", "Shrimp LP", "Shrimp BP", "Shrimp HP",
                                       "Moog", "SEM", "MS-20 (Korg35)", "IR3109 (Juno)", "Polivoks", "Wasp", "Steiner-Parker", "VCS3",
                                       "Z-plane (vowel)", "Serge VCFQ (BP)", "Plastic 12 dB (2002)", "Plastic 24 dB (2002)",
                                       "Plastic Moog (2002)", "MS-20 (OTA)", "MRG LPF/a" };
    return n;
}

inline const juce::StringArray& satModelNames()
{
    static const juce::StringArray n { "Off", "Tape", "Tube", "Transformer", "Console" };
    return n;
}
inline const juce::StringArray& distTypeNames()
{
    static const juce::StringArray n { "RAT", "Overdrive (TS)", "Fuzz (Muff)", "Wavefolder", "Bitcrusher",
                                       "TS808", "Big Muff", "DS-1", "Distortion+", "Fuzz Face", "Octavia", "HM-2", "Klon" };
    return n;
}
inline const juce::StringArray& oscStartNames()
{
    static const juce::StringArray n { "Start: free", "Start: edge", "Start: zero" };
    return n;
}
inline const juce::StringArray& phaserRateNames()
{
    static const juce::StringArray n { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16" };
    return n;
}

// Nuotin nimi: Cubase/FL-tyyliin ei ole yhtä standardia, joten näytetään
// aina myös MIDI-numero. Tässä keski-C (60) = C3 kuten Cubasessa.
inline juce::String noteName (int n)
{
    if (n < 0) return "Off";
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
    fl (id::wave, "Wave", { 0.0f, 1.0f }, 0.0f, "", [] (float x, int) {
        return x < 0.02f ? String ("Saw") : x > 0.98f ? String ("Square") : String (roundToInt (x * 100.0f)) + " % square"; });
    fl (id::sub, "Sub", { 0.0f, 1.0f }, 0.0f, "", pct);
    fl (id::tune, "Tune", { -12.0f, 12.0f }, 0.0f, "st", [] (float x, int) { return String (x, 2) + " st"; });
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::oscStart, 1 }, u8 ("Osc Start"), oscStartNames(), 0));

    // SUODIN
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::filterType, 1 }, u8 ("Filter"),
                                                         filterTypeNames(), 0));
    // logaritminen: jokainen oktaavi vie yhtä paljon nupin liikettä (60 Hz .. 5 kHz,
    // keskellä ~550 Hz). Env Mod ja aksentti voivat viedä tämän yli.
    auto logRange = [] (float lo, float hi)
    {
        return NormalisableRange<float> (lo, hi,
            [] (float a, float b, float x) { return a * std::pow (b / a, x); },
            [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); });
    };
    fl (id::cutoff, "Cutoff", logRange (60.0f, 5000.0f), 400.0f, "Hz",
        [] (float x, int) { return x < 1000.0f ? String (roundToInt (x)) + " Hz" : String (x / 1000.0f, 2) + " kHz"; });
    fl (id::reso, "Resonance", { 0.0f, 1.0f }, 0.75f, "", pct);
    fl (id::envMod, "Env Mod", { 0.0f, 1.0f }, 0.55f, "", pct);
    fl (id::decay, "Decay", skewed (0.05f, 3.0f, 0.5f), 0.5f, "s", secs);
    fl (id::accent, "Accent", { 0.0f, 1.0f }, 0.65f, "", pct);
    fl (id::drive, "Drive", { 0.0f, 1.0f }, 0.0f, "", pct);
    fl (id::acid, "Character", { 0.0f, 1.0f }, 1.0f, "", pct);
    fl (id::keyTrack, "Key Track", { 0.0f, 1.0f }, 0.0f, "", pct);

    // VCA JA SLIDE
    fl (id::ampDecay, "VCA Decay", skewed (0.05f, 10.0f, 1.5f), 3.0f, "s",
        [secs] (float x, int n) { return x >= 9.9f ? String (u8 ("∞")) : secs (x, n); });
    fl (id::slideTime, "Slide Time", skewed (0.005f, 0.5f, 0.06f), 0.06f, "s", secs);
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { id::slideKey, 1 }, u8 ("Slide Note"), -1, 127, 12,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int n, int) { return noteName (n); })));
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { id::accentKey, 1 }, u8 ("Accent Note"), -1, 127, 14,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int n, int) { return noteName (n); })));
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { id::accentVel, 1 }, u8 ("Accent Velocity"), 1, 128, 100,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int n, int) {
            return n >= 128 ? String ("Off") : String (u8 ("≥ ")) + String (n); })));

    // SÄRÖ (RAT-tyyppinen)
    fl (id::dist, "Distortion", { 0.0f, 1.0f }, 0.55f, "", pct);
    fl (id::tone, "Dist Tone", { 0.0f, 1.0f }, 0.55f, "", pct);
    fl (id::distMix, "Dist Mix", { 0.0f, 1.0f }, 0.0f, "", pct);
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::distType, 1 }, u8 ("Dist Type"),
                                                         distTypeNames(), 0));
    auto hz = [] (float x, int) { return x < 1000.0f ? String (roundToInt (x)) + " Hz" : String (x / 1000.0f, 2) + " kHz"; };
    fl (id::bandFreq, "Dist Band", logRange (200.0f, 2000.0f), 600.0f, "Hz", hz);
    fl (id::bandFocus, "Band Focus", { 0.0f, 1.0f }, 0.0f, "", pct);

    // SATURAATIO (kirjaston kfx::Saturaatio)
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::satModel, 1 }, u8 ("Saturation Model"), satModelNames(), 0));
    fl (id::satDrive, "Saturation", { 0.0f, 1.0f }, 0.4f, "", pct);
    fl (id::satChar, "Sat Character", { 0.0f, 1.0f }, 0.5f, "", pct);
    fl (id::satTone, "Sat Tone", { -1.0f, 1.0f }, 0.0f, "", [] (float x, int) { return String (roundToInt (x * 100.0f)) + " %"; });
    fl (id::satMix, "Sat Mix", { 0.0f, 1.0f }, 1.0f, "", pct);

    // EQ
    auto db = [] (float x, int) { return (x > 0.05f ? "+" : "") + String (x, 1) + " dB"; };
    fl (id::eqLow, "EQ Low", { -12.0f, 12.0f }, 0.0f, "dB", db);
    fl (id::eqMid, "EQ Mid", { -12.0f, 12.0f }, 0.0f, "dB", db);
    fl (id::eqHigh, "EQ High", { -12.0f, 12.0f }, 0.0f, "dB", db);

    // PHASER
    fl (id::phAmount, "Phaser Amount", { 0.0f, 1.0f }, 0.0f, "", pct);
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::phRate, 1 }, u8 ("Phaser Rate"),
                                                         phaserRateNames(), 2));
    fl (id::phFeedback, "Phaser Feedback", { 0.0f, 0.95f }, 0.4f, "", pct);

    // PURISTUS (multiband)
    fl (id::mbSquash, "Squash", { 0.0f, 1.0f }, 0.0f, "", pct);
    fl (id::mbScream, "Scream", { -1.0f, 1.0f }, 0.0f, "", [] (float x, int) {
        return std::abs (x) < 0.02f ? String ("0 %") : (x > 0 ? "+" : "") + String (roundToInt (x * 100.0f)) + " %"; });

    fl (id::volume, "Volume", { -36.0f, 6.0f }, 0.0f, "dB", [] (float x, int) { return String (x, 1) + " dB"; });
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
        { "Basic 303", {} },
        { "Squelch", { { id::reso, 0.92f }, { id::envMod, 0.75f }, { id::cutoff, 250.0f }, { id::decay, 0.35f }, { id::accent, 0.85f } } },
        { "RAT Acid",
          { { id::reso, 0.85f }, { id::envMod, 0.6f }, { id::cutoff, 300.0f }, { id::dist, 0.7f }, { id::tone, 0.45f }, { id::distMix, 1.0f } } },
        { "Sweater Acid", { { id::filterType, 1.0f }, { id::reso, 0.85f }, { id::acid, 1.0f }, { id::drive, 0.4f } } },
        { "Thick Sweater", { { id::filterType, 1.0f }, { id::reso, 0.6f }, { id::acid, 0.0f }, { id::drive, 0.3f },
                                { id::envMod, 0.4f }, { id::sub, 0.4f }, { id::volume, -10.0f } } },
        { "Goa Roller", { { id::filterType, 1.0f }, { id::acid, 0.3f }, { id::reso, 0.55f }, { id::cutoff, 180.0f },
                         { id::envMod, 0.45f }, { id::decay, 0.18f }, { id::ampDecay, 0.25f }, { id::volume, -2.0f } } },
        { "Square Chip", { { id::wave, 1.0f }, { id::filterType, 2.0f }, { id::reso, 0.3f }, { id::cutoff, 2500.0f },
                           { id::envMod, 0.2f }, { id::decay, 0.15f }, { id::ampDecay, 0.4f }, { id::volume, -14.0f } } },
        { "Shrimp BP", { { id::filterType, 3.0f }, { id::reso, 0.8f }, { id::drive, 0.5f }, { id::cutoff, 600.0f } } },
        { "Drone Howl", { { id::filterType, 1.0f }, { id::acid, 0.0f }, { id::reso, 0.8f }, { id::envMod, 0.0f },
                           { id::ampDecay, 10.0f }, { id::sub, 0.6f }, { id::cutoff, 700.0f }, { id::dist, 0.4f },
                           { id::tone, 0.3f }, { id::distMix, 0.5f }, { id::volume, -9.0f } } },
        { "Screaming Shrimp", { { id::filterType, 2.0f }, { id::cutoff, 700.0f }, { id::reso, 0.89f }, { id::envMod, 0.45f },
                            { id::accent, 0.7f }, { id::drive, 0.5f }, { id::dist, 0.85f }, { id::tone, 0.7f }, { id::distMix, 0.8f },
                            { id::bandFreq, 600.0f }, { id::bandFocus, 0.6f }, { id::mbSquash, 0.45f }, { id::mbScream, 0.6f }, { id::volume, -3.0f } } },
        { "Goa Phaser", { { id::reso, 0.85f }, { id::cutoff, 350.0f }, { id::envMod, 0.6f }, { id::dist, 0.6f }, { id::tone, 0.5f },
                          { id::distMix, 1.0f }, { id::phAmount, 0.8f }, { id::phRate, 1.0f }, { id::phFeedback, 0.6f },
                          { id::mbSquash, 0.3f } } },
        { "TS Screecher", { { id::reso, 0.88f }, { id::cutoff, 300.0f }, { id::envMod, 0.65f }, { id::distType, 1.0f },
                           { id::dist, 0.8f }, { id::tone, 0.6f }, { id::distMix, 1.0f }, { id::bandFreq, 700.0f },
                           { id::bandFocus, 0.5f }, { id::volume, -8.0f } } },
        { "Fuzz Acid", { { id::reso, 0.8f }, { id::cutoff, 280.0f }, { id::distType, 2.0f }, { id::dist, 0.6f }, { id::tone, 0.4f },
                          { id::distMix, 1.0f }, { id::eqLow, 3.0f }, { id::mbSquash, 0.3f } } },
        { "Folded Acid", { { id::reso, 0.8f }, { id::cutoff, 320.0f }, { id::distType, 3.0f }, { id::dist, 0.5f }, { id::tone, 0.6f },
                           { id::distMix, 0.8f }, { id::phAmount, 0.4f }, { id::phRate, 3.0f } } },
        { "Bit Acid", { { id::reso, 0.85f }, { id::cutoff, 300.0f }, { id::distType, 4.0f }, { id::dist, 0.6f }, { id::tone, 0.7f },
                          { id::distMix, 0.7f }, { id::eqHigh, -3.0f } } },
        { "OTT Acid", { { id::reso, 0.85f }, { id::cutoff, 300.0f }, { id::dist, 0.7f }, { id::tone, 0.5f }, { id::distMix, 1.0f },
                         { id::bandFocus, 0.4f }, { id::mbSquash, 0.9f }, { id::mbScream, 0.5f } } },
        // pedaalimallit (kirjaston kfx::Dist)
        { "Octavia Shriek", { { id::reso, 0.85f }, { id::cutoff, 320.0f }, { id::envMod, 0.6f }, { id::distType, 10.0f },
                               { id::dist, 0.6f }, { id::tone, 0.6f }, { id::distMix, 0.9f }, { id::mbSquash, 0.3f } } },
        { "Chainsaw", { { id::reso, 0.75f }, { id::cutoff, 260.0f }, { id::envMod, 0.55f }, { id::distType, 11.0f },
                            { id::dist, 0.8f }, { id::tone, 0.9f }, { id::distMix, 1.0f }, { id::volume, -6.0f } } },
        { "Sputtering Fuzz Face", { { id::reso, 0.8f }, { id::cutoff, 300.0f }, { id::envMod, 0.6f }, { id::distType, 9.0f },
                                 { id::dist, 0.7f }, { id::tone, 0.15f }, { id::distMix, 1.0f }, { id::ampDecay, 0.5f }, { id::volume, 5.0f } } },
        { "Muff Wall", { { id::reso, 0.7f }, { id::cutoff, 400.0f }, { id::envMod, 0.5f }, { id::sub, 0.3f }, { id::distType, 6.0f },
                          { id::dist, 0.7f }, { id::tone, 0.35f }, { id::distMix, 1.0f }, { id::eqLow, 2.0f }, { id::volume, -4.0f } } },
        { "TS808 Acid", { { id::reso, 0.88f }, { id::cutoff, 300.0f }, { id::envMod, 0.65f }, { id::distType, 5.0f },
                           { id::dist, 0.7f }, { id::tone, 0.6f }, { id::distMix, 1.0f }, { id::volume, -3.0f } } },
        { "Klon Growl", { { id::filterType, 1.0f }, { id::acid, 1.0f }, { id::reso, 0.8f }, { id::distType, 12.0f },
                         { id::dist, 0.5f }, { id::tone, 0.5f }, { id::distMix, 1.0f } } },
        { "DS-1 Acid", { { id::reso, 0.85f }, { id::cutoff, 330.0f }, { id::envMod, 0.6f }, { id::distType, 7.0f },
                          { id::dist, 0.6f }, { id::tone, 0.55f }, { id::distMix, 1.0f }, { id::volume, -3.0f } } },
        { "Distortion+ Acid", { { id::reso, 0.85f }, { id::cutoff, 300.0f }, { id::envMod, 0.6f }, { id::distType, 8.0f },
                                 { id::dist, 0.75f }, { id::tone, 0.5f }, { id::distMix, 1.0f } } },
        // klassikkosuotimet (kirjaston kh::ClassicFilter)
        { "Moog Acid", { { id::filterType, 5.0f }, { id::reso, 0.85f }, { id::cutoff, 280.0f }, { id::envMod, 0.65f }, { id::drive, 0.35f },
                          { id::dist, 0.5f }, { id::tone, 0.45f }, { id::distMix, 0.5f }, { id::volume, 2.0f } } },
        { "MS-20 Screamer", { { id::filterType, 7.0f }, { id::reso, 0.9f }, { id::cutoff, 320.0f }, { id::envMod, 0.6f }, { id::drive, 0.5f },
                             { id::accent, 0.75f } } },
        { "Polivoks Crunch", { { id::filterType, 9.0f }, { id::reso, 0.93f }, { id::cutoff, 300.0f }, { id::envMod, 0.6f }, { id::drive, 0.7f },
                              { id::mbSquash, 0.3f } } },
        { "Wasp Buzz", { { id::filterType, 10.0f }, { id::wave, 1.0f }, { id::reso, 0.85f }, { id::cutoff, 400.0f }, { id::envMod, 0.5f },
                           { id::drive, 0.6f }, { id::phAmount, 0.4f }, { id::phRate, 3.0f } } },
        { "Steiner Shriek", { { id::filterType, 11.0f }, { id::reso, 0.88f }, { id::cutoff, 260.0f }, { id::envMod, 0.7f }, { id::drive, 0.4f },
                               { id::accent, 0.8f } } },
        { "VCS3 Space Acid", { { id::filterType, 12.0f }, { id::reso, 0.9f }, { id::cutoff, 350.0f }, { id::envMod, 0.55f }, { id::drive, 0.3f },
                                 { id::phAmount, 0.5f }, { id::phRate, 1.0f }, { id::phFeedback, 0.6f }, { id::volume, 2.0f } } },
        { "SEM Notch", { { id::filterType, 6.0f }, { id::acid, 0.5f }, { id::reso, 0.85f }, { id::cutoff, 450.0f }, { id::envMod, 0.6f },
                        { id::sub, 0.4f }, { id::volume, 6.0f } } },
        { "Juno Acid", { { id::filterType, 8.0f }, { id::reso, 0.85f }, { id::cutoff, 300.0f }, { id::envMod, 0.6f }, { id::wave, 1.0f },
                          { id::sub, 0.3f } } },
        { "Z-plane Talker", { { id::filterType, 13.0f }, { id::acid, 0.3f }, { id::reso, 0.7f }, { id::cutoff, 700.0f }, { id::envMod, 0.5f },
                              { id::dist, 0.4f }, { id::distMix, 0.4f }, { id::volume, 3.0f } } },
        { "Serge Ringer", { { id::filterType, 14.0f }, { id::reso, 0.9f }, { id::cutoff, 400.0f }, { id::envMod, 0.6f }, { id::keyTrack, 1.0f }, { id::volume, 2.0f } } },
        // v0.6.1: Muovi (2002) -suotimet, vertailukohta 2000-luvun alun freeware-happoon
        { "Freeware Acid 2002", { { id::filterType, 17.0f }, { id::reso, 0.85f }, { id::cutoff, 320.0f }, { id::envMod, 0.6f }, { id::drive, 0.3f } } },
        { "Glassy Biquad", { { id::filterType, 16.0f }, { id::reso, 0.6f }, { id::cutoff, 380.0f }, { id::envMod, 0.55f }, { id::wave, 1.0f } } },
        // v0.6.3: MRG LPF/a (mitattu demovideosta): resonanssi ohentaa bassoa, Drive (= GAIN) tuo sen takaisin
        { "MRG Acid", { { id::filterType, 19.0f }, { id::reso, 0.82f }, { id::cutoff, 260.0f }, { id::envMod, 0.65f }, { id::drive, 0.55f } } },
    };
    return p;
}
} // namespace hp
