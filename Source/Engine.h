#pragma once
// Happo — pieni 303-tyyppinen bassosyntikka. Yksi ääni (mono), ei sekvensseriä.
// Ääniketju: oskillaattori (saha <-> kantti + sub) -> valittava suodin
// (Kumiankka / Villapaita / Katkarapu) -> VCA -> särö (+ säröä ajava kaista)
// -> saturaatio -> EQ -> phaser -> multiband-kompressori.
//
// 303:n sekvensserin liput korvataan varatuilla MIDI-nuoteilla:
//   slide-nuotti pohjassa  = gate pysyy auki ja nuotit liukuvat toisiinsa
//   aksentti-nuotti pohjassa (tai velocity >= raja) = aksentti
#include <algorithm>
#include <array>
#include <cmath>
#include "KhFilters.h"
#include "Fx.h"   // kirjasto: kfx-efektit
#include "Classics.h" // kirjasto: klassikkosuotimet
#include "Saturate.h" // kirjasto: saturaatio (nauha, putki, muuntaja, konsoli)


namespace hp
{
using namespace kfx; // Dist, Eq3, Phaser, Multiband … kirjastosta
constexpr double kPi = 3.14159265358979323846;

// uudet tyypit aina loppuun (tallennetut presetit viittaavat numeroon)
enum FilterType { fKumiankka = 0, fVillapaita, fKatkarapuLP, fKatkarapuBP, fKatkarapuHP,
                  fMoog, fSem, fMs20, fIr3109, fPolivoks, fWasp, fSteiner, fVcs3, fZPlane, fSerge,
                  fMuovi12, fMuovi24, fMuoviMoog, fMs20Ota, fMrgLpfA, fCount };   // fMs20 = Korg35, fMs20Ota = uudempi OTA-versio, fMrgLpfA = MRG LPF/a
inline bool isClassic (int t) { return (t >= fMoog && t <= fSerge) || t == fMs20Ota || t == fMrgLpfA; }
inline int classicOf (int t) { return t == fMs20Ota ? kh::cMs20Ota : (t == fMrgLpfA ? kh::cMrgLpfA : t - fMoog); }
inline bool isMuovi (int t) { return t >= fMuovi12 && t <= fMuoviMoog; }

struct Params
{
    float wave = 0.0f;       // 0 = saha, 1 = kantti
    float sub = 0.0f;        // -1 okt kantti
    float tune = 0.0f;       // puolisävelet
    int oscStart = 0;        // OscStart: mistä vaiheesta oskillaattori alkaa uudella (ei-slide) nuotilla
    int filterType = fKumiankka;
    float cutoff = 500.0f;   // Hz
    float reso = 0.7f;
    float envMod = 0.5f;
    float decay = 0.5f;      // s (normaali nuotti)
    float accent = 0.6f;
    float drive = 0.0f;      // suotimen drive / Villapaidan tulovahvistus
    float acid = 1.0f;       // Luonne: Villapaidan Happo, SEM:n LP-lovi-HP, Z-planen morph
    float keyTrack = 0.0f;
    float ampDecay = 3.0f;   // s, >= 9.9 = ei vaimene
    float slideTime = 0.06f; // s
    int slideKey = 12;       // -1 = pois
    int accentKey = 14;      // -1 = pois
    int accentVel = 100;     // 128 = pois
    float dist = 0.5f;       // RAT: gain
    float tone = 0.6f;       // RAT: 0 tumma .. 1 kirkas
    float distMix = 0.0f;    // 0 = ei säröä
    int distType = 0;        // DistType
    float bandFreq = 600.0f; // säröä ajava kaista (Hz)
    float bandFocus = 0.0f;  // 0 = koko signaali säröön, 1 = vain kaista
    float eqLow = 0.0f, eqMid = 0.0f, eqHigh = 0.0f; // dB
    float phAmount = 0.0f;   // 0 = phaser pois
    int phRate = 2;          // phaserQuarters()
    float phFeedback = 0.4f;
    float mbSquash = 0.0f;   // 0 = multiband pois
    float mbScream = 0.0f;   // -1..1
    int satModel = 0;        // 0 = pois, 1.. = kfx::SatModel + 1 (NAUHA, PUTKI, MUUNTAJA, KONSOLI)
    float satDrive = 0.4f, satChar = 0.5f, satTone = 0.0f, satMix = 1.0f;
    float volumeDb = 0.0f;
};

// ---------------------------------------------------------------------------
// PolyBLEP-oskillaattori: saha, kantti ja -1 okt kantti samasta vaiheesta.
// Oskillaattorin aloituskohta uudella nuotilla (slide ei koskaan nollaa):
//   osFree  vapaasti pyörivä (kuten analoginen 303): jokainen nuotti alkaa eri kohdasta, isku vaihtelee
//   osEdge  nollaus sahan reunaan: joka nuotti alkaa samasta kohdasta, terävin ja toistettavin isku
//           (psytrance-basso: basson alku osuu joka kerta samalla tavalla kickin hännän päälle)
//   osZero  nollaus sahan nollakohtaan: pehmeä, napsuton alku, sama joka kerta
enum OscStart { osFree = 0, osEdge, osZero, osCount };

struct Osc
{
    double ph = 0.0, sub = 0.0;
    void reset (double phase) { ph = phase; sub = 0.5 * phase; }
    static double blep(double t, double dt)
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    }
    // palauttaa (pääosc, sub)
    void next(double inc, double wave, double& main, double& subOut)
    {
        inc = std::clamp(inc, 0.0, 0.45);
        double saw = 2.0 * ph - 1.0 - blep(ph, inc);
        double t2 = ph + 0.5; if (t2 >= 1.0) t2 -= 1.0;
        double sq = (ph < 0.5 ? 1.0 : -1.0) + blep(ph, inc) - blep(t2, inc);
        // 303:n kantti on vähän pyöristynyt ja kallistunut (tehty sahasta)
        sq = 0.92 * sq + 0.08 * saw;
        main = saw + (sq - saw) * wave;

        const double sinc = inc * 0.5;
        double s2 = sub + 0.5; if (s2 >= 1.0) s2 -= 1.0;
        subOut = (sub < 0.5 ? 1.0 : -1.0) + blep(sub, sinc) - blep(s2, sinc);

        ph += inc;
        if (ph >= 1.0) { ph -= 1.0; }
        sub += sinc;
        if (sub >= 1.0) sub -= 1.0;
    }
};

