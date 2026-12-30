#include "TestKit.h"
#include "Processor.h"
using namespace pc;

std::unique_ptr<PluginBase> createPlugin() { return std::make_unique<GateProcessor>(); }
std::vector<tk::Settings> transparentSettings() { return { { { "threshold", -80.f } }, { { "threshold", -80.f }, { "lookOn", 1.f } } }; }

static sig::Stereo drums (double sr, double seconds, double noiseDb)
{
    auto s = sig::mix (sr, seconds, 0.0);
    const auto bleed = sig::pink (dbToGain (noiseDb), s.size());
    for (int i = 0; i < s.size(); ++i)
    {
        const auto t = std::fmod (i / sr, 0.5);
        const auto hit = 0.8 * std::exp (-t * 14) * std::sin (2 * pi * (52 * t + 4 * (1 - std::exp (-t * 30))));
        s.l[(size_t) i] = s.r[(size_t) i] = hit + bleed[(size_t) i];
    }
    return s;
}
sig::Stereo showcaseSignal (double sr, double s) { return drums (sr, s, -26); }
void showcase (PluginBase& p) { tk::set (p, { { "style", 2.f }, { "threshold", -26.f }, { "ratio", 10.f }, { "range", 60.f }, { "attack", 0.3f }, { "hold", 30.f }, { "release", 90.f }, { "lookOn", 1.f } }); }

static double steady (GateProcessor& p, double levelDb, double f, double sr)
{
    const auto n = (int) (sr * 3);
    const auto out = tk::render (p, tk::both (sig::sine (f, dbToGain (levelDb), sr, n)), sr).out;
    return gainToDb (std::abs (sig::tone (out.l, f, sr, (int) (sr * 2.5), (int) (sr * 0.4))) / dbToGain (levelDb));
}

TEST ("Static curve against theory")
{
    for (auto ratio : { 2.f, 4.f })
        for (auto level : { -60.0, -50.0, -44.0, -35.0, -10.0 })
        {
            GateProcessor p;
            tk::set (p, { { "threshold", -40.f }, { "ratio", ratio }, { "range", 50.f }, { "hysteresis", 0.f }, { "attack", 0.1f }, { "release", 50.f } });
            // Below threshold the attack ripples with the detector's fall between crests, hence the tolerance.
            tk::near ("1:" + juce::String (ratio, 0) + ", input " + juce::String (level, 0) + " dBFS: gain", steady (p, level, 1000, 48000), p.settings().curve (level), 0.6, "dB");
        }
    GateProcessor p;
    tk::set (p, { { "threshold", -30.f }, { "ratio", 100.f }, { "range", 45.f } });
    tk::near ("Closed gate rests on the range setting", steady (p, -50, 1000, 48000), -45, 0.05, "dB");
}

TEST ("Low notes do not chatter")
{
    // steady tones just above threshold must stay open: any gain ripple is chatter
    for (auto f : { 30.0, 41.2, 82.4, 250.0, 4000.0 })
    {
        GateProcessor p;
        tk::set (p, { { "threshold", -20.f }, { "ratio", 100.f }, { "hold", 20.f }, { "attack", 0.1f }, { "release", 10.f } });
        const auto x = sig::sine (f, dbToGain (-18), 48000, 96000);
        const auto out = tk::render (p, tk::both (x), 48000).out;
        double worst = 0;
        for (size_t i = 48000; i < x.size(); ++i) worst = std::max (worst, std::abs (x[i] - out.l[i]));
        tk::below (juce::String (f, 0) + " Hz, 2 dB above threshold: deviation from the input", gainToDb (worst / dbToGain (-18)), -60, "dB");
    }
}

TEST ("Hysteresis")
{
    // the level sinks from -10 to -60 dBFS in 5 s; note where the gate closes
    for (auto h : { 0.f, 6.f, 12.f })
    {
        GateProcessor p;
        tk::set (p, { { "threshold", -30.f }, { "ratio", 100.f }, { "hysteresis", h }, { "hold", 0.f }, { "release", 5.f } });
        const auto n = 48000 * 5;
        sig::Mono x ((size_t) n);
        for (int i = 0; i < n; ++i) x[(size_t) i] = dbToGain (-10 - 50.0 * i / n) * (i % 2 ? 1 : -1);
        const auto out = tk::render (p, tk::both (x), 48000).out.l;
        int i = 48000; while (i < n && std::abs (out[(size_t) i] / x[(size_t) i]) > 0.5) ++i;
        tk::near ("Hysteresis " + juce::String (h, 0) + " dB: level at which the gate closes", -10 - 50.0 * i / n, -30 - h, 0.6, "dBFS");
    }
}

