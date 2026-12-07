// Offline-renderöinti oikean prosessorin läpi: acid-kuvio slide- ja
// aksenttinuoteilla jokaisella suotimella ja jokaisella presetillä.
// Tarkistaa NaN:t, tasot, slide-gaten ja aksentin vaikutuksen; kirjoittaa WAVit.
// HP_BUILD_TESTS=ON; ajo: RenderTest [kansio]
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

namespace
{
const double SR = 48000.0;
const int BLOCK = 256;

struct Ev { double t; int note; bool on; float vel; };

void setParam (HappoProcessor& p, const char* pid, float v)
{
    auto* prm = p.apvts.getParameter (pid);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

// 16 askelta, 138 BPM. Liput tulevat varatuilla nuoteilla 12 (slide) ja 14 (aksentti),
// samaan aikaan kuin nuotti ja välillä tarkoituksella "väärässä" järjestyksessä.
std::vector<Ev> acidPattern (double seconds, bool useKeys)
{
    const int note[16] = { 36, 48, 36, 39, 36, 51, 48, 36, 43, 36, 46, 48, 36, 39, 41, 36 };
    const bool acc[16] = { 1, 0, 0, 1, 0, 1, 1, 0, 0, 0, 1, 1, 1, 0, 0, 0 };
    const bool sl[16]  = { 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 };
    const double step = 60.0 / 138.0 / 4.0;
    std::vector<Ev> ev;
    for (int st = 0; st * step < seconds - step; ++st)
    {
        const int s = st % 16;
        const double t = st * step;
        if (useKeys && acc[s]) ev.push_back ({ t, 14, true, 1.0f });
        ev.push_back ({ t, note[s], true, 0.6f });
        if (useKeys && sl[s]) ev.push_back ({ t, 12, true, 1.0f }); // slide nuotin JÄLKEEN
        ev.push_back ({ t + step * 0.5, note[s], false, 0.0f });
        if (useKeys && sl[s]) ev.push_back ({ t + step, 12, false, 0.0f }); // loppuu kun seuraava alkaa
        if (useKeys && acc[s]) ev.push_back ({ t + step * 0.5, 14, false, 0.0f });
    }
    std::stable_sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; });
    return ev;
}

AudioBuffer<float> render (HappoProcessor& proc, const std::vector<Ev>& ev, double seconds)
{
    proc.prepareToPlay (SR, BLOCK);
    const int total = (int) (seconds * SR);
    AudioBuffer<float> out (2, total), buf (2, BLOCK);
    for (int pos = 0; pos < total; pos += BLOCK)
    {
        const int len = jmin (BLOCK, total - pos);
        buf.setSize (2, len, false, false, true);
        MidiBuffer midi;
        for (auto& e : ev)
        {
            const int s = (int) std::lround (e.t * SR);
            if (s >= pos && s < pos + len)
                midi.addEvent (e.on ? MidiMessage::noteOn (1, e.note, e.vel) : MidiMessage::noteOff (1, e.note), s - pos);
        }
        proc.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, len);
    }
    return out;
}

float rmsOf (const AudioBuffer<float>& a, int from, int to)
{
    double s = 0;
    for (int i = from; i < to; ++i) s += a.getSample (0, i) * a.getSample (0, i);
    return (float) std::sqrt (s / jmax (1, to - from));
}