// ---------------------------------------------------------------------------
class Engine
{
public:
    void prepare(double sampleRate)
    {
        fs = sampleRate;
        kum.prepare(fs); vil.prepare(fs); kat.prepare(fs);
        kat.setFlatHighs(true); // resonanssi ei laimene ylhäällä (Happo)
        cls.prepare(fs, 303);
        muo.prepare(fs);
        if (isMuovi(p.filterType)) muo.setMode(p.filterType - fMuovi12);
        if (isClassic(p.filterType)) cls.setType(classicOf(p.filterType));
        reset();
    }
    void setTransport(double bpm_, double ppq_, bool playing_)
    {
        bpm = bpm_ > 1.0 ? bpm_ : 120.0;
        if (playing_) ppq = ppq_; // muuten LFO jatkaa omaa kulkuaan
    }
    void reset()
    {
        kum.prepare(fs); vil.prepare(fs); kat.prepare(fs); rat.prepare(fs);
        kat.setFlatHighs(true);
        cls.reset();
        eq.prepare(fs); ph.prepare(fs); mb.prepare(fs);
        sat.setFixedLatency (true); sat.prepare (fs);
        applyFx();
        vil.setAcid(p.acid);
        held.fill(-1); nHeld = 0;
        gate = false; slideHeld = accentHeld = false;
        slideLatch = pendingSlide = false; pendingAge = 0; sinceOn = 0;
        ampEnv = 0.0; fEnv = 0.0; accEnv = 0.0; accCap = 0.0;
        accentOn = false; accLevel = 0.0;
        osc = {};
        smoothCut = p.cutoff;
        ctr = 0;
    }
    static constexpr int latencySamples() { return kh::Oversampler2x::latency() + Dist::latency() + Saturaatio::latency(); }

    void setParams(const Params& np)
    {
        if (np.filterType != p.filterType) resetFilter(np.filterType);
        p = np;
        applyFx();
        vil.setAcid(p.acid);
    }

