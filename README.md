# Bleep Cellar

The pure, deliberately simple sound of early-90s bleep-and-bass: sine, square and pulse bleeps on top, and a sine sub so deep it's felt more than heard. Two parts in one instrument, split at a key.

- **Bleeps (the split key and above):** sine, square or pulse (with width), 8 voices. Each bleep starts with a tiny upward pitch **blip** that falls onto the note, plus a very short **click** on the front edge. Plain exponential **decay**, an octave switch, and **detune** that adds a second oscillator spread left and right.
- **Sub (below the split):** a pure sine with its own level, decay (turn fully up to hold) and octave. **Push** is a soft clip "speaker push" that makes the sub read on small speakers. **Mono Sub** (on by default) plays one note at a time: a new note cuts the last, releasing it returns to the note still held, and the phase never resets, so note changes don't click. Off gives 4 sub voices. The sub is always dead centre.
- **Test tone:** notes hold while the key is down and dive slowly downwards (depth up to 3 octaves, 0.1 to 20 s), for the warning tones and intro drones of the era. It applies to both parts.
- No filter, on purpose: the sound is in the purity. Pitch bend, an on-screen keyboard coloured either side of the split, a scope, 16 factory presets, user presets and four UI themes (Cellar, Test Card, Phosphor, White Label).

Not to be confused with Vac Lead (hoover lead), Siren Box (siren and zap FX) or Low Orbit (one boom voice with click and drive). Pairs with kaleido-arp, CC Painter and Pirate Signal.

See `docs/DESIGN.md` for how it works.

![Cellar theme](docs/screenshots/theme-cellar.png)

## Build

CI (`.github/workflows/build.yml`) builds universal macOS (11+) VST3 + AU + standalone and Windows x64 VST3 + standalone. It runs the engine tests and makes a `.pkg` and a `Setup.exe`, and on a `v*` tag or a push to main publishes both to a GitHub Release.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release            # fetches JUCE 8.0.4
# or: cmake -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
ctest --test-dir build                                # engine tests
```

No AVX2 or other `-march` flags are used: the DSP is scalar C++. Windows builds use the static runtime.

Layout: `Source/engine` is plain C++ with no JUCE (voices, split and note handling, sub push, presets), with tests in `tests/`. `Source/plugin` is the JUCE wrapper, the editor and the themes. `tools/Snapshot.cpp` (`-DBLEEPCELLAR_BUILD_SNAPSHOT=ON`) renders the screenshots and smoke-tests the processor and the built VST3.

Plugin codes: manufacturer `Blpc`, plugin `Blc1`. User presets are `.bcpreset` files in `~/Library/Application Support/Bleep Cellar/Presets` (macOS) or `%APPDATA%\Bleep Cellar\Presets` (Windows). The session saves every parameter, the theme and the UI size.
