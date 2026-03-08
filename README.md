# Candy Machine Collapse
### by VoidVendor

> *Pitch/formant mangler in the Black Moth / Tobacco vein.*

---

## Features

| Section | What it does |
|---|---|
| **Pitch Mangle** | Old-sampler granular pitch shift — SEMI, FINE, CRUNCH (nearest-neighbour / rect window), BITS (4–16 bit depth) |
| **Formant** | Resonant bandpass bank that independently colours formant regions; shift +/− 12 semitones |
| **Sugar Rush** | Random pitch-jump modulator — smooth LFO → hard quantised semitone snaps; RATE / DEPTH / CHAOS / HOLD |
| **Voice Steal** | Buffer-freeze glitch; randomly steals and loops a segment of recent audio; optional reverse |
| **Crusty Chorus** | 3-voice lo-fi chorus with stepped LFO and wet bit-crush |
| **Master** | Output gain + global dry/wet |

8 factory presets: Default · Tobacco Haze · Black Moth Swarm · Sugar Crash ·
Void Vendor · Rotten Cotton Candy · Feedback Junkie · Casio Damaged

---

## Build

### Requirements
- CMake 3.22+
- JUCE 7 (clone into the `JUCE/` subfolder)
- A C++17 compiler (MSVC, Clang, or GCC)

### Steps

```bash
git clone https://github.com/juce-framework/JUCE.git JUCE
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The VST3 / AU / Standalone will appear in `build/CandyMachineCollapse_artefacts/`.

---

## FL Studio stop behaviour

When FL Studio's transport is stopped the plugin detects the `isPlaying → false`
transition via the JUCE `AudioPlayHead` API and immediately resets all internal
DSP buffers (pitch-shift grains, voice-steal buffer, chorus delay lines).
This ensures no tail audio bleeds through after stop.

---

## License

GPL-3.0 — see [LICENSE](LICENSE).
JUCE is licensed separately by Raw Material Software.

---

## Open Source

Contributions welcome. VoidVendor.
