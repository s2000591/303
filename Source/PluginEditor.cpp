#include "PluginEditor.h"

using namespace juce;
namespace ui = hp::ui;

namespace
{
// komponentin alueen paletti (properties "area"; -1 = perus)
ui::Pal palOf (const Component& c)
{
    for (auto* p = &c; p != nullptr; p = p->getParentComponent())
        if (p->getProperties().contains ("area")) return ui::area ((int) p->getProperties()["area"]);
    return ui::base();
}
// paneelin pohja: hieman taustaa vaaleampi (vaaleassa teemassa tummempi)
Colour panelOf (const ui::Pal& p) { return p.bg.interpolatedWith (p.dim, ui::light() ? 0.18f : 0.22f); }
}

// ---------------------------------------------------------------------------
HappoLook::HappoLook() { refresh(); }

void HappoLook::refresh()
{
    const auto& p = ui::base();
    const auto panel = panelOf (p);
    setColour (ResizableWindow::backgroundColourId, p.bg);
    setColour (TooltipWindow::backgroundColourId, p.bg.withAlpha (0.96f));
    setColour (TooltipWindow::textColourId, p.bright);
    setColour (TooltipWindow::outlineColourId, p.mid.withAlpha (0.7f));
    setColour (Slider::textBoxTextColourId, p.bright);
    setColour (Slider::textBoxOutlineColourId, p.dim);
    setColour (Slider::textBoxBackgroundColourId, p.bg);
    setColour (Slider::textBoxHighlightColourId, p.mid.withAlpha (0.4f));
    setColour (Label::textColourId, p.mid);
    setColour (Label::textWhenEditingColourId, p.bright);
    setColour (Label::backgroundWhenEditingColourId, p.bg);
    setColour (Label::outlineWhenEditingColourId, p.mid);
    setColour (TextEditor::textColourId, p.bright);
    setColour (TextEditor::backgroundColourId, p.bg);
    setColour (TextEditor::highlightColourId, p.mid.withAlpha (0.4f));
    setColour (CaretComponent::caretColourId, p.bright);
    setColour (ComboBox::backgroundColourId, p.bg);
    setColour (ComboBox::outlineColourId, p.dim);
    setColour (ComboBox::textColourId, p.bright);
    setColour (ComboBox::arrowColourId, p.mid);
    setColour (PopupMenu::backgroundColourId, p.bg);
    setColour (PopupMenu::textColourId, p.mid);
    setColour (PopupMenu::highlightedBackgroundColourId, p.dim);
    setColour (PopupMenu::highlightedTextColourId, p.bright);
    setColour (PopupMenu::headerTextColourId, p.bright);
    setColour (TextButton::buttonColourId, panel);
    setColour (TextButton::buttonOnColourId, p.mid);
    setColour (TextButton::textColourOffId, p.mid);
    setColour (TextButton::textColourOnId, p.bg);
    setColour (Slider::backgroundColourId, panel);
    setColour (Slider::trackColourId, p.mid);
    setColour (ScrollBar::thumbColourId, p.dim);
}

Typeface::Ptr HappoLook::getTypefaceForFont (const Font& f)
{
    // kaikki teksti (nimet, arvot, valikot, tooltipit) IBM Plex Monolla kuten Pumissa
    if (f.getTypefaceName() == Font::getDefaultSansSerifFontName() || f.getTypefaceName() == Font::getDefaultMonospacedFontName())
        return ui::monoTypeface (f.isBold());
    return LookAndFeel_V4::getTypefaceForFont (f);
}

