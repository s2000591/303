# Happo

> Happo on nyt **Vinegar** (28.12.2026), ks. [README](../README.md). Tämä on Happon suomenkielinen ohje.
> Viimeinen Happo on tagi `v0.7.0`.

Pieni 303-tyyppinen bassosyntikka (VST3 + Standalone, Windows) omiin bassolinjoihin.
Yksi ääni, ei sekvensseriä: linjat soitetaan DAW:sta, ja 303:n slide- ja aksenttiliput
annetaan varatuilla MIDI-nuoteilla.

Suotimet, efektit ja turvaketju tulevat [kirjasto](https://github.com/s2000591/kirjasto)-reposta (submodule `lib/kirjasto`). Kloonaa `git clone --recursive`.

## Ääniketju

Oskillaattori (saha ↔ kantti + −1 okt sub) → suodin → VCA → säröä ajava kaista → särö → saturaatio → EQ → phaser → multiband-kompressori → turvaketju

| Osa | Säätimet | Huom. |
|---|---|---|
| Oskillaattori | Aalto, Sub, Viritys, Alkuvaihe | Aalto liukuu sahasta kanttiin. Sub ja liukuva aalto ovat lisäyksiä 303:een verrattuna. **Alkuvaihe** uudella nuotilla (slide jatkaa aina): *vapaa* (kuten 303, isku vaihtelee nuotista toiseen), *reunasta* (joka nuotti alkaa sahan reunasta: terävä, aina samanlainen isku, esim. psytrance-basso kickin perään) tai *nollasta* (pehmeä, napsuton alku, aina samanlainen) |
| Suodin | Tyyppi, Cutoff, Reso, Env Mod, Decay, Aksentti, Drive, Luonne, Seuranta | Tyypit: **Kumiankka** (303-tyyppinen diodiporras), **Villapaita** (Luonne = acid-tila, 0 = Pas-Isel, 1 = 303-henkinen), **Katkarapu** LP/BP/HP sekä kirjaston klassikot: **Moog**, **SEM** (Luonne: 1 = LP, puolivälissä lovi, 0 = HP), **MS-20 (Korg35)** ja **MS-20 (OTA)** (vanhempi ja uudempi MS-20-suodin, viritetty oikean laitteen äänitteestä), **IR3109** (Juno), **Polivoks**, **Wasp**, **Steiner-Parker**, **VCS3**, **Z-plane** (Luonne = vokaalimorph A → U), **Serge VCFQ** (BP) ja **MRG LPF/a** (AS3320, "18 dB + 6 dB", mitattu demovideosta: resonanssi ohentaa bassoa, Drive = moduulin GAIN), sekä **Muovi 12 dB / 24 dB / Moog (2002)**: tahallisesti 2000-luvun alun freeware-aikakauden digitaalinen suodin vertailukohdaksi (biquad suorassa muodossa tai musicdsp-Moog, kertoimet ≈0,73 ms:n välein eli porrastuu moduloidessa, ei saturaatiota, kova leikkaus). Klassikoiden tasot on sovitettu Kumiankan tasolle. Mallien kuvaus [kirjastossa](https://github.com/s2000591/kirjasto#klassikkosuotimet-classicsh-nimiavaruus-kh). Cutoff on logaritminen, 60 Hz – 5 kHz, eli keskellä noin 550 Hz |
| VCA & slide | VCA-decay (max = ∞, ei vaimene), Slide-aika | 303:ssa molemmat olivat kiinteitä |
| Särö | Tyyppi, Särö, Sävy, Mix | Mix 0 = ei säröä. Tyypit: **RAT** (op-ampin kaistanrajoitus, kova diodileikkaus), **Overdrive** (Tube Screamer: vain 720 Hz:n yläpuoli säröytyy, basso pysyy puhtaana), **Fuzz** (Big Muff: kaksi leikkausastetta ja keskikuoppa), **Taittaja** (aaltotaittaja), **Bittimurska** (näytetaajuus ja bitit alas, aliasointi tarkoituksellista) sekä pedaalimallit kytkentöjen mukaan: **TS808**, **Big Muff**, **DS-1**, **Distortion+**, **Fuzz Face** (Sävy = bias: alhaalla ääni pätkii), **Octavia** (oktaavi ylös + fuzz), **HM-2** (moottorisaha: Sävy nostaa bassoa ja yläkeskiä) ja **Klon** (puhdas sekoittuu säröön). Kaikki 2× ylinäytteistettyinä, mallien kuvaus [kirjastossa](https://github.com/s2000591/kirjasto#pedaalimallit-kfxdist) |
| Särön kaista | Kaista, Fokus | Fokus 0 = koko signaali säröön. Ylöspäin yhä enemmän pelkkä Kaista (200 Hz – 2 kHz) menee korostettuna säröön, ja loppu kulkee puhtaana rinnalla. Basso pysyy tiukkana, keskialue kirkuu. Acidille hyvä alue on noin 400–800 Hz |
| Saturaatio | Malli, Määrä, Luonne, Sävy, Mix | Kirjaston `kfx::Saturaatio`. **Nauha** (hystereesi ja esikorostus: diskantti puristuu ensin, Luonne = alibias), **Putki** (triodi, parilliset harmoniset; Luonne = biasin siirtymä ja notkahdus kovalla soitolla), **Muuntaja** (vain basso kyllästyy; Luonne = jakotaajuus 60–300 Hz), **Konsoli** (hyvin lievä väri). Määrä ei nosta tasoa. Pois = ohitus (viive pysyy samana) |
| EQ | Basso, Keski, Kirkkaus | ±12 dB: low shelf 120 Hz, keski 800 Hz, high shelf 3,5 kHz |
| Phaser | Määrä, Nopeus, Feedback | 6 vaihetta, pyyhkäisy 200 Hz – 4 kHz. Nopeus on tahdistettu tempoon (4 tahtia … 1/16), ja pyyhkäisy alkaa alhaalta tahdin alussa. Määrä 0 = pois |
| Puristus | Puristus, Kiljunta | 3 kaistaa (150 Hz / 2,5 kHz). Puristuksen alussa vain alaspäin (liimaa aksentit), puolivälistä alkaen OTT-tyyppisesti myös ylöspäin. **Kiljunta**: − = keski- ja yläkaistan resonanssipiikit painetaan alas, + = keski ja ylä vain ylöspäin, jolloin kirkuna ja hännät tulevat esiin. 0 = pois |
| Ulos | Voimakkuus | Lopussa aina turvaketju (DC-esto, limitteri −1 dBFS, leikkuri) |

**Drive** tarkoittaa suotimesta riippuen eri asiaa: Kumiankassa diodien kuumuutta, Villapaidassa tulovahvistusta ja Katkarapussa sisäistä säröä/taittumista. Drive on herkkä, ja sopiva kohta riippuu muista säätimistä. Esimerkiksi Katkarapu kovalla säröllä ja resonanssilla toimii parhaiten noin 30–70 %:ssa.

**Katkaravun resonanssi** pysyy Happossa täytenä myös korkeilla cutoffeilla. Kirjaston oletuksessa (`setFlatHighs(false)`) resonanssi laimenee 900 Hz:n yläpuolella, jolloin Env Modin ja aksenttien ylös viemä cutoff lakkasi kiljumasta.

## Slide ja aksentti (303-liput)

303:n sekvensserissä jokaisella askeleella oli slide- ja aksenttilippu. Happossa ne korvataan nuoteilla,
jotka eivät soi:

- **Slide-nuotti** (oletus 12 = C-1 Cubase-nimillä): jos se on pohjassa missä tahansa vaiheessa nuotin aikana,
  gate jää nuotin jälkeen auki ja **seuraava** nuotti liukuu siihen ilman, että verhokäyrät käynnistyvät
  uudelleen. Tämä vastaa 303:n slide-lippua askeleella. Piirrä slide-nuotti sen nuotin alle, josta liuku lähtee.
  Jos seuraavaa nuottia ei tule sekunnin kuluessa, gate sulkeutuu.
- **Aksenttinuotti** (oletus 14 = D-1): nuotti, jonka alussa aksenttinuotti on pohjassa, on aksentoitu.
  Aksenttinuotti voi alkaa samaan aikaan tai enintään 10 ms nuotin jälkeen, joten DAW:n järjestyksellä
  ei ole väliä.
- **Aksentti-velocity**: myös tätä kovempi velocity laukaisee aksentin (128 = pois).
- Päällekkäiset nuotit liukuvat aina (legato), kuten useimmissa 303-klooneissa.

Kummankin nuotin voi vaihtaa +/−-napeilla tai **Opi**-napilla: paina nappia ja soita nuotti.
Nuottinimet ovat Cubase-tyyliin (keski-C = C3); suluissa on MIDI-numero, joka on yksiselitteinen.
FL Studiossa (keski-C = C5) sama nuotti 12 näkyy nimellä C0.

**Mitä aksentti tekee** (kuten 303:ssa):
1. nostaa äänenvoimakkuutta,
2. ohittaa Decay-säätimen: suodinverhokäyrä käyttää aina lyhyttä noin 200 ms:n decayta, ja cutoffiin tulee lisänykäisy,
3. **accent sweep**: nykäisy kulkee "kondensaattorin" kautta, joka latautuu peräkkäisistä aksenteista,
   joten tiheät aksentit nostavat cutoffia nuotti nuotilta. Mitä isompi resonanssi, sitä hitaammin se
   purkautuu ja sitä enemmän kasautuu.

## Presetit

| # | Nimi | Näyte |
|---|---|---|
| 1 | Perus 303 | `samples/p1_perus_303.mp3` |
| 2 | Squelch | `samples/p2_squelch.mp3` |
| 3 | RAT-happo | `samples/p3_rat_happo.mp3` |
| 4 | Villapaita-happo | `samples/p4_villapaita_happo.mp3` |
| 5 | Villapaita paksu | `samples/p5_villapaita_paksu.mp3` |
| 6 | Goa-rulla | `samples/p6_goa_rulla.mp3` |
| 7 | Kantti-chip | `samples/p7_kantti_chip.mp3` |
| 8 | Katkarapu BP | `samples/p8_katkarapu_bp.mp3` |
| 9 | Drone-ulina | `samples/p9_drone_ulina.mp3` (sama acid-kuvio, VCA ei vaimene) |
| 10 | Kiljuva rapu | `samples/p10_kiljuva_rapu.mp3` (Katkarapu, kaista 600 Hz, puristus + kiljunta) |
| 11 | Goa-phaser | `samples/p11_goa_phaser.mp3` (2 tahdin phaser) |
| 12 | TS-kirskuja | `samples/p12_ts_kirskuja.mp3` |
| 13 | Fuzz-happo | `samples/p13_fuzz_happo.mp3` |
| 14 | Taittohappo | `samples/p14_taittohappo.mp3` |
| 15 | Bittihappo | `samples/p15_bittihappo.mp3` |
| 16 | OTT-happo | `samples/p16_ott_happo.mp3` |
| 17 | Octavia-kirkuna | `samples/p17_octavia_kirkuna.mp3` |
| 18 | Moottorisaha | `samples/p18_moottorisaha.mp3` |
| 19 | Pätkivä Fuzz Face | `samples/p19_patkiva_fuzz_face.mp3` |
| 20 | Muff-seinä | `samples/p20_muff_seina.mp3` |
| 21 | TS808-happo | `samples/p21_ts808_happo.mp3` |
| 22 | Klon-ärjy | `samples/p22_klon_arjy.mp3` |
| 23 | DS-1-happo | `samples/p23_ds1_happo.mp3` |
| 24 | Distortion+-happo | `samples/p24_distortion_plus_happo.mp3` |
| 25 | Moog-happo | `samples/p25_moog_happo.mp3` |
| 26 | MS-20-kirkuja | `samples/p26_ms20_kirkuja.mp3` |
| 27 | Polivoks-ryske | `samples/p27_polivoks_ryske.mp3` |
| 28 | Wasp-surina | `samples/p28_wasp_surina.mp3` |
| 29 | Steiner-kirkuna | `samples/p29_steiner_kirkuna.mp3` |
| 30 | VCS3-avaruushappo | `samples/p30_vcs3_avaruushappo.mp3` |
| 31 | SEM-lovi | `samples/p31_sem_lovi.mp3` |
| 32 | Juno-happo | `samples/p32_juno_happo.mp3` |
| 33 | Z-plane-puhuja | `samples/p33_zplane_puhuja.mp3` |
| 34 | Serge-soiva | `samples/p34_serge_soiva.mp3` |
| 35 | Freeware-happo 2002 | (Muovi Moog) |
| 36 | Lasinen biquad | (Muovi 24 dB) |
| 37 | MRG-happo | (MRG LPF/a) |

Näytteet on renderöity testiohjelmalla oikean prosessorin läpi (138 BPM, kuviossa slide- ja aksenttinuotit).
Presetin vaihto ei muuta slide-/aksenttinuotteja eikä velocity-rajaa.

## Rakentaminen

GitHub Actions rakentaa Windows-version (VST3 + Standalone) jokaisesta pushista. Kun versio nousee
`CMakeLists.txt`:ssä, mainin build tekee julkaisun zip-tiedostolla.

```sh
cmake -B build -DHP_BUILD_TESTS=ON
cmake --build build --config Release --target RenderTest
./build/RenderTest_artefacts/Release/RenderTest out   # testit + WAVit + editor.png
```

## Viive

Suotimet ja särö ajetaan 2× ylinäytteistettynä; viive (30 näytettä) ilmoitetaan isännälle.

## Muutokset

- **7.12.2026, v0.7.0:** edellinen / seuraava -napit (◀ ▶) kaikkien valikoiden viereen: presetit, suodin, alkuvaihe,
  särö ja saturaatio. Vaihtoehdot kiertävät ympäri, joten ne voi käydä läpi korvalla.
- **5.12.2026, v0.6.4:** kirjaston suodin- ja efektiparannukset (kirjasto 1911dc1, mittaukset kirjaston
  `docs/suotimien-parannus.md`). **IR3109, Polivoks, Wasp, Steiner-Parker ja VCS3** uudelleen rakennettu: viritys ja
  resonanssi pysyvät koko alueella, laskostuminen pienempi (VCS3 ja Polivoks 4x-ylinäytteistettyinä, Z-plane 2x).
  **Särö** 8x-ylinäytteistettynä (laskostuminen -30...-60 -> -43...-104 dB), **saturaation nauhamalli** ilman
  aliharmonista rahinaa. Tasot ennallaan (suotimet ±0,6 dB, särötyypit ±0,1 dB); IR3109 on 1,6 dB kirkkaampi acid-
  linjalla. Ilmoitettu viive 45 -> 100 näytettä (2,1 ms). Suoritinkuorma: särö 0,5 -> 2,6 % (aina päällä, koska viive
  pidetään vakiona).
- **5.12.2026, v0.6.3:** uusi suodintyyppi **MRG LPF/a** (MRG Synthesizersin AS3320-suodin, "18 dB + 6 dB"; kirjasto 600dde8),
  mitattu demovideon äänestä. Resonanssi ohentaa bassoa (ei kompensaatiota). Drive on moduulin GAIN: se kyllästyy nopeasti,
  nostaa ja lukitsee tason ja tuo basson takaisin. Neljännen navan etäisyys on arvio (ei mitattavissa äänitteestä).
  Uusi preset **MRG-happo**. Mittaus: kirjaston `docs/mrg-lpfa.md`.
- **4.12.2026, v0.6.2:** **MS-20-suodin uusiksi** (kirjasto 46087ac): vanha malli kadotti resonanssin normaalilla tasolla.
  Nyt kaksi tyyppiä: **MS-20 (Korg35)** (pehmeä, kohisee) ja **MS-20 (OTA)** (kovempi resonanssi, rosoinen purske
  matalilla harmonisilla). MS-20-kirkuja-preset soi nyt selvästi kirkuvampana.
- **4.12.2026, v0.6.1:** suotimiin **Muovi 12 dB / 24 dB / Moog (2002)** (kirjaston `kh::MuoviFilter`) vertailukohdaksi, ja presetit Freeware-happo 2002 ja Lasinen biquad.
- **3.12.2026, v0.6.0:** **Saturaatio** särön jälkeen: nauha, putki, muuntaja tai konsoli (kirjaston `kfx::Saturaatio`). Ikkuna kasvoi neljään riviin (980 × 870).
- **3.12.2026, v0.5.0:** oskillaattorin **Alkuvaihe** (vapaa / reunasta / nollasta). Idea psytrance-kick + basso -videosta:
  kun basson oskillaattori alkaa joka nuotilla samasta kohdasta, basson ja kickin hännän summa on joka iskulla sama.
