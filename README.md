# Happo

Pieni 303-tyyppinen bassosyntikka (VST3 + Standalone, Windows) omiin bassolinjoihin.
Yksi ääni, ei sekvensseriä: linjat soitetaan DAW:sta, ja 303:n slide- ja aksenttiliput
annetaan varatuilla MIDI-nuoteilla.

Suotimet tulevat [filtteri](https://github.com/s2000591/filtteri)-reposta (`Source/filtteri/KhFilters.h`, kopio).

## Ääniketju

Oskillaattori (saha ↔ kantti + −1 okt sub) → suodin → VCA → RAT-tyyppinen särö → turvaketju

| Osa | Säätimet | Huom. |
|---|---|---|
| Oskillaattori | Aalto, Sub, Viritys | Aalto liukuu sahasta kanttiin. Sub ja liukuva aalto ovat lisäyksiä 303:een verrattuna |
| Suodin | Tyyppi, Cutoff, Reso, Env Mod, Decay, Aksentti, Drive, Happo, Seuranta | Tyypit: **Kumiankka** (303-tyyppinen diodiporras), **Villapaita** (Happo = acid-tila, 0 = Pas-Isel, 1 = 303-henkinen), **Katkarapu** LP/BP/HP |
| VCA & slide | VCA-decay (max = ∞, ei vaimene), Slide-aika | 303:ssa molemmat olivat kiinteitä |
| Särö (RAT) | Särö, Sävy, Mix | Mix 0 = ei säröä. Op-ampin kaistanrajoitus suurella gainilla, kova diodileikkaus, Filter-tyyppinen sävysäädin |
| Ulos | Voimakkuus | Lopussa aina turvaketju (DC-esto, limitteri −1 dBFS, leikkuri) |

**Drive** tarkoittaa suotimesta riippuen eri asiaa: Kumiankassa diodien kuumuutta, Villapaidassa tulovahvistusta ja Katkarapussa sisäistä säröä/taittumista.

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
