# Vinegar 1.0.0 – julkaisun tekstit (luonnokset)

Muokkaa vapaasti; tekstit ovat englanniksi, ohjeet suomeksi.

## Järjestys

1. **GitHub-julkaisu:** Actions → Build → *Run workflow* → haara `release`. Tekee tagin `vinegar-v1.0.0` ja julkaisun
   zipillä (mukana LICENSE.txt, README.txt ja fonttien lisenssit). Tämä on lataustiedoston "virallinen" lähde.
2. **itch.io:** sama zip itch.io-sivulle (alla teksti). Hinnoittelu: *No payments* tai *Free, donations optional*.
   Huom: lahjoitukset lasketaan JUCE Starter -lisenssin tulorajaan (20 000 $ / 12 kk, kaikki JUCE-tuotteet yhteensä).
   Kansikuva 630 × 500: rajaa docs/vinegar-neon.png:stä. Lisää 3–5 kuvakaappausta (eri teemoja) ja 1–2 ääninäytettä.
3. **KVR Audio:** kehittäjätili (ilmainen) → *Submit a product* (Vinegar, Windows, VST3 / Standalone, Free) ja
   *Submit news*. KVR:n uutinen tulee yleensä muutaman päivän viiveellä.
4. **Reddit:** r/VSTi sallii ilmaisten plugareiden ilmoitukset; r/edmproduction, r/WeAreTheMusicMakers ja
   r/synthesizers rajaavat itsemainontaa (tarkista säännöt, osassa vain viikkoketjut). Liitä mukaan ääninäyte tai
   lyhyt video: pelkkä linkki hukkuu. Vastaa kommentteihin ensimmäisen päivän ajan.

## Valmiit tiedostot (8.12.2026)

- `cover/vinegar-cover-630x500.png` – itch.io-kansikuva (NEON-teema, logo ja alaotsikko)
- `cover/screenshot-*.png` – kuvakaappaukset viidellä teemalla (neon, amber, tr-808, vector, gameboy)
- `audio/00-vinegar-tour.mp3` – 36 s esittely: 12 presettiä x 3 s (Basic 303, Squelch, Sweater Acid, Goa Roller,
  Screaming Shrimp, TS Screecher, MS-20 Screamer, Distortion+ Acid, VCS3 Space Acid, Freeware Acid 2002, Muff Wall, SEM Notch)
- `audio/01-…37-*.mp3` – jokainen preset englanninkielisellä nimellä (sama 140 BPM:n kuvio, -16 LUFS)
- Varsinainen demobiisi ja Reddit-video (30-60 s ruutukaappaus OBS:llä): käyttäjä tekee itse.

## itch.io

**Title:** Vinegar – free 303-style bass synth
**Short description:** A small acid bass synth with 20 filters, real 303 accent behaviour and pedal distortions. Free VST3 for Windows.

**Description:**

Vinegar is a small, focused 303-style bass synth. One voice, no sequencer: you write the lines in your DAW, and the 303
slide and accent flags are given with reserved MIDI notes, so a piano roll becomes a 303 sequencer.

- **20 filters** – the Rubber Duck 303-style diode ladder, plus Moog-, SEM-, MS-20-, Juno-, Polivoks-, Wasp-,
  Steiner-Parker-, VCS3- and Serge-inspired models, a Z-plane vowel morph, and three deliberately cheesy early-2000s "Plastic" filters
- **Real accent behaviour** – louder, snappier, and the accent sweep that builds up note by note on consecutive accents
- **Slide and accent from MIDI** – hold note 12 for slide, note 14 for accent (or use LEARN); velocity can accent too
- **13 distortions** including TS808, Big Muff, DS-1, RAT, Fuzz Face, Octavia, HM-2 and Klon-style models, with a
  *Dist Band* that drives only the mids so the bass stays tight
- Saturation, 3-band EQ, tempo-synced phaser and a two-knob multiband compressor (Squash / Scream)
- 37 presets, ◀ ▶ buttons on every menu, 18 colour themes

Windows 64-bit, VST3 and Standalone. Free for any use, including commercial music.
Not code-signed: SmartScreen may ask about the standalone .exe (More info → Run anyway).

Model names refer to the hardware that inspired them; Vinegar is not affiliated with their makers.

**Tags:** synthesizer, vst, audio, music, acid, 303, free

## KVR Audio (news)

**Vinegar 1.0 – free 303-style bass synth for Windows**

Attic Workshop has released Vinegar, a free 303-style bass synthesizer for Windows (VST3 / Standalone). Vinegar offers 20 filter
models including a 303-style diode ladder, authentic accent behaviour with the accent sweep, slide and accent driven by
reserved MIDI notes, 13 distortion types with a band-limited "Dist Band", saturation, EQ, a tempo-synced phaser and a
two-knob multiband compressor. 37 presets and 18 colour themes are included.

Download: <itch.io-linkki> · <GitHub-linkki>

## Reddit (r/VSTi)

**Title:** [Free] Vinegar – a 303-style bass synth with 20 filters and real accent sweep (VST3, Windows)

Hi! I've been building my own plugins as a hobby and this is the first one I'm releasing: **Vinegar**, a small 303-style
bass synth. It's free.

What I cared about most:
- the accent behaviour (the cutoff "climbs" on consecutive accents, like on the real box)
- playing slides/accents straight from the piano roll with reserved MIDI notes, no separate sequencer
- lots of filters to compare – from a 303-style diode ladder to Polivoks, MS-20 and some intentionally cheesy early-2000s ones
- a Dist Band that drives only the mids, so the low end stays tight when you push the pedals

Windows only for now (VST3 + standalone). Sound demo: <linkki>. Download: <linkki>

Feedback very welcome – especially what you'd change about the filters.