TEST ("Timing: attack, hold, release")
{
    GateProcessor p;
    tk::set (p, { { "threshold", -30.f }, { "ratio", 100.f }, { "range", 40.f }, { "attack", 5.f }, { "hold", 100.f }, { "release", 50.f }, { "hysteresis", 0.f } });
    const auto n = 96000, on = 24000, off = 48000;
    sig::Mono x ((size_t) n);
    for (int i = 0; i < n; ++i) x[(size_t) i] = i >= on && i < off ? 0.5 : 0.001;
    const auto out = tk::render (p, tk::both (x), 48000).out.l;
    auto db = [&] (int i) { return gainToDb (out[(size_t) i] / x[(size_t) i]); };
    int a = on; while (db (a) < -40 * 0.368) ++a;
    tk::near ("Attack 5 ms: gain has covered 63 %", (a - on) / 48.0, 5, 0.2, "ms");
    int h = off; while (db (h) > -0.5) ++h;
    tk::near ("Hold 100 ms, plus the detector's fall time", (h - off) / 48.0, 100, 22, "ms");
    int r = h; while (db (r) > -40 * 0.632) ++r;
    tk::near ("Release 50 ms: gain has covered 63 %", (r - h) / 48.0, 50, 3, "ms");
}

TEST ("Drum loop with bleed")
{
    for (auto look : { 0.f, 1.f })
    {
        GateProcessor p;
        showcase (p);
        tk::set (p, { { "lookOn", look } });
        const auto in = drums (48000, 4, -40);
        const auto out = tk::render (p, in, 48000).out;
        const auto lat = p.getLatencySamples();
        double hitIn = 0, hitOut = 0, gapIn = 0, gapOut = 0;
        for (int i = 48000; i + lat < in.size(); ++i)
        {
            const auto t = std::fmod (i / 48000.0, 0.5);
            const auto a = in.l[(size_t) i] * in.l[(size_t) i], b = out.l[(size_t) (i + lat)] * out.l[(size_t) (i + lat)];
            if (t < 0.03) { hitIn += a; hitOut += b; }
            if (t > 0.42 && t < 0.48) { gapIn += a; gapOut += b; }
        }
        const juce::String tag = look > 0 ? "With lookahead: " : "Without lookahead: ";
        tk::near (tag + "energy of the first 30 ms of each hit", 10 * std::log10 (hitOut / hitIn), 0, look > 0 ? 0.05 : 0.3, "dB");
        tk::below (tag + "bleed between hits", 10 * std::log10 (gapOut / gapIn), -30, "dB");
    }
}

TEST ("Sidechain filter and external key")
{
    // hum at 50 Hz is loud, the wanted 2 kHz tone absent: the low cut must keep the gate shut
    const auto hum = tk::both (sig::sine (50, 0.3, 48000, 96000));
    for (auto cut : { 20.f, 500.f })
    {
        GateProcessor p;
        tk::set (p, { { "threshold", -30.f }, { "ratio", 100.f }, { "lowCut", cut } });
        const auto g = gainToDb (sig::rms (tk::render (p, hum, 48000).out.l, 48000) / sig::rms (hum.l, 48000));
        if (cut > 100) tk::below ("Low cut 500 Hz: 50 Hz hum stays gated", g, -55, "dB"); else tk::near ("No filter: hum opens the gate", g, 0, 0.05, "dB");
    }
    GateProcessor p;
    tk::set (p, { { "threshold", -30.f }, { "ratio", 100.f }, { "external", 1.f } });
    const auto silent = tk::both (sig::Mono (96000, 0.0));
    tk::below ("Silent external key closes the gate", gainToDb (sig::rms (tk::render (p, hum, 48000, { 512 }, &silent).out.l, 48000) / sig::rms (hum.l, 48000)), -55, "dB");
}
