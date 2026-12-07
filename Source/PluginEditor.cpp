#include "PluginEditor.h"

using namespace juce;

namespace
{
const Colour bg (0xff1b1c1f), panel (0xff26282d), edge (0xff3a3d44), ink (0xffe8e4da),
             dim (0xff8c8a84), yel (0xfff2c230), hot (0xffe8743b);
}

// ---------------------------------------------------------------------------
HappoLook::HappoLook()
{
    setColour (TooltipWindow::backgroundColourId, Colour (0xf0101114));
    setColour (TooltipWindow::textColourId, ink);
    setColour (TooltipWindow::outlineColourId, yel.withAlpha (0.6f));
    setColour (Slider::textBoxTextColourId, ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, ink);
    setColour (ComboBox::backgroundColourId, panel);
    setColour (ComboBox::outlineColourId, edge);
    setColour (ComboBox::textColourId, ink);
    setColour (ComboBox::arrowColourId, yel);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::textColourId, ink);
    setColour (PopupMenu::highlightedBackgroundColourId, yel.withAlpha (0.25f));
    setColour (PopupMenu::highlightedTextColourId, ink);
    setColour (TextButton::buttonColourId, panel);
    setColour (TextButton::buttonOnColourId, hot);
    setColour (TextButton::textColourOffId, ink);
    setColour (TextButton::textColourOnId, Colours::black);
    setColour (Slider::backgroundColourId, panel);
    setColour (Slider::trackColourId, yel);
}

void HappoLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;

    Path track;
    track.addCentredArc (c.x, c.y, r - 2, r - 2, 0.0f, start, end, true);
    g.setColour (edge.withMultipliedAlpha (alpha));
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    Path val;
    // kaksisuuntaiset (min < 0 < max) piirtyvät keskeltä
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? (float) (start + (end - start) * s.valueToProportionOfLength (0.0)) : start;
    val.addCentredArc (c.x, c.y, r - 2, r - 2, 0.0f, jmin (from, ang), jmax (from, ang), true);
    g.setColour (yel.withMultipliedAlpha (alpha));
    g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float kr = r - 7.0f;
    g.setColour (Colour (0xff32353b).withMultipliedAlpha (alpha));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (ink.withMultipliedAlpha (alpha));
    const Point<float> tip (c.x + (kr - 3) * std::sin (ang), c.y - (kr - 3) * std::cos (ang));
    g.drawLine ({ c.getPointOnCircumference (kr * 0.25f, ang), tip }, 2.0f);
}

void HappoLook::drawGroupComponentOutline (Graphics& g, int w, int h, const String& text, const Justification&, GroupComponent&)
{
    auto b = Rectangle<int> (0, 0, w, h).toFloat().reduced (1.0f);
    g.setColour (panel);
    g.fillRoundedRectangle (b.withTrimmedTop (8), 6.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (b.withTrimmedTop (8), 6.0f, 1.0f);
    g.setFont (FontOptions (12.0f, Font::bold));
    const int tw = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text) + 12;
    g.setColour (bg);
    g.fillRect (10, 0, tw, 16);
    g.setColour (yel);
    g.drawText (text, 16, 0, tw, 16, Justification::centredLeft);
}