    // Slide ja aksentti toimivat "lippuina" kuten 303:n sekvensserissä:
    //  * jos slide-nuotti on pohjassa missä tahansa vaiheessa nuotin aikana,
    //    nuotin loppuessa gate jää auki ja seuraava nuotti liukuu siihen ilman
    //    verhokäyrien uudelleenkäynnistystä. Järjestyksellä ei ole väliä (DAW voi
    //    lähettää samanaikaiset nuotit missä järjestyksessä tahansa).
    //  * aksentti-nuotti pohjassa nuotin alkaessa (tai enintään 10 ms sen jälkeen)
    //    tai velocity >= raja -> aksentti.
    void noteOn(int note, float velocity)
    {
        if (note == p.slideKey)
        {
            slideHeld = true;
            if (gate || nHeld > 0) slideLatch = true;
            return;
        }
        if (note == p.accentKey)
        {
            accentHeld = true;
            if (gate && sinceOn < (long)(0.01 * fs) && !accentOn) startAccent(false);
            return;
        }

        const bool legato = nHeld > 0 || pendingSlide;
        push(note);
        targetPitch = note;
        const bool acc = accentHeld || (int)std::lround(velocity * 127.0f) >= p.accentVel;
        pendingSlide = false;
        slideLatch = slideHeld; // tämän nuotin oma lippu
        sinceOn = 0;

        if (legato && gate)
        {
            // slide: sävel liukuu, verhokäyrät jatkavat (kuten 303:ssa)
            sliding = true;
            accentOn = acc;
        }
        else
        {
            sliding = false;
            pitch = note;
            if (p.oscStart == osEdge) osc.reset (0.0);
            else if (p.oscStart == osZero) osc.reset (0.5);
            gate = true;
            fEnv = 1.0;
            accentOn = false;
            if (acc) startAccent(true);
            attack = true;
        }
    }

    void noteOff(int note)
    {
        if (note == p.slideKey) { slideHeld = false; return; }
        if (note == p.accentKey) { accentHeld = false; return; }
        remove(note);
        if (nHeld > 0)
        {
            targetPitch = held[(size_t)nHeld - 1]; // viimeisin pohjassa oleva
            sliding = true;
        }
        else if (slideLatch || slideHeld)
        {
            pendingSlide = true;   // gate auki seuraavaan nuottiin
            pendingAge = 0;
            slideLatch = false;
        }
        else
            gate = false;
    }

    void allNotesOff(bool hard)
    {
        held.fill(-1); nHeld = 0; gate = false; slideHeld = accentHeld = false;
        slideLatch = pendingSlide = false;
        if (hard) { ampEnv = 0.0; }
    }

