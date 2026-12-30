#pragma once
#include "Processor.h"

class GateEditor : public pc::EditorBase
{
public:
    explicit GateEditor (GateProcessor&);

private:
    void layoutBody (juce::Rectangle<int>) override;
    void refresh() override;

    pc::HistoryView history;
    pc::TransferView transfer;
    pc::Segments style;
    pc::Knob threshold, ratio, range, attack, hold, release, knee, hysteresis, look, link, lowCut, highCut, mix, output;
    pc::Toggle lookOn, external, listen;
};
