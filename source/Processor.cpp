#include "Processor.h"
#include "Editor.h"
using namespace pc;

namespace
{
/** decayMs keeps the detector up between the cycles of low notes; the scales adapt the shared time controls. */
struct Character { double decayMs, attackScale, holdAdd, releaseScale, kneeAdd; };
constexpr Character characters[] {
    /* Classic */ { 6,  1.0, 0,  1.0, 0 },
    /* Vocal   */ { 12, 1.5, 15, 1.4, 6 },
    /* Drums   */ { 3,  0.5, 0,  0.8, 0 },
    /* Guitar  */ { 15, 1.0, 5,  0.7, 0 },
    /* Expand  */ { 10, 1.5, 0,  1.5, 12 },
};

param::Layout layout()
{
    param::Layout l;
    l.add (param::choice ("style", "Style", { "Classic", "Vocal", "Drums", "Guitar", "Expander" }));
    l.add (param::db ("threshold", "Threshold", -80, 0, -40));
    l.add (param::number ("ratio", "Ratio", param::skewed (1, 100, 4), 10, {}, [] (float v) { return v > 99 ? juce::String ("1:inf") : "1:" + juce::String (v, v < 10 ? 2 : 1); }));
    l.add (param::db ("knee", "Knee", 0, 24, 0));
    l.add (param::db ("range", "Range", 0, 100, 60));
    l.add (param::ms ("attack", "Attack", 0.01f, 100, 5, 0.5f));
    l.add (param::ms ("hold", "Hold", 0, 1000, 80, 20));
    l.add (param::ms ("release", "Release", 5, 2500, 150, 100));
    l.add (param::db ("hysteresis", "Hysteresis", 0, 24, 4));
    l.add (param::toggle ("lookOn", "Lookahead on", false));
    l.add (param::ms ("look", "Lookahead", 0, (float) GateProcessor::lookaheadMs, 3, 1.5f));
    l.add (param::percent ("link", "Stereo link", 0, 100, 100));
    l.add (param::freq ("lowCut", "Sidechain low cut", 20, 20, 4000));
    l.add (param::freq ("highCut", "Sidechain high cut", 20000, 200, 20000));
    l.add (param::toggle ("external", "External sidechain", false));
    l.add (param::toggle ("listen", "Listen to sidechain", false));
    l.add (param::db ("output", "Output", -24, 24, 0));
    l.add (param::percent ("mix", "Mix", 0, 100, 100));
    return l;
}

std::vector<Preset> presets()
{
    return {
        { "Kick, tight",       { { "style", 2 }, { "threshold", -28 }, { "attack", 0.2f }, { "hold", 40 }, { "release", 90 }, { "highCut", 400 }, { "lookOn", 1 } } },
        { "Snare, no bleed",   { { "style", 2 }, { "threshold", -24 }, { "attack", 0.1f }, { "hold", 60 }, { "release", 130 }, { "lowCut", 150 }, { "highCut", 6000 }, { "lookOn", 1 } } },
        { "Toms, natural",     { { "style", 2 }, { "threshold", -30 }, { "ratio", 4 }, { "range", 24 }, { "hold", 120 }, { "release", 350 }, { "highCut", 900 } } },
        { "High-gain guitar",  { { "style", 3 }, { "threshold", -46 }, { "ratio", 100 }, { "range", 90 }, { "attack", 0.3f }, { "hold", 12 }, { "release", 35 }, { "hysteresis", 6 } } },
        { "Djent stops",       { { "style", 3 }, { "threshold", -38 }, { "ratio", 100 }, { "range", 100 }, { "attack", 0.1f }, { "hold", 4 }, { "release", 12 }, { "hysteresis", 3 }, { "lowCut", 70 }, { "lookOn", 1 } } },
        { "Vocal clean-up",    { { "style", 1 }, { "threshold", -44 }, { "ratio", 2.5f }, { "range", 18 }, { "attack", 2 }, { "hold", 80 }, { "release", 220 }, { "lowCut", 100 } } },
        { "Gentle expander",   { { "style", 4 }, { "threshold", -34 }, { "ratio", 1.6f }, { "range", 12 }, { "attack", 5 }, { "release", 250 } } },
    };
}
}