    void render(float* L, float* R, int n)
    {
        const double dt = 1.0 / fs;
        const double vol = std::pow(10.0, p.volumeDb / 20.0);
        const double kAmpRel = std::exp(-dt / 0.006);
        const double kAtt = 1.0 - std::exp(-dt / 0.0015);
        const double kAmpDec = p.ampDecay >= 9.9f ? 1.0 : std::exp(-dt / (p.ampDecay / 4.6));
        // aksentoitu nuotti käyttää aina lyhyttä decayta (kuten 303)
        const double kFDecN = std::exp(-dt / ((double)p.decay / 4.6));
        const double kFDecA = std::exp(-dt / (0.2 / 4.6));
        const double kAccDec = std::exp(-dt / (0.2 / 4.6));
        // accent sweep -kondensaattori: lataus nopea, purku sitä hitaampi mitä
        // isompi resonanssi -> peräkkäiset aksentit kasautuvat
        const double kCapUp = 1.0 - std::exp(-dt / 0.03);
        const double kCapDn = 1.0 - std::exp(-dt / (0.12 + 0.5 * p.reso));
        const double kSlide = 1.0 - std::exp(-dt / std::max(0.002, p.slideTime / 3.0));
        const double kCutSm = 1.0 - std::exp(-dt / 0.01);
        const double kAccLvl = 1.0 - std::exp(-dt / 0.003);

        const long pendingMax = (long)(1.0 * fs);
        const double dPpq = bpm / 60.0 / fs;
        for (int i = 0; i < n; ++i)
        {
            ++sinceOn;
            // avoin slide ilman seuraavaa nuottia: suljetaan sekunnin päästä
            if (pendingSlide && !slideHeld && ++pendingAge > pendingMax) { pendingSlide = false; gate = false; }
            // --- verhokäyrät
            if (gate)
            {
                if (attack)
                {
                    ampEnv += (1.0 - ampEnv) * kAtt;
                    if (ampEnv > 0.995) attack = false;
                }
                else ampEnv *= kAmpDec;
            }
            else { ampEnv *= kAmpRel; attack = false; }
            fEnv *= accentOn ? kFDecA : kFDecN;
            accEnv *= kAccDec;
            const double capT = accentOn ? accEnv : 0.0;
            accCap += (capT - accCap) * (capT > accCap ? kCapUp : kCapDn);
            accLevel += ((accentOn ? 1.0 : 0.0) - accLevel) * kAccLvl;

            // --- sävel
            if (sliding) pitch += (targetPitch - pitch) * kSlide;
            else pitch = targetPitch;
            const double hz = 440.0 * std::pow(2.0, (pitch + p.tune - 69.0) / 12.0);

            double m, s;
            osc.next(hz / fs, p.wave, m, s);
            const double x = 0.5 * (m * (1.0 - 0.35 * p.sub) + 0.9 * p.sub * s);

            // --- suotimen ohjaus (päivitetään 16 näytteen välein)
            smoothCut += (p.cutoff - smoothCut) * kCutSm;
            if ((ctr++ & 15) == 0)
            {
                const double envOct = 4.5 * p.envMod * fEnv;
                const double accOct = 3.0 * p.accent * accCap;
                const double keyOct = p.keyTrack * (pitch - 36.0) / 12.0;
                const double c = std::clamp(smoothCut * std::pow(2.0, envOct + accOct + keyOct), 20.0, 18000.0);
                setFilter(c);
            }
            double y = runFilter((float)x);

            // --- VCA (aksentti nostaa tasoa)
            y *= ampEnv * (0.75 + 0.75 * p.accent * accLevel);

            double out = rat.process((float)y);
            { double r = out; sat.process (out, r); }   // saturaatio (vakioviive myös pois päältä)
            out = eq.process(out);
            out = ph.process(out, ppq);
            out = mb.process(out);
            ppq += dPpq;
            out *= vol;
            L[i] = R[i] = (float)out;
        }
    }

    // käyttöliittymän LEDeille
    bool gateLed() const   { return gate; }
    bool slideLed() const  { return gate && (slideHeld || slideLatch || pendingSlide || sliding); }
    bool accentLed() const { return gate && accentOn; }

private:
    double fs = 48000.0;
    Params p;
    kh::KumiankkaFilter kum;
    kh::VillapaitaFilter vil;
    kh::KatkarapuFilter kat;
    // klassikkojen tasot Kumiankan tasolle (mitattu acid-linjalla, reso 0.85)
    static constexpr double classicGain[10] = { 0.88, 0.35, 0.36, 0.82, 0.35, 0.34, 0.335, 1.9, 0.32, 3.6 };
    kh::ClassicFilter cls;   // Moog, SEM, MS-20, IR3109, Polivoks, Wasp, Steiner-Parker, VCS3, Z-plane, Serge
    kh::MuoviFilter muo;     // 2000-luvun alun "muovinen" digitaalinen suodin (vertailukohta)
    static constexpr double muoviGain[3] = { 0.335, 0.21, 1.07 };   // mitattu acid-linjalla (reso 0.7)
    Dist rat;
    Saturaatio sat;
    Eq3 eq;
    Phaser ph;
    Multiband mb;
    Osc osc;
    double bpm = 120.0, ppq = 0.0;

    void applyFx()
    {
        rat.set(p.dist, p.tone, p.distMix, p.distType, p.bandFreq, p.bandFocus);
        eq.set(p.eqLow, p.eqMid, p.eqHigh);
        ph.set(p.phAmount, p.phRate, p.phFeedback);
        mb.set(p.mbSquash, p.mbScream);
        Saturaatio::Params sp;
        sp.model = std::max (0, p.satModel - 1); sp.drive = p.satModel > 0 ? p.satDrive : 0.0; sp.character = p.satChar;
        sp.tone = p.satModel > 0 ? p.satTone : 0.0; sp.mix = p.satMix; sp.speed = 1;
        sat.set (sp);
    }