// Vektorinuppi (käyttäjä 7.12.2026: "tee vector"): oskilloskooppimainen ohut rengas, asteikon ruksit, arvo nupin sisällä.
// Ruksit palavat arvoon asti (kaksisuuntaisissa keskeltä), väriteemoissa hehkuen; osoitin on piste renkaalla.
void HappoLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto p = palOf (s);
    const auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (2.0f);
    const float R = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.0f;
    const float lo = jmin (from, pos), hi = jmax (from, pos);
    const bool glow = p.colored && s.isEnabled();

    // asteikko: 21 ruksia, joka viides pidempi
    const int n = 20;
    for (int i = 0; i <= n; ++i)
    {
        const float v = (float) i / (float) n, a = start + v * (end - start);
        const bool on = v >= lo - 1.0e-4f && v <= hi + 1.0e-4f && hi - lo > 1.0e-4f;
        const float r0 = R - 7.0f, r1 = (i % 5 == 0) ? R : R - 3.5f;
        const Line<float> ln (c.getPointOnCircumference (r0, a), c.getPointOnCircumference (r1, a));
        if (on && glow) { g.setColour (p.mid.withAlpha (0.22f)); g.drawLine (ln, 3.5f); }
        g.setColour ((on ? p.mid : p.dim).withMultipliedAlpha (alpha));
        g.drawLine (ln, on ? 1.4f : 1.0f);
    }
    // rengas
    const float rr = R - 11.0f;
    if (glow)
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (p.mid.withAlpha (0.06f * (float) (4 - i)));
            g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 1.0f + 2.2f * (float) i);
        }
    g.setColour ((s.isMouseOverOrDragging() ? p.bright : p.mid).withMultipliedAlpha (alpha));
    g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 1.2f);
    // osoitin: piste renkaalla
    const auto dot = c.getPointOnCircumference (rr, ang);
    if (glow) { g.setColour (p.bright.withAlpha (0.3f)); g.fillEllipse (Rectangle<float> (9.0f, 9.0f).withCentre (dot)); }
    g.setColour (p.bright.withMultipliedAlpha (alpha));
    g.fillEllipse (Rectangle<float> (5.5f, 5.5f).withCentre (dot));
    // arvo sisällä: luku isolla, yksikkö pienellä alla ("400 Hz" -> "400" / "Hz")
    auto txt = s.getTextFromValue (s.getValue());
    String num = txt, unit;
    if (const int sp = txt.lastIndexOfChar (' '); sp > 0 && txt.substring (sp + 1).containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ%"))
        { num = txt.substring (0, sp); unit = txt.substring (sp + 1); }
    const float tw = rr * 1.7f;
    auto fit = [&] (const String& t, float hgt, bool med)
    {
        auto f = ui::mono (hgt, med);
        while (f.getHeight() > 8.0f && GlyphArrangement::getStringWidth (f, t) > tw) f = ui::mono (f.getHeight() - 0.5f, med);
        return f;
    };
    g.setColour (p.bright.withMultipliedAlpha (alpha));
    g.setFont (fit (num, jmin (15.0f, rr * 0.55f), true));
    const float lineH = g.getCurrentFont().getHeight();
    g.drawText (num, Rectangle<float> (tw, lineH).withCentre ({ c.x, c.y - (unit.isEmpty() ? 0.0f : 5.0f) }), Justification::centred, false);
    if (unit.isNotEmpty())
    {
        g.setColour (p.mid.withMultipliedAlpha (alpha));
        g.setFont (ui::mono (11.0f));
        g.drawText (unit, Rectangle<float> (tw, 12.0f).withCentre ({ c.x, c.y + 9.0f }), Justification::centred, false);
    }
}

void HappoLook::drawGroupComponentOutline (Graphics& g, int w, int h, const String& text, const Justification&, GroupComponent& gc)
{
    const auto p = palOf (gc);
    auto b = Rectangle<int> (0, 0, w, h).toFloat().reduced (5.0f).withTrimmedTop (3.0f);
    g.setColour (panelOf (p).withAlpha (ui::light() ? 0.5f : 0.35f));
    g.fillRoundedRectangle (b, 4.0f);
    ui::glowFrame (g, b, p.colored ? p.mid : p.dim, p.colored, 4.0f);
    g.setFont (ui::mono (13.0f, true));
    const int tw = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text) + 12;
    g.setColour (ui::base().bg);
    g.fillRect (14, 0, tw, 16);
    g.setColour (p.colored ? p.mid : p.mid);
    g.drawText (text, 20, 0, tw, 16, Justification::centredLeft);
}

void HappoLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const auto p = palOf (box);
    const auto r = Rectangle<int> (w, h).toFloat().reduced (0.5f);
    g.setColour (p.bg);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (box.hasKeyboardFocus (true) ? p.mid : p.dim);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.5f, ay - 2.5f, ax + 4.5f, ay - 2.5f, ax, ay + 3.0f);
    g.setColour (p.mid.withAlpha (box.isEnabled() ? 1.0f : 0.4f));
    g.fillPath (arrow);
    box.setColour (ComboBox::textColourId, p.bright);
}

void HappoLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto p = palOf (b);
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    g.setColour (on ? p.mid : down ? p.dim : over ? panelOf (p).interpolatedWith (p.dim, 0.5f) : panelOf (p));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (on || over ? p.mid : p.dim);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    b.setColour (TextButton::textColourOffId, over ? p.bright : p.mid);
    b.setColour (TextButton::textColourOnId, p.bg);
}

// ---------------------------------------------------------------------------
HappoEditor::HappoEditor (HappoProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);

    for (auto* gr : { &gOsc, &gFilter, &gAmp, &gFlags, &gDist, &gOut, &gBand, &gEq, &gPhaser, &gComp, &gSat })
        addAndMakeVisible (*gr);
    gOsc.setText ("OSCILLATOR");
    gFilter.setText ("FILTER");
    gAmp.setText ("VCA & SLIDE");
    gFlags.setText ("303 FLAGS (MIDI)");
    gDist.setText ("DISTORTION");
    gOut.setText ("OUTPUT");
    gBand.setText ("DIST BAND");
    gEq.setText ("EQ");
    gPhaser.setText ("PHASER");
    gComp.setText ("SQUASH (MULTIBAND)");
    gSat.setText ("SATURATION");
    // väriteemoissa jokainen osio saa oman korostusvärinsä (Pumin tapaan); ketjun vierekkäiset osat eri väreillä
    setArea (gOsc, 0); setArea (gFilter, 1); setArea (gAmp, 2); setArea (gFlags, 3); setArea (gDist, 4); setArea (gOut, 5);
    setArea (gBand, 5); setArea (gEq, 0); setArea (gPhaser, 3); setArea (gSat, 1); setArea (gComp, 2);

    hint.setText (hp::u8 ("Slide note = glide \xc2\xb7 Accent note = accent \xc2\xb7 v" KH_VERSION),
                  dontSendNotification);
    hint.setFont (ui::mono (11.5f));
    hint.setJustificationType (Justification::centredLeft);
    addAndMakeVisible (hint);

    // teema (koneen asetus, kuten Pumissa)
    for (int t = 0; t < ui::numThemes(); ++t) themeBox.addItem (ui::themeName (t), t + 1);
    themeBox.setSelectedItemIndex (ui::theme(), dontSendNotification);
    themeBox.setTooltip ("Colour theme. Saved on this computer, not in presets or projects.");
    themeBox.onChange = [this] { ui::setTheme (themeBox.getSelectedItemIndex()); applyTheme(); };
    addAndMakeVisible (themeBox);
    addStepper (themeBox);

    // presetit
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this]
    {
        if (const int id = presetBox.getSelectedId(); id > 0)
            proc.setCurrentProgram (id - 1);
    };
    addAndMakeVisible (presetBox);
    addStepper (presetBox);

    filterBox.addItemList (hp::filterTypeNames(), 1);
    filterBox.setTooltip ("Rubber Duck = 303-style diode ladder. Wool Sweater = Pas-Isel style. Shrimp = Shrimpy style. "
                          "Moog = transistor ladder: warm, bass thins out with resonance. SEM = soft, LP-notch-HP with the Character knob. "
                          "MS-20 = screams and scrapes. IR3109 = the silky Juno ladder. Polivoks = rattling Soviet filter. "
                          "Wasp = sour CMOS buzz. Steiner-Parker = aggressive screamer. VCS3 = thin, wobbly diode ladder. "
                          "Z-plane = vowel morph with the Character knob. Serge = narrow, ringing band-pass. "
                          "Plastic = deliberately early-2000s freeware digital filter for comparison. "
                          "MRG LPF/a = sour 18 + 6 dB: resonance thins the bass, Drive (the module's GAIN) saturates quickly and brings it back.");
    filterAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, hp::id::filterType, filterBox);
    filterBox.onChange = [this] { updateEnablement(); };
    addAndMakeVisible (filterBox);
    addStepper (filterBox);

    startBox.addItemList (hp::oscStartNames(), 1);
    startAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, hp::id::oscStart, startBox);
    startBox.setTooltip ("Oscillator start phase on a new note (slides always continue). Free = like a 303, the attack varies. "
                         "Edge = every note starts at the saw edge: sharp and always identical (psytrance bass after the kick). "
                         "Zero = soft, click-free start, always identical.");
    addAndMakeVisible (startBox);
    addStepper (startBox);

    using namespace hp::id;
    knob (wave, "Wave");
    knob (sub, "Sub");
    knob (tune, "Tune");
    knob (cutoff, "Cutoff");
    knob (reso, "Reso");
    knob (envMod, "Env Mod");
    knob (decay, "Decay");
    knob (accent, "Accent");
    knob (drive, "Drive");
    knob (hp::id::acid, "Acid");
    knob (keyTrack, "Key Track");
    knob (ampDecay, "VCA Decay");
    knob (slideTime, "Slide Time");
    knob (slideKey, "Slide note", Slider::IncDecButtons);
    knob (accentKey, "Accent note", Slider::IncDecButtons);
    knob (accentVel, "Accent velocity", Slider::IncDecButtons);
    knob (dist, "Drive");
    knob (tone, "Tone");
    knob (distMix, "Mix");
    knob (volume, "Volume");
    knob (bandFreq, "Band");
    knob (bandFocus, "Focus");
    knob (eqLow, "Low");
    knob (eqMid, "Mid");
    knob (eqHigh, "High");
    knob (phAmount, "Amount");
    knob (phRate, "Rate");
    knob (phFeedback, "Feedback");
    knob (mbSquash, "Squash");
    knob (mbScream, "Scream");
    knob (satDrive, "Amount");
    knob (satChar, "Character");
    knob (satTone, "Tone");
    knob (satMix, "Mix");

    distBox.addItemList (hp::distTypeNames(), 1);
    distAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, hp::id::distType, distBox);
    distBox.setTooltip ("RAT = the classic 303 pedal. Overdrive = Tube Screamer: the bass stays clean, the mids are driven. "
                        "Fuzz = Big Muff: thick and scooped. Wavefolder = metallic, the overtones fold over. "
                        "Bitcrusher = lower sample rate and bits (aliasing is intentional). "
                        "Pedal models: TS808 = Tube Screamer after the circuit (clean bass, soft). "
                        "Big Muff = two fuzz stages and a deep mid scoop. DS-1 = bright and hard. "
                        "Distortion+ = raw germanium. Fuzz Face = Tone works as bias: at the bottom the sound sputters. "
                        "Octavia = octave up + fuzz. HM-2 = chainsaw, Tone lifts the bass and upper mids. "
                        "Klon = the clean signal blends into the drive, the bass stays.");
    addAndMakeVisible (distBox);
    addStepper (distBox);
    satBox.addItemList (hp::satModelNames(), 1);
    satAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, hp::id::satModel, satBox);
    satBox.setTooltip (hp::u8 ("After the distortion, before the EQ. Tape = hysteresis and pre-emphasis: the treble compresses first, the bass rounds off "
                               "(Character = underbias, grainier). Tube = triode, even harmonics (Character = bias shift and sag "
                               "when played hard). Transformer = only the bass saturates, the treble stays clean (Character = crossover 60\xe2\x80\x93" "300 Hz). "
                               "Console = very subtle summing colour. Amount does not raise the level, only the saturation."));
    addAndMakeVisible (satBox);
    addStepper (satBox);

    auto tip = [this] (const char* pid, const char* t) { byId[pid]->slider.setTooltip (hp::u8 (t)); };
    tip (cutoff, "Logarithmic: every octave takes the same knob travel. 60 Hz \xe2\x80\x93 5 kHz; Env Mod and accent take it further.");
    tip (drive, "The filter's own drive. Sensitive: the sweet spot depends on the filter, resonance and distortion (e.g. Shrimp + heavy distortion: about 30\xe2\x80\x93" "70 %).");
    tip (bandFreq, "Centre frequency of the band that drives the distortion. Around 400\xe2\x80\x93" "800 Hz works well for acid.");
    tip (bandFocus, "0 = the whole signal into the distortion. Turning up sends more and more of just the Band (emphasised) into the distortion while the rest passes clean alongside: the bass stays tight, the mids scream.");
    tip (eqLow, "Low shelf 120 Hz");
    tip (eqMid, "Mid 800 Hz");
    tip (eqHigh, "High shelf 3.5 kHz");
    tip (phAmount, "Phaser amount (depth and mix in one). 0 = off.");
    tip (phRate, "Sweep length synced to the tempo. The sweep starts from the bottom at the start of the bar.");
    tip (phFeedback, "Low = soft, high = metallic and screaming.");
    tip (mbSquash, "Three-band compressor (150 Hz / 2.5 kHz). At first only glue (downward), from halfway OTT-style: quiet tails come up too. 0 = off.");
    tip (mbScream, "Mid and high bands: \xe2\x88\x92 = resonant peaks pushed down, + = upward only, so the screams and tails come forward.");
    tip (wave, "Morphs from saw to square.");
    tip (sub, "Square one octave down (not on a real 303).");
    tip (ampDecay, "VCA decay. Maximum = \xe2\x88\x9e (no decay).");
    tip (slideKey, "MIDI note that acts as the 303 slide flag: hold it under a note and the next note glides. It does not sound itself.");
    tip (accentKey, "MIDI note that acts as the 303 accent flag: a note that starts while it is held is accented. It does not sound itself.");
    tip (accentVel, "Notes at or above this velocity are accented too. Off = only the accent note.");
    tip (distMix, "0 = no distortion.");

    byId[hp::id::acid]->slider.setTooltip ("Character knob. Wool Sweater: 0 = Pas-Isel, 1 = 303-style acid. SEM: 1 = LP, notch halfway, 0 = HP. "
                                           "Z-plane: morph from vowel A to vowel U. Not used by the other filters.");

    auto setupLearn = [this] (TextButton& b, int which)
    {
        b.setClickingTogglesState (true);
        b.setTooltip ("Press and play a note: it becomes this flag note");
        b.onClick = [this, &b, which]
        {
            learnSlide.setToggleState (which == 1 && b.getToggleState(), dontSendNotification);
            learnAccent.setToggleState (which == 2 && b.getToggleState(), dontSendNotification);
            proc.learnedNote.store (-1);
            proc.learnWhich.store (b.getToggleState() ? which : 0);
        };
        addAndMakeVisible (b);
    };
    setupLearn (learnSlide, 1);
    setupLearn (learnAccent, 2);

    // väriteemojen alueet: nupit, valikot ja napit oman osionsa värillä
    {
        auto put = [this] (int a, std::initializer_list<const char*> ids) { for (auto* i : ids) { setArea (byId[i]->slider, a); setArea (byId[i]->label, a); } };
        put (0, { wave, sub, tune });             setArea (startBox, 0);
        put (1, { cutoff, reso, envMod, decay, accent, drive, hp::id::acid, keyTrack }); setArea (filterBox, 1);
        put (2, { ampDecay, slideTime });
        put (3, { slideKey, accentKey, accentVel }); setArea (learnSlide, 3); setArea (learnAccent, 3);
        put (4, { dist, tone, distMix });         setArea (distBox, 4);
        put (5, { volume });
        put (5, { bandFreq, bandFocus });
        put (0, { eqLow, eqMid, eqHigh });
        put (3, { phAmount, phRate, phFeedback });
        put (1, { satDrive, satChar, satTone, satMix }); setArea (satBox, 1);
        put (2, { mbSquash, mbScream });
        for (auto& st : steppers)
            if (st->box->getProperties().contains ("area"))
                for (auto* b : { &st->prev, &st->next }) setArea (*b, (int) st->box->getProperties()["area"]);
    }
    updateEnablement();
    applyTheme();
    setSize (980, 870);
    startTimerHz (30);
}

