# Vinegar

A small 303-style bass synth (VST3 + Standalone, Windows) by **Attic Workshop** — free.
One voice, no sequencer: you play the lines from your DAW, and the 303 slide and accent flags are given with reserved MIDI notes.

![Vinegar, NEON theme](docs/vinegar-neon.png)

> **1.0.1:** lighter on the CPU. The heaviest preset, Chainsaw, went from about 5.7 % to 2.2 % of one core, and VCS3 from 5.2 % to 3.4 %. The sound is unchanged: 80 of 85 test renders are bit-identical and the rest differ by less than −124 dB. Not yet tried in a DAW.

## Features

- **Oscillator:** saw ↔ square morph, −1 octave sub, three start-phase modes (free like a 303, from the edge, from zero).
- **20 filters:** Rubber Duck (303-style diode ladder), Wool Sweater (Pas-Isel style, with an acid mode), Shrimp LP / BP / HP,
  and classic models: Moog, SEM, MS-20 (Korg35 and OTA), IR3109 (Juno), Polivoks, Wasp, Steiner-Parker, VCS3, Z-plane (vowel morph),
  Serge VCFQ, MRG LPF/a, plus three deliberately early-2000s "Plastic" freeware-style digital filters for comparison.
- **Real 303 accent behaviour:** louder, short filter decay, and the accent sweep that builds up on consecutive accents.
- **13 distortion types** (RAT, Overdrive, Fuzz, Wavefolder, Bitcrusher and pedal models TS808, Big Muff, DS-1, Distortion+, Fuzz Face,
  Octavia, HM-2, Klon), with a **Dist Band** that sends only a chosen frequency band into the distortion — the bass stays tight, the mids scream.
- **Saturation** (Tape, Tube, Transformer, Console), 3-band **EQ**, tempo-synced **phaser** and a two-knob **multiband compressor** (Squash / Scream).
- 37 presets, ◀ ▶ buttons on every menu to audition the options quickly.
- **18 colour themes**; the theme is saved on your computer.
- **Vector knobs**: the value is shown inside the knob; drag to turn, double-click for the default value.
- Safety chain at the end: DC blocker, −1 dBFS limiter, clipper. Filters and distortion run 2× oversampled.

## Signal chain

Oscillator → filter → VCA → dist band → distortion → saturation → EQ → phaser → multiband compressor → safety chain

## Slide and accent (303 flags)

On a 303 every sequencer step had a slide and an accent flag. In Vinegar these are notes that do not sound:

- **Slide note** (default 12 = C-1 in Cubase naming): if it is held at any point during a note, the gate stays open and the
  **next** note glides into it without retriggering the envelopes. Draw the slide note under the note the glide starts from.
  If no next note arrives within a second, the gate closes.
- **Accent note** (default 14 = D-1): a note that starts while the accent note is held is accented. The accent note may start
  together with the note or up to 10 ms after it, so the order in the DAW does not matter.
- **Accent velocity:** notes at or above this velocity are accented too (Off = only the accent note).
- Overlapping notes always glide (legato), as on most 303 clones.

Change either note with the +/− buttons or with **LEARN**: press it and play a note. Note names follow Cubase (middle C = C3);
the MIDI number in brackets is unambiguous. In FL Studio (middle C = C5) note 12 is shown as C0.

**What the accent does** (as on a 303): raises the level, overrides the Decay knob (the filter envelope always uses a short
~200 ms decay) and kicks the cutoff, and the kick goes through a "capacitor" that charges on consecutive accents, so dense
accents push the cutoff higher note by note. The more resonance, the slower it discharges.

## Notes

- **Drive** means different things per filter: diode heat in Rubber Duck, input gain in Wool Sweater, internal folding in Shrimp.
  It is sensitive; Shrimp with heavy distortion and resonance works best around 30–70 %.
- **Character** is used by Wool Sweater (0 = Pas-Isel, 1 = 303-style acid), SEM (LP → notch → HP) and Z-plane (vowel A → U).
- Changing presets does not change the slide / accent notes or the velocity limit.
- Latency: 100 samples (reported to the host).
- Filter and pedal names refer to the hardware that inspired the models; Vinegar is not affiliated with their makers.

## Building

GitHub Actions builds the Windows version (VST3 + Standalone) from every push. Clone with `git clone --recursive`:
filters and effects come from the [kirjasto](https://github.com/s2000591/kirjasto) library (submodule `lib/kirjasto`).

```sh
cmake -B build -DHP_BUILD_TESTS=ON
cmake --build build --config Release --target RenderTest
./build/RenderTest_artefacts/Release/RenderTest out   # tests + WAVs + screenshots
```

## Credits and licences

Vinegar is freeware: free for any use, including commercial music, see [LICENSE.txt](LICENSE.txt).
Built with JUCE (Starter licence) and the VST 3 SDK (MIT). VST is a registered trademark of Steinberg Media Technologies GmbH.

Fonts: IBM Plex Mono and VT323 (SIL Open Font License, see `Resources/`). Built with JUCE.

Vinegar started life as *Happo* (Finnish for "acid"). Finnish documentation and the full change history: [docs/README-fi.md](docs/README-fi.md).
