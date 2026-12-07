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
