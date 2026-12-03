# Changelog

All notable changes to the PolyAnalog firmware are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.1] — 2026-12-03

Compared to **1.0.0** (2026-04-08).

### Added

- **Global octave** offset (−2 … +2 semitones steps via octaves): new DSP parameter `GlobalOctave`, editable with Shift on the corresponding mux “int” parameter, shown on the OLED, and exposed as **MIDI CC 34**.
- **Output limiter** on the master bus (replaces the previous global soft-clipper on the dry output).
- Reference pages under `docs/`: `knob-mapping.html` and `midi-mapping.html` (tables aligned with the README).

### Changed

- **Audio buffer size** set to **64 samples** (lower latency than 1.0.0’s default; block size was tuned several times during this release cycle).
- **Filter resonance**: new Q mapping and lower effective maximum resonance for a cleaner signal-to-noise ratio.
- **Dynamics**: removed master `SoftClip` on the high-pass output; voice mix level adjusted (`×0.65` on the poly sum) plus the new limiter.
- **CPU / filter**: low-pass biquad coefficients are recomputed every **4** audio frames instead of every sample.
- **MIDI control**: incoming **Control Change** messages (CC ≠ 0) lock all panel knobs (soft takeover), so hardware and CC values stay in sync after automation.
- **Dependencies**: `libDaisy` bumped to **8.0.0**; `DaisyYMNK` submodule updated (includes ADC scaling so pots reach their full range).

### Fixed

- **Preset numbering on the display**: presets are shown as **1–16** instead of 0–15 (load screen, save screen, and main preset line).
- **Program Change**: avoids reloading when the same preset is selected twice (tracks first load with `noPresetLoadedYet`).
- **Typo**: `PolySynth::preprare()` renamed to `prepare()`.
- **Repository / submodules**: corrected project URL; submodule remotes use **HTTPS**.

### Documentation

- README: knob index table (KNB0–KNB18), mux vs direct ADC wiring, and MIDI CC mapping (including `GlobalOctave`).

### Notes for upgraders

- Presets remain **16 slots** and Program Change behaviour is unchanged apart from the duplicate-reload fix; saved data format is compatible with 1.0.0.
- MIDI is still on **channel 5** (0-based channel index 4 in code).
- If you relied on the old global soft-clipping colour, expect a slightly different output level—use volume/resonance or external gain if needed.

---

## [1.0.0] — 2026-04-08

Initial public release: 4-voice polyphonic analog-style synth, 16 presets, OLED UI, mux + ADC knobs, MIDI CC map, and knob soft takeover after preset load.