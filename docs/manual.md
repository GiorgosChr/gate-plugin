# Gate: manual

Gate and expander with hysteresis, hold and lookahead. See [parameters.md](parameters.md) for all ranges and defaults.

![Gate](screenshot.png)

## Display

The scrolling display shows the input in grey, the output in colour and the gain reduction in red, hanging from the top. Drag the dashed line to set the threshold.

## Controls

- **Threshold** opens the gate. **Hysteresis** lets it stay open until the level has fallen that much further, which stops chattering on decaying notes.
- **Ratio** from 1:1.5 (gentle expansion) to 1:inf (gate). **Range** is the deepest attenuation: 10 to 20 dB sounds natural on drums, 60 dB and more silences completely.
- **Attack**, **Hold**, **Release** shape the opening and closing.
- **Lookahead** opens the gate before the transient, so nothing of it is lost. It adds a fixed 10 ms of latency.
- **Low cut / High cut** filter what the detector hears, 24 dB/oct. On a snare, a low cut at 150 Hz ignores the kick. **Listen SC** plays the detector signal.

## Styles

| Style | For |
|---|---|
| Classic | Neutral starting point |
| Vocal | Softer knee, longer hold and release |
| Drums | Fast detector and attack |
| Guitar | Steady on low tunings, quick release for tight stops |
| Expander | Wide knee and slow movement, for noise under a performance |

## Tips

- For djent stops, start from *Djent stops* and key the gate from the clean DI through the external sidechain: the DI's noise floor is far lower than the amp's.

## The window

| Control | Effect |
|---|---|
| Preset menu, `<` `>` | Factory presets, your own presets, save, show the preset folder |
| Undo, Redo | Parameter changes |
| A / B, Copy | Two complete settings to compare; Copy sends the current one to the other slot |
| Bypass | Click-free, with the delay kept, so the timing never jumps |
| Knobs | Drag, or type into the value; double-click resets |
| Level meters | Left input, right output, with peak hold; click to reset |
| Bottom right corner | Resizes the window; the size is saved with the project |

Hover over a control for an explanation.