HappoEditor::~HappoEditor()
{
    proc.learnWhich.store (0);
    setLookAndFeel (nullptr);
}

void HappoEditor::applyTheme()
{
    look.refresh();
    themeBox.setSelectedItemIndex (ui::theme(), dontSendNotification);
    const auto& b = ui::base();
    hint.setColour (Label::textColourId, b.mid.interpolatedWith (b.dim, 0.35f));
    for (auto& k : knobs)
    {
        const auto p = palOf (k->slider);
        k->label.setColour (Label::textColourId, p.mid);
        k->slider.setColour (Slider::textBoxTextColourId, p.bright);
        k->slider.setColour (Slider::textBoxOutlineColourId, p.dim);
        k->slider.setColour (Slider::textBoxBackgroundColourId, b.bg);
        k->slider.lookAndFeelChanged();   // tekstilaatikko ja inc / dec -napit uusilla väreillä
    }
    sendLookAndFeelChange();
    repaint();
}

HappoEditor::Knob& HappoEditor::knob (const char* pid, const String& name, Slider::SliderStyle style)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (style);
    if (style == Slider::IncDecButtons)
    {
        k->slider.setTextBoxStyle (Slider::TextBoxLeft, false, 90, 22);
        k->slider.setIncDecButtonsMode (Slider::incDecButtonsDraggable_Vertical);
    }
    else
    {
        k->slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);   // arvo piirretään nupin sisään (vektorinuppi)
        k->slider.setPopupDisplayEnabled (false, false, nullptr);
    }
    k->label.setText (name, dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (ui::mono (12.5f));
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, k->slider);
    if (style != Slider::IncDecButtons)
        if (auto* prm = proc.apvts.getParameter (pid))   // tuplaklikkaus = oletusarvo
            k->slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    auto& ref = *k;
    byId[pid] = k.get();
    knobs.push_back (std::move (k));
    return ref;
}

