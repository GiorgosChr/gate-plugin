#pragma once
#include <plugin_core/plugin_core.h>

class GateProcessor : public pc::PluginBase
{
public:
    static constexpr double lookaheadMs = 10.0;

    GateProcessor();
    void prepare (double, int) override;
    void clear() override;
    void render (juce::AudioBuffer<double>&, const juce::AudioBuffer<double>*) override;
    int latency() const override { return lookOn.on() ? (int) std::lround (lookaheadMs * 0.001 * rate) : 0; }
    int maxLatency() const override { return (int) (lookaheadMs * 0.001 * rate) + 2; }
    juce::AudioProcessorEditor* createEditor() override;
    pc::DynamicsSettings settings() const;

private:
    pc::ParamRef style, threshold, ratio, knee, range, attack, hold, release, hysteresis, lookOn, look, link, lowCut, highCut, external, listen, output, mix;
    double rate = 48000;
    pc::Dynamics dynamics;
    pc::EqEngine<2> keyFilter;
    std::array<pc::Delay, 2> delay, keyDelay;
    juce::AudioBuffer<double> key;
    pc::Ramp gain, wet;
};
