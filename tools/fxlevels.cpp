// Tasomittaus: acid-kuvio eri särötyypeillä, phaserilla ja multibandilla (ei JUCEa).
//   g++ -O2 -std=c++17 -Ilib/kirjasto/include tools/fxlevels.cpp -o fxlevels && ./fxlevels [wav-kansio]
#include "../Source/Engine.h"  // käännä: -Ilib/kirjasto/include
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
using namespace hp;

static void wav(const std::string& path, const std::vector<float>& x, int sr)
{
    FILE* f = std::fopen(path.c_str(), "wb"); if (!f) return;
    auto u32 = [f](uint32_t v){ std::fwrite(&v,4,1,f); }; auto u16 = [f](uint16_t v){ std::fwrite(&v,2,1,f); };
    std::fwrite("RIFF",1,4,f); u32(36 + (uint32_t)x.size()*2); std::fwrite("WAVEfmt ",1,8,f);
    u32(16); u16(1); u16(1); u32(sr); u32(sr*2); u16(2); u16(16); std::fwrite("data",1,4,f); u32((uint32_t)x.size()*2);
    for (float v : x) { int16_t s = (int16_t)std::lround(std::clamp(v,-1.f,1.f)*32767); std::fwrite(&s,2,1,f); }
    std::fclose(f);
}

static std::vector<float> run(Params p, double secs, bool allAccent = false)
{
    const int note[16] = { 36, 48, 36, 39, 36, 51, 48, 36, 43, 36, 46, 48, 36, 39, 41, 36 };
    const bool acc[16] = { 1, 0, 0, 1, 0, 1, 1, 0, 0, 0, 1, 1, 1, 0, 0, 0 };
    const double sr = 48000, step = 60.0 / 138.0 / 4.0;
    Engine e; e.setParams(p); e.prepare(sr);
    const int total = (int)(secs * sr); std::vector<float> L(total), R(total);
    int pos = 0, st = 0; double ppq = 0;
    while (pos < total)
    {
        const int s = st % 16;
        const int on = (int)(st * step * sr), off = (int)((st + 0.5) * step * sr), nxt = (int)((st + 1) * step * sr);
        auto renderTo = [&](int t){ t = std::min(t,total); while (pos < t) { int n = std::min(64, t-pos); e.setTransport(138, ppq, true); e.render(&L[pos], &R[pos], n); ppq += n/sr*138/60; pos += n; } };
        renderTo(on);
        e.noteOn(note[s], (allAccent || acc[s]) ? 1.0f : 0.6f);
        renderTo(off); e.noteOff(note[s]); renderTo(nxt); ++st;
    }
    return L;
}
static void stats(const char* name, const std::vector<float>& x)
{
    double r = 0; float pk = 0; for (float v : x) { r += v*v; pk = std::max(pk, std::abs(v)); }
    // voimakkuuden vaihtelu: 50 ms:n ikkunoiden rms-tasojen keskihajonta (dB)
    std::vector<double> w; const int W = 2400;
    for (size_t i = 0; i + W <= x.size(); i += W) { double e = 0; for (int j = 0; j < W; ++j) e += x[i+j]*x[i+j]; e = 10*std::log10(e/W+1e-20); if (e > -60) w.push_back(e); }
    double m = 0, v = 0; for (double e : w) m += e; m /= std::max<size_t>(1, w.size()); for (double e : w) v += (e-m)*(e-m); v = std::sqrt(v/std::max<size_t>(1, w.size()));
    std::printf("%-34s rms %6.1f dB  huippu %6.1f dB  vaihtelu %4.1f dB\n", name, 10*std::log10(r/x.size()+1e-20), 20*std::log10(pk+1e-9), v);
}
int main(int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "";
    Params base; base.reso = 0.85f; base.envMod = 0.6f; base.cutoff = 300; base.accentVel = 100;
    auto go = [&](const char* name, std::function<void(Params&)> f, bool allAcc = false) {
        Params p = base; f(p); auto x = run(p, 7.0, allAcc); stats(name, x);
        if (!dir.empty()) wav(dir + "/" + name + ".wav", x, 48000); };
    go("00_kuiva", [](Params&){});
    const char* dn[] = {"RAT","OD","Fuzz","Taittaja","Murska"};
    for (int t = 0; t < 5; ++t) for (float d : {0.3f, 0.7f, 1.0f}) {
        char n[64]; std::snprintf(n, 64, "1_%s_%02d", dn[t], (int)(d*100));
        go(n, [t,d](Params& p){ p.distType = t; p.dist = d; p.tone = 0.5f; p.distMix = 1; }); }
    go("2_RAT70_fokus100_600", [](Params& p){ p.dist=0.7f; p.distMix=1; p.tone=.5f; p.bandFocus=1; p.bandFreq=600; });
    go("2_RAT70_fokus50_600", [](Params& p){ p.dist=0.7f; p.distMix=1; p.tone=.5f; p.bandFocus=.5f; p.bandFreq=600; });
    go("3_eq_+6_+6_+6", [](Params& p){ p.eqLow=6; p.eqMid=6; p.eqHigh=6; });
    go("4_phaser_1tahti_fb06", [](Params& p){ p.phAmount=1; p.phRate=2; p.phFeedback=0.6f; p.dist=.6f; p.distMix=1; });
    for (float sq : {0.2f, 0.5f, 0.8f, 1.0f}) for (float sc : {-1.f, 0.f, 1.f}) {
        char n[64]; std::snprintf(n, 64, "5_mb_%02d_%+d", (int)(sq*100), (int)sc);
        go(n, [sq,sc](Params& p){ p.dist=.6f; p.distMix=1; p.tone=.5f; p.mbSquash=sq; p.mbScream=sc; }); }
    // käyttäjän asetukset (kuvakaappaus): Katkarapu LP, kaikki aksentoitu
    go("6_kayttaja_katkarapu", [](Params& p){ p.filterType=fKatkarapuLP; p.cutoff=1020; p.reso=.89f; p.envMod=.32f; p.decay=.146f;
        p.accent=.53f; p.keyTrack=1; p.wave=.57f; p.sub=.41f; p.tune=4.92f; p.ampDecay=.759f; p.dist=1; p.tone=1; p.distMix=.79f; }, true);
}