void HappoEditor::updateEnablement()
{
    const int ft = filterBox.getSelectedItemIndex();
    // Character-nuppi: Villapaidan happo, SEM:n LP-lovi-HP, Z-planen morph
    const bool on = ft == hp::fVillapaita || ft == hp::fSem || ft == hp::fZPlane;
    byId[hp::id::acid]->slider.setEnabled (on);
    byId[hp::id::acid]->label.setAlpha (on ? 1.0f : 0.4f);
    byId[hp::id::acid]->label.setText (ft == hp::fSem ? "LP-Notch-HP" : ft == hp::fZPlane ? "Morph" : "Acid", dontSendNotification);
}

void HappoEditor::timerCallback()
{
    auto upd = [this] (Led& l, bool now)
    {
        const bool was = l.lit;
        if (now) l.hold = 3; else if (l.hold > 0) --l.hold;
        l.lit = now || l.hold > 0;
        if (l.lit != was) repaint (l.r.expanded (30, 4));
    };
    upd (slideLed, proc.ledSlide.load());
    upd (accentLed, proc.ledAccent.load());

    const int n = proc.learnedNote.load();
    const int which = proc.learnWhich.load();
    if (n >= 0 && which != 0)
    {
        if (auto* prm = proc.apvts.getParameter (which == 1 ? hp::id::slideKey : hp::id::accentKey))
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) n));
        proc.learnWhich.store (0);
        proc.learnedNote.store (-1);
        learnSlide.setToggleState (false, dontSendNotification);
        learnAccent.setToggleState (false, dontSendNotification);
    }
}

