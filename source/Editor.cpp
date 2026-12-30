#include "Editor.h"
using namespace pc;

GateEditor::GateEditor (GateProcessor& p)
    : EditorBase (p, 1000, 640, 860, 540),
      history (p, "threshold", -80.0f, 60.0f), transfer (p, [&p] (double l) { return p.settings().curve (l); }), style (p, "style"),
      threshold (p, "threshold", "Threshold"), ratio (p, "ratio", "Ratio"), range (p, "range", "Range"), attack (p, "attack", "Attack"), hold (p, "hold", "Hold"), release (p, "release", "Release"),
      knee (p, "knee", "Knee"), hysteresis (p, "hysteresis", "Hysteresis"), look (p, "look", "Lookahead"), link (p, "link", "Stereo link"),
      lowCut (p, "lowCut", "SC low cut"), highCut (p, "highCut", "SC high cut"), mix (p, "mix", "Mix"), output (p, "output", "Output"),
      lookOn (p, "lookOn", "Lookahead"), external (p, "external", "External SC"), listen (p, "listen", "Listen SC")
{
    for (auto* c : std::initializer_list<juce::Component*> { &history, &transfer, &style, &threshold, &ratio, &range, &attack, &hold, &release, &knee, &hysteresis, &look, &link, &lowCut, &highCut, &mix, &output, &lookOn, &external, &listen })
        addAndMakeVisible (c);
    history.setTooltip ("Input (grey), output (green) and gain reduction (red). Drag the dashed line to set the threshold.");
    hysteresis.slider.setTooltip ("Once open, the gate closes only when the level falls this far below the threshold");
    lookOn.setTooltip ("Opens the gate before the transient arrives. Adds 10 ms of latency.");
    open();
}

void GateEditor::refresh()
{
    look.setEnabled (lookOn.getToggleState());
    history.refresh();
    transfer.refresh();
}

void GateEditor::layoutBody (juce::Rectangle<int> r)
{
    auto lower = r.removeFromBottom (100);
    r.removeFromBottom (6);
    auto upper = r.removeFromBottom (118);
    r.removeFromBottom (8);
    style.setBounds (r.removeFromBottom (28));
    r.removeFromBottom (8);
    transfer.setBounds (r.removeFromRight (std::min (r.getHeight(), r.getWidth() / 3)));
    r.removeFromRight (8);
    history.setBounds (r);
    layoutRow (upper, { &threshold, &ratio, &range, &attack, &hold, &release });
    auto toggles = lower.removeFromRight (120);
    lower.removeFromRight (10);
    layoutRow (lower, { &knee, &hysteresis, &look, &link, &lowCut, &highCut, &mix, &output });
    for (auto* c : std::initializer_list<juce::Component*> { &lookOn, &external, &listen }) c->setBounds (toggles.removeFromTop (32).reduced (0, 2));
}
