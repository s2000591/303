#pragma once
// Happo — pieni 303-tyyppinen bassosyntikka. Yksi ääni (mono), ei sekvensseriä.
// Ääniketju: oskillaattori (saha <-> kantti + sub) -> valittava suodin
// (Kumiankka / Villapaita / Katkarapu) -> VCA -> RAT-tyyppinen särö.
//
// 303:n sekvensserin liput korvataan varatuilla MIDI-nuoteilla:
//   slide-nuotti pohjassa  = gate pysyy auki ja nuotit liukuvat toisiinsa
//   aksentti-nuotti pohjassa (tai velocity >= raja) = aksentti
#include <algorithm>
#include <array>
#include <cmath>
#include "filtteri/KhFilters.h"

namespace hp
{
constexpr double kPi = 3.14159265358979323846;

enum FilterType { fKumiankka = 0, fVillapaita, fKatkarapuLP, fKatkarapuBP, fKatkarapuHP, fCount };

struct Params
{
    float wave = 0.0f;       // 0 = saha, 1 = kantti
    float sub = 0.0f;        // -1 okt kantti
    float tune = 0.0f;       // puolisävelet
    int filterType = fKumiankka;
    float cutoff = 500.0f;   // Hz
    float reso = 0.7f;
    float envMod = 0.5f;
    float decay = 0.5f;      // s (normaali nuotti)
    float accent = 0.6f;
    float drive = 0.0f;      // suotimen drive / Villapaidan tulovahvistus
    float acid = 1.0f;       // Villapaidan Happo
    float keyTrack = 0.0f;
    float ampDecay = 3.0f;   // s, >= 9.9 = ei vaimene
    float slideTime = 0.06f; // s
    int slideKey = 12;       // -1 = pois
    int accentKey = 14;      // -1 = pois
    int accentVel = 100;     // 128 = pois
    float dist = 0.5f;       // RAT: gain
    float tone = 0.6f;       // RAT: 0 tumma .. 1 kirkas
    float distMix = 0.0f;    // 0 = ei säröä
    float volumeDb = 0.0f;
};

// ---------------------------------------------------------------------------
// PolyBLEP-oskillaattori: saha, kantti ja -1 okt kantti samasta vaiheesta.
struct Osc
{
    double ph = 0.0, sub = 0.0;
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
// RAT-tyyppinen särö: taajuusriippuvainen op-amp-vahvistus (basso säröytyy
// vähemmän kuin keskialue), op-ampin kaistanrajoitus suurella gainilla
// (LM308:n "tumma kuumuus"), kova diodileikkaus maahan ja yksinapainen
// Filter-säädin. Ajetaan 2x ylinäytteistettynä, dry/wet sekoitetaan samassa
// taajuudessa, joten viive on molemmille sama.
class Rat
{
public:
    void prepare(double fs)
    {
        fsBase = fs; fs2 = 2.0 * fs;
        osU = {}; osD = {};
        hp1 = hp2 = lpBw = lpTone = 0.0; hp1x = hp2x = 0.0;
        dc.prepare(fs);
    }
    static constexpr int latency() { return kh::Oversampler2x::latency(); }

    void set(double distAmt, double toneAmt, double mixAmt)
    {
        gain = std::pow(10.0, (distAmt * distAmt * 62.0) / 20.0); // 1x .. ~1250x
        mix = mixAmt;
        aHp1 = std::exp(-2.0 * kPi * 60.0 / fs2);
        aHp2 = std::exp(-2.0 * kPi * 1500.0 / fs2);
        const double bw = std::clamp(900000.0 / gain, 1200.0, 0.4 * fs2);
        aBw = 1.0 - std::exp(-2.0 * kPi * bw / fs2);
        const double tf = 450.0 * std::pow(40.0, toneAmt); // 450 Hz .. 18 kHz
        aTone = 1.0 - std::exp(-2.0 * kPi * std::min(tf, 0.45 * fs2) / fs2);
        makeup = 0.55 / (1.0 + 0.15 * distAmt);
    }

    float process(float x)
    {
        double a, b;
        osU.upsample(x, a, b);
        const double ya = tick(a), yb = tick(b);
        return (float)dc.process(osD.downsample(ya, yb));
    }

private:
    double fsBase = 48000.0, fs2 = 96000.0;
    double gain = 1.0, mix = 0.0, makeup = 0.5;
    double aHp1 = 0.99, aHp2 = 0.9, aBw = 0.5, aTone = 0.5;
    double hp1 = 0, hp2 = 0, hp1x = 0, hp2x = 0, lpBw = 0, lpTone = 0;
    kh::Oversampler2x osU, osD;
    kh::DcBlock dc;

    double tick(double x)
    {
        // kaksi RC-haaraa: vahvistus nousee 60 Hz:n ja 1.5 kHz:n yläpuolella
        hp1 = aHp1 * (hp1 + x - hp1x); hp1x = x;
        hp2 = aHp2 * (hp2 + x - hp2x); hp2x = x;
        double v = x + (gain - 1.0) * (0.35 * hp1 + 0.65 * hp2);
        lpBw += aBw * (v - lpBw);                    // op-ampin kaistanleveys
        // 1N914-pari: kova mutta ei täysin terävä polvi (~0.6 V)
        const double u = lpBw / 0.6;
        double c = 0.6 * u / std::pow(1.0 + std::pow(std::abs(u), 4.0), 0.25);
        lpTone += aTone * (c - lpTone);
        const double wet = lpTone * makeup * 0.7;
        return x + (wet - x) * mix;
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
        reset();
    }
    void reset()
    {
        kum.prepare(fs); vil.prepare(fs); kat.prepare(fs); rat.prepare(fs);
        rat.set(p.dist, p.tone, p.distMix);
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
    static constexpr int latencySamples() { return kh::Oversampler2x::latency() + Rat::latency(); }

    void setParams(const Params& np)
    {
        if (np.filterType != p.filterType) resetFilter(np.filterType);
        p = np;
        rat.set(p.dist, p.tone, p.distMix);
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
            out *= vol;
            L[i] = R[i] = (float)out;
        }
    }

private:
    double fs = 48000.0;
    Params p;
    kh::KumiankkaFilter kum;
    kh::VillapaitaFilter vil;
    kh::KatkarapuFilter kat;
    Rat rat;
    Osc osc;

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
        else kat.reset();
    }

    void setFilter(double c)
    {
        switch (p.filterType)
        {
            case fKumiankka:  kum.set(c, p.reso, p.drive); break;
            case fVillapaita: vil.set(c, p.reso, 0.35 + 0.65 * p.drive); break;
            default:          kat.set(c, p.reso, p.drive); break;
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
            default:           return 5.0 * kat.process(x).hp;
        }
    }
};
} // namespace hp