void HappoEditor::paint (Graphics& g)
{
    const auto& p = ui::base();
    g.fillAll (p.bg);
    // otsikko VT323:lla; väriteemoissa korostusväri ja hehku
    const auto tc = p.colored ? p.acc[0] : p.bright;
    g.setFont (ui::title (44.0f));
    if (p.colored)
    {
        g.setColour (tc.withAlpha (0.18f));
        for (auto d : { Point<int> (-1, 0), Point<int> (1, 0), Point<int> (0, -1), Point<int> (0, 1) })
            g.drawText ("VINEGAR", titleArea.translated (d.x, d.y), Justification::centredLeft);
    }
    g.setColour (tc);
    g.drawText ("VINEGAR", titleArea, Justification::centredLeft);
    g.setColour (p.dim);
    g.fillRect (12, titleArea.getBottom() + 3, getWidth() - 24, 1);
}

void HappoEditor::paintOverChildren (Graphics& g)
{
    drawLed (g, slideLed, "SLIDE");
    drawLed (g, accentLed, "ACC");
}

void HappoEditor::drawLed (Graphics& g, const Led& l, const String& text)
{
    if (l.r.isEmpty()) return;
    const auto c = l.r.toFloat();
    const auto dot = c.withSizeKeepingCentre (22.0f, 22.0f).withY (c.getY() - 2.0f);
    if (l.lit)
    {
        g.setColour (l.on.withAlpha (0.25f));
        g.fillEllipse (dot.expanded (6.0f));
        g.setColour (l.on);
    }
    else
        g.setColour (l.on.darker (2.6f));
    g.fillEllipse (dot);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (dot, 1.2f);
    if (l.lit) { g.setColour (Colours::white.withAlpha (0.55f)); g.fillEllipse (dot.reduced (6.5f).translated (-2.5f, -2.5f)); }
    g.setColour (l.lit ? l.on : ui::base().mid);
    g.setFont (ui::mono (10.5f, true));
    g.drawText (text, c.withTrimmedTop (21.0f).toNearestInt(), Justification::centredTop);
}