// ---------------------------------------------------------------------------
HappoEditor::HappoEditor (HappoProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);

    for (auto* gr : { &gOsc, &gFilter, &gAmp, &gFlags, &gDist, &gOut, &gBand, &gEq, &gPhaser, &gComp, &gSat })
        addAndMakeVisible (*gr);
    gOsc.setText ("OSKILLAATTORI");
    gFilter.setText ("SUODIN");
    gAmp.setText ("VCA & SLIDE");
    gFlags.setText ("303-LIPUT (MIDI)");
    gDist.setText (hp::u8 ("SÄRÖ"));
    gOut.setText ("ULOS");
    gBand.setText (hp::u8 ("SÄRÖN KAISTA"));
    gEq.setText ("EQ");
    gPhaser.setText ("PHASER");
    gComp.setText ("PURISTUS (MULTIBAND)");
    gSat.setText ("SATURAATIO");

    title.setText ("HAPPO", dontSendNotification);
    title.setFont (FontOptions (26.0f, Font::bold));
    title.setColour (Label::textColourId, yel);
    addAndMakeVisible (title);

    hint.setText (hp::u8 ("Slide-nuotti pohjassa = liuku seuraavaan nuottiin, gate auki · Aksenttinuotti tai kova velocity = aksentti · v" KH_VERSION),
                  dontSendNotification);
    hint.setFont (FontOptions (12.0f));
    hint.setColour (Label::textColourId, dim);
    addAndMakeVisible (hint);

    // presetit
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presetit");
    presetBox.onChange = [this]
    {
        if (const int id = presetBox.getSelectedId(); id > 0)
            proc.setCurrentProgram (id - 1);
    };
    addAndMakeVisible (presetBox);
    addStepper (presetBox);

    filterBox.addItemList (hp::filterTypeNames(), 1);
    filterBox.setTooltip (hp::u8 ("Kumiankka = 303:n diodiporras. Villapaita = Pas-Isel. Katkarapu = Shrimpy. "
                                  "Moog = transistoriporras, lämmin, basso ohenee resolla. SEM = pehmeä, LP-lovi-HP Luonne-nupilla. "
                                  "MS-20 = kirkuu ja raapii. IR3109 = Junon silkkinen porras. Polivoks = rämisevä neuvostosuodin. "
                                  "Wasp = hapan CMOS-surina. Steiner-Parker = aggressiivinen kirkuja. VCS3 = ohut, huojuva diodiporras. "
                                  "Z-plane = vokaalimorph Luonne-nupilla. Serge = kapea, soiva kaistanpäästö. "
                                  "MRG LPF/a = hapan 18 + 6 dB: resonanssi ohentaa bassoa, Drive (moduulin GAIN) kyllästyy nopeasti ja tuo sen takaisin."));
    filterAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, hp::id::filterType, filterBox);
    filterBox.onChange = [this] { updateEnablement(); };
    addAndMakeVisible (filterBox);
    addStepper (filterBox);

    startBox.addItemList (hp::oscStartNames(), 1);
    startAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, hp::id::oscStart, startBox);
    startBox.setTooltip (hp::u8 ("Oskillaattorin alkuvaihe uudella nuotilla (slide jatkaa aina). Vapaa = kuten 303, isku vaihtelee. "
                                 "Reunasta = joka nuotti alkaa sahan reunasta: terävä ja aina samanlainen isku (psytrance-basso kickin perään). "
                                 "Nollasta = pehmeä, napsuton alku, aina samanlainen."));
    addAndMakeVisible (startBox);
    addStepper (startBox);

    using namespace hp::id;
    knob (wave, "Aalto");
    knob (sub, "Sub");
    knob (tune, "Viritys");
    knob (cutoff, "Cutoff");
    knob (reso, "Reso");
    knob (envMod, "Env Mod");
    knob (decay, "Decay");
    knob (accent, "Aksentti");
    knob (drive, "Drive");
    knob (hp::id::acid, "Happo");
    knob (keyTrack, "Seuranta");
    knob (ampDecay, "VCA-decay");
    knob (slideTime, "Slide-aika");
    knob (slideKey, "Slide-nuotti", Slider::IncDecButtons);
    knob (accentKey, "Aksenttinuotti", Slider::IncDecButtons);
    knob (accentVel, "Aksentti-velocity", Slider::IncDecButtons);
    knob (dist, hp::u8 ("Särö"));
    knob (tone, hp::u8 ("Sävy"));
    knob (distMix, "Mix");
    knob (volume, "Voimakkuus");
    knob (bandFreq, "Kaista");
    knob (bandFocus, "Fokus");
    knob (eqLow, "Basso");
    knob (eqMid, "Keski");
    knob (eqHigh, "Kirkkaus");
    knob (phAmount, hp::u8 ("Määrä"));
    knob (phRate, "Nopeus");
    knob (phFeedback, "Feedback");
    knob (mbSquash, "Puristus");
    knob (mbScream, "Kiljunta");
    knob (satDrive, hp::u8 ("Määrä"));
    knob (satChar, "Luonne");
    knob (satTone, hp::u8 ("Sävy"));
    knob (satMix, "Mix");

    distBox.addItemList (hp::distTypeNames(), 1);
    distAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, hp::id::distType, distBox);
    distBox.setTooltip (hp::u8 ("RAT = 303:n klassikko. Overdrive = Tube Screamer: basso pysyy puhtaana, keskiä ajetaan. "
                                "Fuzz = Big Muff: paksu ja kuoppainen. Taittaja = aaltotaittaja: metallinen, yläsävelet taittuvat. "
                                "Bittimurska = näytetaajuus ja bitit alas (aliasointi on tarkoituksellista). "
                                "Pedaalimallit: TS808 = Tube Screamer kytkennän mukaan (basso puhtaana, pehmeä). "
                                "Big Muff = kaksi fuzz-astetta ja syvä keskikuoppa. DS-1 = kirkas ja kova. "
                                "Distortion+ = raaka germaniumsärö. Fuzz Face = Sävy toimii biaksena: alhaalla ääni pätkii. "
                                "Octavia = oktaavi ylös + fuzz. HM-2 = moottorisaha, Sävy nostaa bassoa ja yläkeskiä. "
                                "Klon = puhdas sekoittuu säröön, basso säilyy."));
    addAndMakeVisible (distBox);
    addStepper (distBox);
    satBox.addItemList (hp::satModelNames(), 1);
    satAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, hp::id::satModel, satBox);
    satBox.setTooltip (hp::u8 ("Särön jälkeen, ennen EQ:ta. Nauha = hystereesi ja esikorostus: diskantti puristuu ensin, basso pyöristyy "
                               "(Luonne = alibias, rakeisempi). Putki = triodi, parilliset harmoniset (Luonne = biasin siirtymä ja notkahdus "
                               "kovalla soitolla). Muuntaja = vain basso kyllästyy, diskantti puhdas (Luonne = jakotaajuus 60–300 Hz). "
                               "Konsoli = hyvin lievä summausväri. Määrä ei nosta tasoa, vain säröä."));
    addAndMakeVisible (satBox);
    addStepper (satBox);

    auto tip = [this] (const char* pid, const char* t) { byId[pid]->slider.setTooltip (hp::u8 (t)); };
    tip (cutoff, "Logaritminen: jokainen oktaavi vie yhtä paljon liikettä. 60 Hz – 5 kHz; Env Mod ja aksentti vievät tämän yli.");
    tip (drive, "Suotimen oma drive. Herkkä: sopiva kohta riippuu suotimesta, resosta ja säröstä (esim. Katkarapu + kova särö: n. 30–70 %).");
    tip (bandFreq, "Säröä ajavan kaistan keskitaajuus. Acidille hyvä alue on noin 400–800 Hz.");
    tip (bandFocus, "0 = koko signaali säröön. Ylöspäin yhä enemmän pelkkä Kaista menee (korostettuna) säröön ja muu kulkee puhtaana rinnalla: basso pysyy tiukkana, keskialue kirkuu.");
    tip (eqLow, "Low shelf 120 Hz");
    tip (eqMid, "Keskialue 800 Hz");
    tip (eqHigh, "High shelf 3.5 kHz");
    tip (phAmount, "Phaserin määrä (syvyys ja mix samassa). 0 = pois.");
    tip (phRate, "Pyyhkäisyn pituus tahdistettuna tempoon. Pyyhkäisy alkaa alhaalta tahdin alussa.");
    tip (phFeedback, "Pieni = pehmeä, suuri = metallinen ja kirkuva.");
    tip (mbSquash, "Kolmen kaistan kompressori (150 Hz / 2.5 kHz). Alussa vain liimaa (alaspäin), puolivälistä OTT-tyyppinen: myös hiljaiset hännät nousevat. 0 = pois.");
    tip (mbScream, "Keski- ja yläkaista: − = resonanssipiikit painetaan alas, + = vain ylöspäin, jolloin kirkuna ja hännät tulevat esiin.");

    byId[hp::id::acid]->slider.setTooltip (hp::u8 ("Luonne-nuppi. Villapaita: 0 = Pas-Isel, 1 = 303-henkinen. SEM: 1 = LP, puolivälissä lovi, 0 = HP. "
                                                    "Z-plane: morph vokaalista A vokaaliin U. Muilla suotimilla ei käytössä."));

    auto setupLearn = [this] (TextButton& b, int which)
    {
        b.setClickingTogglesState (true);
        b.setTooltip (hp::u8 ("Paina ja soita nuotti: siitä tulee tämä lippunuotti"));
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

    updateEnablement();
    setSize (980, 870);
    startTimerHz (30);
}