    std::array<int, 16> held {};
    int nHeld = 0;
    bool gate = false, attack = false, slideHeld = false, accentHeld = false, accentOn = false, sliding = false;
    bool slideLatch = false, pendingSlide = false;
    long sinceOn = 0, pendingAge = 0;
    double pitch = 36.0, targetPitch = 36.0;
    double ampEnv = 0, fEnv = 0, accEnv = 0, accCap = 0, accLevel = 0, smoothCut = 500.0;
    unsigned ctr = 0;

    void startAccent(bool fresh)
    {
        accentOn = true;
        accEnv = 1.0;
        if (!fresh) fEnv = std::max(fEnv, 0.95);
    }

    void push(int note)
    {
        remove(note);
        if (nHeld == (int)held.size())
        {
            std::rotate(held.begin(), held.begin() + 1, held.end());
            --nHeld;
        }
        held[(size_t)nHeld++] = note;
    }
    void remove(int note)
    {
        for (int i = 0; i < nHeld; ++i)
            if (held[(size_t)i] == note)
            {
                for (int j = i; j < nHeld - 1; ++j) held[(size_t)j] = held[(size_t)j + 1];
                --nHeld;
                return;
            }
    }

    void resetFilter(int type)
    {
        if (type == fKumiankka) kum.reset();
        else if (type == fVillapaita) vil.reset();
        else if (isClassic(type)) { cls.setType(classicOf(type)); cls.reset(); }
        else if (isMuovi(type)) { muo.setMode(type - fMuovi12); muo.reset(); }
        else kat.reset();
    }

    void setFilter(double c)
    {
        switch (p.filterType)
        {
            case fKumiankka:  kum.set(c, p.reso, p.drive); break;
            case fVillapaita: vil.set(c, p.reso, 0.35 + 0.65 * p.drive); break;
            case fKatkarapuLP: case fKatkarapuBP: case fKatkarapuHP: kat.set(c, p.reso, p.drive); break;
            case fMuovi12: case fMuovi24: case fMuoviMoog: muo.set(c, p.reso, p.drive); break;
            default:
                // Serge BP-tilassa, muut LP; Luonne = SEM:n LP-lovi-HP ja Z-planen morph
                cls.set(c, p.filterType == fSerge ? 0.7 * p.reso : p.reso, p.drive, 0, p.filterType == fSem ? 1.0 - p.acid : p.acid, 0.5);
                break;
        }
    }

    double runFilter(float x)
    {
        switch (p.filterType)
        {
            // tasot karkeasti samoiksi (mitattu acid-linjalla)
            case fKumiankka:   return kum.process(x);
            case fVillapaita:  return 1.3 * vil.process(x);
            case fKatkarapuLP: return 3.0 * kat.process(x).lp;
            case fKatkarapuBP: return 5.0 * kat.process(x).bp;
            case fKatkarapuHP: return 5.0 * kat.process(x).hp;
            case fMuovi12: case fMuovi24: case fMuoviMoog: return muoviGain[p.filterType - fMuovi12] * muo.process(x);
            // MS-20: resonanssin rajoitus riippuu tasosta; mallin nimellistaso on tulon huippu 1 (saha täällä 0,5)
            case fMs20:    return classicGain[fMs20 - fMoog] * 0.5 * cls.process(2.0f * x);
            case fMs20Ota: return classicGain[fMs20 - fMoog] * 0.5 * cls.process(2.0f * x);
            // MRG LPF/a: tuloasteen kyllästys riippuu tasosta, sama nimellistaso. Taso sama kuin IR3109:llä acid-linjalla
            // (reso 0,6, drive 0,3); DRIVE on moduulin GAIN, joten se myös nostaa tasoa
            case fMrgLpfA: return 0.82 * 0.5 * cls.process(2.0f * x);
            default:           return classicGain[p.filterType - fMoog] * cls.process(x);
        }
    }
};
} // namespace hp