void HappoEditor::placeRow (Rectangle<int> area, std::initializer_list<Knob*> ks)
{
    const int w = area.getWidth() / (int) ks.size();
    for (auto* k : ks)
    {
        auto cell = area.removeFromLeft (w).reduced (4, 0);
        k->label.setBounds (cell.removeFromTop (18));
        k->slider.setBounds (cell);
    }
}

void HappoEditor::addStepper (ComboBox& box)
{
    auto st = std::make_unique<Stepper>();
    st->box = &box;
    auto step = [&box] (int d)
    {
        const int n = box.getNumItems();
        if (n <= 0) return;
        const int cur = box.getSelectedItemIndex();
        box.setSelectedItemIndex (cur < 0 ? (d > 0 ? 0 : n - 1) : (cur + d + n) % n, sendNotificationSync);   // kiertää ympäri
    };
    st->prev.onClick = [step] { step (-1); };
    st->next.onClick = [step] { step (1); };
    st->prev.setTooltip ("Previous");
    st->next.setTooltip ("Next");
    for (auto* b : { &st->prev, &st->next })
    {
        b->setConnectedEdges (b == &st->prev ? Button::ConnectedOnRight : Button::ConnectedOnLeft);
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (*b);
    }
    steppers.push_back (std::move (st));
}

// valikko + ◀ ▶ samaan tilaan (napit oikealle, valikko kapenee)
void HappoEditor::placeWithSteppers (ComboBox& box, Rectangle<int> r)
{
    for (auto& st : steppers)
        if (st->box == &box)
        {
            const int w = jlimit (16, 22, r.getHeight());
            st->next.setBounds (r.removeFromRight (w));
            st->prev.setBounds (r.removeFromRight (w));
            r.removeFromRight (3);
        }
    box.setBounds (r);
}