HappoEditor::~HappoEditor()
{
    proc.learnWhich.store (0);
    setLookAndFeel (nullptr);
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
        k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
    k->label.setText (name, dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (FontOptions (13.0f));
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, k->slider);
    auto& ref = *k;
    byId[pid] = k.get();
    knobs.push_back (std::move (k));
    return ref;
}

void HappoEditor::updateEnablement()
{
    const int ft = filterBox.getSelectedItemIndex();
    // Luonne-nuppi: Villapaidan Happo, SEM:n LP-lovi-HP, Z-planen morph
    const bool on = ft == hp::fVillapaita || ft == hp::fSem || ft == hp::fZPlane;
    byId[hp::id::acid]->slider.setEnabled (on);
    byId[hp::id::acid]->label.setAlpha (on ? 1.0f : 0.4f);
    byId[hp::id::acid]->label.setText (ft == hp::fSem ? "LP-lovi-HP" : ft == hp::fZPlane ? "Morph" : "Happo", dontSendNotification);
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
    g.fillAll (bg);
}

void HappoEditor::paintOverChildren (Graphics& g)
{
    drawLed (g, slideLed, "SLIDE");
    drawLed (g, accentLed, "AKS.");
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
    g.setColour (l.lit ? l.on : Colours::grey);
    g.setFont (FontOptions (10.5f, Font::bold));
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
    st->prev.setTooltip (hp::u8 ("Edellinen"));
    st->next.setTooltip (hp::u8 ("Seuraava"));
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
    title.setBounds (top.removeFromLeft (140));
    placeWithSteppers (presetBox, top.removeFromRight (260).reduced (0, 4));
    hint.setBounds (top.reduced (8, 0));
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
