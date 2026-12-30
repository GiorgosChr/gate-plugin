# Gate: DSP reference

Shared building blocks (filters, detector, oversampler, crossovers, linear-phase convolution) live in [plugin-core](https://github.com/GiorgosChr/plugin-core/blob/main/docs/dsp.md); this page covers how the Gate uses them. Measurements are in [test-results.md](test-results.md).

## Detector

Peak detection with a fall time per style (3 to 15 ms). The fall bridges the zero crossings of low notes, so a drop-tuned guitar does not open and close the gate in every cycle.

## Curve and state

Downward expansion with a soft knee (the compressor curve of Giannoulis, Massberg and Reiss, mirrored) and limited range. The gate has a state: once open, its threshold is lowered by the hysteresis until the level falls below it.

Opening uses the attack time, closing waits for the hold and then uses the release. All smoothing is in decibels, so the closing sounds even down to the full range.

## Lookahead

With lookahead on, the audio is delayed by 10 ms and the detector by 10 ms minus the knob's value.

## Shared conventions

- Processing is 64 bit, in blocks of at most 64 samples cut on a grid that starts with the stream. Results therefore do not depend on the host's buffer size.
- Parameter changes are smoothed; nothing allocates, locks or waits on the audio thread.
- Bypass crossfades to a dry signal with the same latency.
- Input that is not a finite number is replaced by silence.