void HappoEditor::resized()
{
    using namespace hp::id;
    auto b = getLocalBounds().reduced (12);
    auto top = b.removeFromTop (36);
    titleArea = top.removeFromLeft (165);
    placeWithSteppers (presetBox, top.removeFromRight (250).reduced (0, 5));
    top.removeFromRight (10);
    placeWithSteppers (themeBox, top.removeFromRight (170).reduced (0, 5));
    hint.setBounds (top.reduced (6, 0));
    b.removeFromTop (6);

    const int rowH = 200;
    auto row1 = b.removeFromTop (rowH);
    b.removeFromTop (10);
    auto row2 = b.removeFromTop (rowH);

    auto inner = [] (Group& g, Rectangle<int> r)
    {
        g.setBounds (r);
        return r.reduced (10, 0).withTrimmedTop (22).withTrimmedBottom (8);
    };

    // rivi 1: oskillaattori | suodin
    {
        auto o = inner (gOsc, row1.removeFromLeft (250));
        placeRow (o.withTrimmedTop (36).withHeight (110), { byId[wave], byId[sub], byId[tune] });
        placeWithSteppers (startBox, o.withTrimmedTop (152).withHeight (20).reduced (4, 0));
        row1.removeFromLeft (10);
        auto f = inner (gFilter, row1);
        auto head = f.removeFromTop (28);
        placeWithSteppers (filterBox, head.removeFromLeft (250).reduced (0, 2));
        f.removeFromTop (8);
        placeRow (f.withHeight (110), { byId[cutoff], byId[reso], byId[envMod], byId[decay], byId[accent],
                                         byId[drive], byId[hp::id::acid], byId[keyTrack] });
    }
    // rivi 2: VCA & slide | liput | särö | ulos
    {
        auto a = inner (gAmp, row2.removeFromLeft (200));
        placeRow (a.withTrimmedTop (36).withHeight (110), { byId[ampDecay], byId[slideTime] });
        row2.removeFromLeft (10);

        auto fl = inner (gFlags, row2.removeFromLeft (300));
        fl.removeFromTop (6);
        auto line = [&] (Knob* k, TextButton* learn)
        {
            auto r = fl.removeFromTop (44);
            k->label.setJustificationType (Justification::centredLeft);
            k->label.setBounds (r.removeFromTop (18));
            if (learn != nullptr) learn->setBounds (r.removeFromRight (50).reduced (2, 1));
            k->slider.setBounds (r.removeFromLeft (180));
            if (learn == &learnSlide) slideLed.r = r.withTrimmedTop (-14).withHeight (34);
            if (learn == &learnAccent) accentLed.r = r.withTrimmedTop (-14).withHeight (34);
            fl.removeFromTop (4);
        };
        line (byId[slideKey], &learnSlide);
        line (byId[accentKey], &learnAccent);
        line (byId[accentVel], nullptr);
        row2.removeFromLeft (10);

        auto out = inner (gOut, row2.removeFromRight (120));
        placeRow (out.withTrimmedTop (36).withHeight (110), { byId[volume] });
        row2.removeFromRight (10);

        auto d = inner (gDist, row2);
        placeWithSteppers (distBox, d.removeFromTop (34).reduced (4, 4));
        placeRow (d.withTrimmedTop (2).withHeight (110), { byId[dist], byId[tone], byId[distMix] });
    }
    b.removeFromTop (10);
    // rivi 3: särön kaista | EQ | phaser
    {
        auto row3 = b.removeFromTop (rowH - 30);
        auto r = inner (gBand, row3.removeFromLeft (260));
        placeRow (r.withTrimmedTop (14).withHeight (110), { byId[bandFreq], byId[bandFocus] });
        row3.removeFromLeft (10);
        r = inner (gEq, row3.removeFromLeft (340));
        placeRow (r.withTrimmedTop (14).withHeight (110), { byId[eqLow], byId[eqMid], byId[eqHigh] });
        row3.removeFromLeft (10);
        r = inner (gPhaser, row3);
        placeRow (r.withTrimmedTop (14).withHeight (110), { byId[phAmount], byId[phRate], byId[phFeedback] });
    }
    b.removeFromTop (10);
    // rivi 4: saturaatio | puristus
    {
        auto row4 = b.removeFromTop (rowH - 30);
        auto r = inner (gSat, row4.removeFromLeft (610));
        placeWithSteppers (satBox, r.removeFromLeft (150).withTrimmedTop (52).withHeight (26).reduced (4, 0));
        placeRow (r.withTrimmedTop (14).withHeight (110), { byId[satDrive], byId[satChar], byId[satTone], byId[satMix] });
        row4.removeFromLeft (10);
        r = inner (gComp, row4);
        placeRow (r.withTrimmedTop (14).withHeight (110), { byId[mbSquash], byId[mbScream] });
    }
}