void writeWav (const File& f, const AudioBuffer<float>& a)
{
    f.deleteFile();
    WavAudioFormat wav;
    if (auto os = f.createOutputStream())
        if (auto w = std::unique_ptr<AudioFormatWriter> (wav.createWriterFor (os.get(), SR, 2, 24, {}, 0)))
        {
            os.release();
            w->writeFromAudioSampleBuffer (a, 0, a.getNumSamples());
        }
}
} // namespace

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File dir = argc > 1 ? File::getCurrentWorkingDirectory().getChildFile (argv[1]) : File::getCurrentWorkingDirectory();
    dir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const String& what)
    {
        std::printf ("%s %s\n", ok ? "  ok  " : "  FAIL", what.toRawUTF8());
        if (! ok) ++failures;
    };

    const double secs = 7.0;
    const auto pattern = acidPattern (secs, true);

    // --- suotimet
    for (int ft = 0; ft < hp::filterTypeNames().size(); ++ft)
    {
        HappoProcessor proc;
        setParam (proc, hp::id::filterType, (float) ft);
        auto a = render (proc, pattern, secs);
        bool finite = true; float peak = 0;
        for (int i = 0; i < a.getNumSamples(); ++i)
        {
            const float v = a.getSample (0, i);
            finite &= std::isfinite (v);
            peak = jmax (peak, std::abs (v));
        }
        const float rms = rmsOf (a, 0, a.getNumSamples());
        check (finite && peak <= 1.0f && rms > 0.005f,
               hp::filterTypeNames()[ft] + String::formatted (": peak %.2f, rms %.3f", peak, rms));
        writeWav (dir.getChildFile ("suodin_" + String (ft) + ".wav"), a);
    }

    // --- slide pitää gaten auki: askeleen 1 (slide) loppu soi, askeleen 2 (ei slidea) loppu hiljainen
    {
        HappoProcessor proc;
        auto a = render (proc, pattern, 2.0);
        const double step = 60.0 / 138.0 / 4.0;
        const int lat = hp::Engine::latencySamples();
        auto tail = [&] (int st) { const int e = (int) ((st + 1) * step * SR) + lat; return rmsOf (a, e - 600, e - 100); };
        check (tail (1) > 4.0f * tail (2) && tail (1) > 0.01f,
               String::formatted ("slide-gate: askel 1 loppu %.4f vs askel 2 loppu %.4f", tail (1), tail (2)));
    }

    // --- aksentti: sama kuvio ilman lippuja on hiljaisempi
    {
        HappoProcessor p1, p2;
        auto a = render (p1, pattern, 3.0);
        auto b = render (p2, acidPattern (3.0, false), 3.0);
        const float ra = rmsOf (a, 0, a.getNumSamples()), rb = rmsOf (b, 0, b.getNumSamples());
        check (ra > rb * 1.15f, String::formatted ("aksentit nostavat tasoa: %.3f vs %.3f", ra, rb));
    }

    // --- presetit
    {
        HappoProcessor proc;
        for (int i = 0; i < proc.getNumPrograms(); ++i)
        {
            proc.setCurrentProgram (i);
            auto a = render (proc, pattern, 3.0);
            float peak = 0; bool finite = true;
            for (int s = 0; s < a.getNumSamples(); ++s) { finite &= std::isfinite (a.getSample (0, s)); peak = jmax (peak, std::abs (a.getSample (0, s))); }
            const float rms = rmsOf (a, 0, a.getNumSamples());
            check (finite && rms > 0.005f, "preset " + proc.getProgramName (i) + String::formatted (": peak %.2f rms %.3f", peak, rms));
            writeWav (dir.getChildFile ("preset_" + String (i) + ".wav"), a);
        }
    }

    // --- särötyypit, phaser ja multiband: äärellinen, ei liian kova, ei hiljainen
    {
        for (int t = 0; t < hp::distTypeNames().size(); ++t)
            for (float sq : { 0.0f, 1.0f })
            {
                HappoProcessor proc;
                setParam (proc, hp::id::distType, (float) t);
                setParam (proc, hp::id::distMix, 1.0f);
                setParam (proc, hp::id::dist, 1.0f);
                setParam (proc, hp::id::bandFocus, 1.0f);
                setParam (proc, hp::id::phAmount, 1.0f);
                setParam (proc, hp::id::phFeedback, 0.95f);
                setParam (proc, hp::id::mbSquash, sq);
                setParam (proc, hp::id::mbScream, 1.0f);
                auto a = render (proc, pattern, 3.0);
                float peak = 0; bool finite = true;
                for (int s = 0; s < a.getNumSamples(); ++s) { finite &= std::isfinite (a.getSample (0, s)); peak = jmax (peak, std::abs (a.getSample (0, s))); }
                const float rms = rmsOf (a, 0, a.getNumSamples());
                check (finite && rms > 0.01f && peak <= 1.0f,
                       hp::distTypeNames()[t] + String::formatted (" + kaista + phaser + puristus %.0f: peak %.2f rms %.3f", sq, peak, rms));
            }
        HappoProcessor proc;
        auto* c = proc.apvts.getParameter (hp::id::cutoff);
        const float mid = c->convertFrom0to1 (0.5f), west = c->convertFrom0to1 (1.0f / 6.0f);
        check (mid > 450.0f && mid < 650.0f && west > 100.0f && west < 170.0f,
               String::formatted ("cutoff-käyrä: keskellä %.0f Hz, lännessä %.0f Hz", mid, west));
    }

    // --- tilan tallennus ja palautus
    {
        HappoProcessor a, b;
        setParam (a, hp::id::cutoff, 1234.0f);
        setParam (a, hp::id::slideKey, 20.0f);
        MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        const float c = b.apvts.getRawParameterValue (hp::id::cutoff)->load();
        const float k = b.apvts.getRawParameterValue (hp::id::slideKey)->load();
        check (std::abs (c - 1234.0f) < 1.0f && (int) k == 20, String::formatted ("tila: cutoff %.0f slide %d", c, (int) k));
    }

    // --- saturaatio: jokainen malli muuttaa ääntä, taso pysyy lähellä (Määrä ei nosta tasoa), viive ei muutu
    {
        auto one = [&] (int model)
        {
            HappoProcessor proc;
            setParam (proc, hp::id::satModel, (float) model);
            setParam (proc, hp::id::satDrive, 0.6f);
            return render (proc, { { 0.05, 36, true, 0.9f }, { 0.4, 36, false, 0.0f } }, 0.6);
        };
        const auto dry = one (0);
        bool ok = true; String info;
        for (int m = 1; m <= 4; ++m)
        {
            const auto w = one (m);
            const double r0 = dry.getRMSLevel (0, 0, dry.getNumSamples()), r1 = w.getRMSLevel (0, 0, w.getNumSamples());
            double d = 0; for (int i = 0; i < dry.getNumSamples(); ++i) d += std::abs (dry.getSample (0, i) - w.getSample (0, i));
            d /= dry.getNumSamples() * std::max (1e-9, r0);
            const double db = 20 * std::log10 (r1 / r0);
            info << hp::satModelNames()[m] << " " << String (db, 1) << " dB / ero " << String (d, 2) << "  ";
            ok = ok && std::abs (db) < 4.0 && d > (m == 4 ? 0.01 : 0.05);
        }
        HappoProcessor lp; lp.prepareToPlay (SR, 512);
        check (ok && lp.getLatencySamples() == hp::Engine::latencySamples(), "saturaatio: " + info.trim());
    }

    // --- oskillaattorin alkuvaihe: Reunasta/Nollasta = jokainen nuotti alkaa samasta kohdasta, Vapaa = vaihtelee
    {
        auto onset = [&] (int mode, double t0)
        {
            HappoProcessor proc;
            setParam (proc, hp::id::oscStart, (float) mode);
            setParam (proc, hp::id::cutoff, 2000.0f);
            auto a = render (proc, { { t0, 36, true, 0.6f }, { t0 + 0.2, 36, false, 0.0f } }, t0 + 0.1);
            const int s0 = (int) std::lround (t0 * SR);
            std::vector<float> v;
            for (int i = 0; i < 2000; ++i) v.push_back (a.getSample (0, s0 + i));
            return v;
        };
        auto diff = [] (const std::vector<float>& x, const std::vector<float>& y)
        { double d = 0, e = 0; for (size_t i = 0; i < x.size(); ++i) { d += std::abs (x[i] - y[i]); e += std::abs (x[i]); } return (float) (d / std::max (1e-9, e)); };
        const float fr = diff (onset (0, 0.1), onset (0, 0.1137)), ed = diff (onset (1, 0.1), onset (1, 0.1137)), ze = diff (onset (2, 0.1), onset (2, 0.1137));
        check (fr > 0.1f && ed < 0.02f && ze < 0.02f,   // pieni jäännös: suotimen ohjaus päivittyy 16 näytteen rytmissä
               String::formatted ("alkuvaihe: vapaa vaihtelee (%.3f), reunasta (%.5f) ja nollasta (%.5f) aina sama", fr, ed, ze));
    }

    // --- käyttöliittymän kuva (tarkistusta varten)
    {
        HappoProcessor proc;
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File f = dir.getChildFile ("editor.png");
        f.deleteFile();
        if (auto os = f.createOutputStream()) PNGImageFormat().writeImageToStream (img, *os);

        // ◀ ▶ -napit (luontijärjestys: teema, preset, suodin, alkuvaihe, särö, saturaatio); kiertää ympäri
        {
            std::vector<TextButton*> nx, pv;
            for (auto* c : ed->getChildren()) if (auto* b = dynamic_cast<TextButton*> (c))
            {
                if (b->getButtonText() == String::fromUTF8 ("\xe2\x96\xb6")) nx.push_back (b);
                if (b->getButtonText() == String::fromUTF8 ("\xe2\x97\x80")) pv.push_back (b);
            }
            auto idx = [&] (const char* id) { auto* p = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (id)); return p ? p->getIndex() : -1; };
            const int f0 = idx (hp::id::filterType), d0 = idx (hp::id::distType), s0 = idx (hp::id::satModel);
            bool ok = nx.size() == 6 && pv.size() == 6;
            if (ok)
            {
                nx[2]->onClick(); const int f1 = idx (hp::id::filterType);
                pv[2]->onClick(); pv[2]->onClick(); const int f2 = idx (hp::id::filterType);
                nx[4]->onClick(); const int d1 = idx (hp::id::distType);
                pv[5]->onClick(); const int s1 = idx (hp::id::satModel);
                const int nF = (int) hp::filterTypeNames().size();
                ok = f1 == (f0 + 1) % nF && f2 == (f0 - 1 + nF) % nF && d1 == d0 + 1 && s1 != s0;
                check (ok, String::formatted ("edellinen / seuraava: suodin %d -> %d -> %d (%d tyyppiä), saro %d -> %d, saturaatio %d -> %d", f0, f1, f2, nF, d0, d1, s0, s1));
                pv[2]->onClick(); nx[2]->onClick(); nx[2]->onClick();   // takaisin
            }
            else check (false, String::formatted ("edellinen / seuraava -napit: %d / %d", (int) nx.size(), (int) pv.size()));
        }

        // teemat (release-haara): jokainen teema piirtyy; muutama kuva tarkistettavaksi
        if (auto* he = dynamic_cast<HappoEditor*> (ed.get()))
        {
            const int was = hp::ui::theme();
            for (int t = 0; t < hp::ui::numThemes(); ++t)
            {
                hp::ui::setTheme (t); he->applyTheme();
                auto ti = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                File ft = dir.getChildFile ("theme_" + String (hp::ui::themeName (t)).toLowerCase().replace (" ", "") + ".png");
                ft.deleteFile();
                if (auto os = ft.createOutputStream()) PNGImageFormat().writeImageToStream (ti, *os);
            }
            check (hp::ui::numThemes() == 18, "teemat: " + String (hp::ui::numThemes()) + " kpl, kuvat theme_*.png");
            hp::ui::setTheme (was); he->applyTheme();
        }

        // LEDit päällä
        proc.ledSlide.store (true); proc.ledAccent.store (true);
        if (auto* he = dynamic_cast<HappoEditor*> (ed.get())) he->pollNow();
        auto img2 = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File f2 = dir.getChildFile ("editor_ledit.png");
        f2.deleteFile();
        if (auto os = f2.createOutputStream()) PNGImageFormat().writeImageToStream (img2, *os);

        // tooltip
        HappoLook look;
        const String tip = hp::u8 ("RAT = 303:n klassikko. Overdrive = Tube Screamer: basso pysyy puhtaana, keskiä ajetaan. "
                                   "Fuzz Face = Sävy toimii biaksena: alhaalla ääni pätkii.");
        auto tb = look.getTooltipBounds (tip, { 100, 100 }, { 0, 0, 1200, 800 });
        Image ti (Image::ARGB, tb.getWidth(), tb.getHeight(), true);
        { Graphics g (ti); look.drawTooltip (g, tip, tb.getWidth(), tb.getHeight()); }
        File f3 = dir.getChildFile ("tooltip.png");
        f3.deleteFile();
        if (auto os = f3.createOutputStream()) PNGImageFormat().writeImageToStream (ti, *os);
    }

    std::printf (failures == 0 ? "KAIKKI OK\n" : "%d VIRHETTÄ\n", failures);
    return failures == 0 ? 0 : 1;
}