GateProcessor::GateProcessor()
    : PluginBase ({ "Gate", 0xff7ee081, true, presets() }, layout()),
      style (ref ("style")), threshold (ref ("threshold")), ratio (ref ("ratio")), knee (ref ("knee")), range (ref ("range")), attack (ref ("attack")),
      hold (ref ("hold")), release (ref ("release")), hysteresis (ref ("hysteresis")), lookOn (ref ("lookOn")), look (ref ("look")), link (ref ("link")),
      lowCut (ref ("lowCut")), highCut (ref ("highCut")), external (ref ("external")), listen (ref ("listen")), output (ref ("output")), mix (ref ("mix")) {}

DynamicsSettings GateProcessor::settings() const
{
    const auto& c = characters[style.index()];
    DynamicsSettings s;
    s.curve = { DynamicsMode::expand, threshold, ratio >= 99.5f ? 1.0e6 : ratio, knee + c.kneeAdd, range };
    s.attackMs = attack * c.attackScale;
    s.releaseMs = release * c.releaseScale;
    s.holdMs = hold + c.holdAdd;
    s.decayMs = c.decayMs;
    s.hysteresisDb = hysteresis;
    s.link = link * 0.01;
    return s;
}

void GateProcessor::prepare (double sr, int)
{
    rate = sr;
    dynamics.prepare (sr);
    key.setSize (2, chunk);
    keyFilter.prepare (sr);
    for (auto* set : { &delay, &keyDelay }) for (auto& d : *set) d.prepare (maxLatency());
    gain.prepare (sr); wet.prepare (sr);
    gain.snap (dbToGain (output)); wet.snap (mix * 0.01);
}

void GateProcessor::clear()
{
    dynamics.reset(); keyFilter.reset();
    for (auto* set : { &delay, &keyDelay }) for (auto& d : *set) d.clear();
}

void GateProcessor::render (juce::AudioBuffer<double>& audio, const juce::AudioBuffer<double>* side)
{
    const auto n = audio.getNumSamples(), channels = audio.getNumChannels();
    juce::AudioBuffer<double> k (key.getArrayOfWritePointers(), channels, n);
    const auto& source = external.on() && side != nullptr ? *side : audio;
    for (int ch = 0; ch < channels; ++ch) k.copyFrom (ch, 0, source, ch, 0, n);
    EqBand cut;
    cut.on = lowCut > 20.5f;
    cut.spec = { FilterType::lowCut, lowCut, 0, 0.70710678, 4 };
    keyFilter.set (0, cut);
    cut.on = highCut < 19900.0f;
    cut.spec = { FilterType::highCut, highCut, 0, 0.70710678, 4 };
    keyFilter.set (1, cut);
    keyFilter.finishSetup();
    keyFilter.process (k, nullptr);

    if (lookOn.on())
    {
        const auto fixed = latency(), wait = std::max (0, fixed - (int) std::lround (look * 0.001 * rate));
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < n; ++i)
            {
                audio.setSample (ch, i, delay[(size_t) ch].process (audio.getSample (ch, i), fixed));
                k.setSample (ch, i, keyDelay[(size_t) ch].process (k.getSample (ch, i), wait));
            }
    }
    if (listen.on()) { for (int ch = 0; ch < channels; ++ch) audio.copyFrom (ch, 0, k, ch, 0, n); return; }

    dynamics.set (settings());
    gain.set (dbToGain (output));
    wet.set (mix * 0.01);
    for (int i = 0; i < n; ++i)
    {
        double d[2] {}, db[2] {}, in = 0, out = 0;
        for (int ch = 0; ch < channels; ++ch) d[ch] = k.getSample (ch, i);
        dynamics.tick (d, channels, db);
        const auto g = gain.next(), w = wet.next();
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto x = audio.getSample (ch, i), y = x * (1.0 + w * (dbToGain (db[ch]) * g - 1.0));
            audio.setSample (ch, i, y);
            in = std::max (in, std::abs (x)); out = std::max (out, std::abs (y));
        }
        scopeTick (in, out, std::min (db[0], channels > 1 ? db[1] : 0.0));
    }
}

juce::AudioProcessorEditor* GateProcessor::createEditor() { return new GateEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GateProcessor(); }
