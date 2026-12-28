# Testauspalaute ja ideat (käyttäjä)

Käyttäjän testatessa keräämä lista. **Ei toteuteta ennen kuin käyttäjä antaa luvan** (bugit saa korjata heti, mutta
nekin kirjataan tähän). Kun kohta tehdään, merkitään versio perään.

## 5.12.2026 (ideat)

1. **Edellinen / seuraava -napit (◀ ▶)** valikoiden viereen, ainakin suotimen ja särötyypin valintaan, jotta
   vaihtoehdot voi käydä läpi korvalla nopeasti (vrt. Juniper v0.6.0). Idea, ei vielä toteutettu.

## 7.12.2026: julkaisuhaara (release)

Käyttäjä: "tee haposta oma haara, johon tulee julkaistava versio, tekstit englanniksi, pumin teemamoottori, pyöreät säätimet
edelleen". **Tehty release-haaraan, v1.0.0:**
- Tekstit englanniksi: parametrien nimet (DAW näkee nämä), valikot, presetit, osiot, tooltipit ja README (suomenkielinen
  README siirretty docs/README-fi.md). Parametrien tunnisteet (id) ennallaan, joten vanhat projektit ja automaatiot toimivat.
  Omat nimet käännetty: Kumiankka = Rubber Duck, Villapaita = Wool Sweater, Katkarapu = Shrimp, Muovi = Plastic, Happo-nuppi = Character / Acid.
- Pumin teemamoottori (Source/ui/Theme.h/.cpp, kopio Pumin v0.43:n paletteista): 18 teemaa, väriteemoissa osioille omat
  korostusvärit ja hehkuvat reunat, IBM Plex Mono ja VT323 kuten Pumissa. Teema on koneen asetus (Happo.settings), valinta
  otsikkorivillä ◀ ▶ -napein.
- Pyöreät nupit säilyivät, piirretään teeman väreillä (väriteemoissa arvokaari hehkuu).
- Julkaisu: workflow tekee GitHub-julkaisun vain mainista, joten release-haara tuottaa vain build-artefaktin. Julkaisu
  tehdään, kun käyttäjä päättää (esim. haara mainiin tai workflowiin release-haara).
- 7.12.2026: julkaisunimi **Vinegar** (käyttäjän valinta; ei löytynyt samannimistä syntikkaa, vain Pianobookin samplepaketti
  "Plastic Vinegar"). PRODUCT_NAME Vinegar, PLUGIN_CODE Vng1 (eri kuin mainin Happo Hpo1, joten molemmat voivat olla
  asennettuina rinnakkain; Happo-projektit eivät avaudu Vinegarilla). Asetukset: Vinegar.settings. Workflow: Vinegar.vst3 /
  Vinegar.exe / Vinegar-v*-Windows.zip. CMaken kohde ja project() ovat yhä Happo.
- 7.12.2026: **vektorinupit** (käyttäjä valitsi luonnoksista "vector"): ohut rengas, 21 asteikon ruksia (palavat arvoon asti,
  väriteemoissa hehkuen), osoitin pisteenä renkaalla, arvo ja yksikkö nupin sisällä (ei erillistä arvolaatikkoa).
  Tuplaklikkaus = oletusarvo. Arvon kirjoittaminen näppäimistöllä jäi pois (ei tekstilaatikkoa).

## 8.12.2026: julkaisun valmistelu

Käyttäjän päätökset (klo 11.06): Happo ja Vinegar pidetään erillään; freeware; jakelu itch.io, ilmoitus KVR:ään ja Redditiin.
- **Julkaisu vain käsin** release-haarasta: Actions > Build > Run workflow (haara release). Tagi `vinegar-v<versio>`
  (ei sekoitu mainin Happo-tageihin v0.x). Zipissä LICENSE.txt, README.txt (asennus, SmartScreen) ja fonttien lisenssit.
- **LICENSE.txt** (luonnos, käyttäjä tarkistaa): ilmainen kaikkeen käyttöön myös kaupalliseen musiikkiin, muuttamattoman
  zipin saa jakaa ilmaiseksi, ei myyntiä eikä muokattuja versioita, lähdekoodi nähtävillä mutta ei lisensoitu
  uudelleenkäyttöön, ei takuuta. JUCE: Starter-taso (ilmainen, tuloraja 20 000 $ / 12 kk kaikista JUCE-tuotteista,
  lahjoitukset mukaan lukien); VST 3 SDK: MIT (3.8 alkaen).
- **docs/launch/LAUNCH.md**: itch.io-sivun, KVR-uutisen ja Reddit-postauksen luonnokset ja järjestys.
- Korjaus: Scream-nupin arvosta puuttui yksikkö (nyt "+60 %").
- 8.12.2026 klo 11.50: tekijänimi **Attic Workshop** (myös itch.io). COMPANY_NAME, LICENSE.txt, README ja KVR-teksti päivitetty.
  Lisenssiasia jäi tauolle (käyttäjä: ei edistetä nyt); LICENSE.txt on yhä luonnos.
- 8.12.2026 klo 11.53: käyttäjä rekisteröi **JUCE 8 Starter -lisenssin** (aktiivinen). LICENSE.txt:n JUCE-rivi pitää paikkansa.
- 8.12.2026 klo 12.05: käyttäjä **hyväksyi LICENSE.txt:n** (ei enää luonnos). Julkaisu aluksi **vain itch.ioon**
  ("katson huomaako sen kukaan"); KVR ja Reddit myöhemmin. Itch-zip = Actionsin artefakti Vinegar-Windows (sisältää nyt
  myös LICENSE.txt:n, README.txt:n ja fonttien lisenssit); GitHub-julkaisua (workflow käsin) ei tarvita tähän.

## 24.12.2026: macOS-versio (haara `mac-build`)

Käyttäjä pyysi Vinegarista mac-version. Actions-työ `macos`: universal (arm64 + x86_64), VST3 + AU + Standalone, tarkistus auvalilla ja
pluginvalilla. Artefakti `Vinegar-macOS` sisältää valmiin zipin. Ad hoc -allekirjoitus, ei notarointia: käyttäjän pitää poistaa
karanteeni (ohje docs/README-release-mac.txt).

## 28.12.2026: Vinegar on uusi Happo

Käyttäjä: "tehdään niin että vinegar on uusi happo niin ei tarvitse ylläpitää kahta versiota". Kumoaa 8.12.2026 päätöksen pitää
ne erillään. Haarat `release` ja `mac-build` (sama commit) yhdistettiin mainiin, ja kehitys jatkuu mainissa.
- Viimeinen Happo on tagi `v0.7.0`. Sitä ei enää päivitetä.
- Tunnisteet pysyvät (Vinegar Vng1, Happo Hpo1): vanhat Happo-projektit tarvitsevat yhä asennetun Happon.
- Julkaisu tehdään edelleen vain käsin, nyt haarasta `main`.
