# Bleep Cellar: design notes

## Signal path
```
MIDI ─┬─ note >= Split ─> 8 bleep voices ─> Bleep Level ─┐
      │                                                  ├─> Output
      └─ note <  Split ─> sub voice(s) ─> Sub Level ─> Push ─┘ (centred)
```

## Bleep voice (`Voice.h`, `BleepVoice`)
- Oscillator phase resets on every note so each bleep starts identically (the hardware-sequenced feel).
- Sine is a plain `sin`; square and pulse are PolyBLEP pulses with DC removed, gain-matched to the sine.
- Pitch = note + 12·octave + blip + dive + bend. The blip is `amount · exp(-3t / time)` semitones, so it lands on the note within the Blip Time.
- Click: a 3 kHz sine burst with a 2.5 ms decay.
- Envelope: instant attack, exponential decay (−40 dB over Bleep Decay), 12 ms release. A voice frees itself once it is silent, even while held.
- Detune adds a second oscillator ±half the cents; the pair is cross-panned (up to 60 % at 25 ct), so zero detune is exactly mono.

## Sub voice (`SubVoice`)
- Sine with a 3 ms attack, exponential decay (Sub Decay; the top of the range holds), 40 ms release.
- Mono Sub: last-note priority stack. A new note restarts the envelope from its current level without resetting phase; releasing the top note retargets to the note still held without a retrigger. Poly: 4 voices, oldest stolen.
- Push: `(1−p)·x + p·tanh(g·x)/tanh(g)` with `g = 1 + 8p`, after the sub level, so a unit sine stays near unit peak while gaining odd harmonics.

## Test tone
Both parts ignore their decay while the key is down and dive by `depth · (1 − (1 − x)²)`, `x = t / Dive Time`: fast at first, easing into the bottom. Release is 60 ms on bleeps.

## Notes
- Note-offs release matching notes in both parts, so moving the split while a key is down can't leave a note hanging.
- Level, push, output and bend are smoothed per sample (8 ms), so the output is identical at any block size (tested).

## Tests (`tests/EngineTests.cpp`)
Pitch accuracy of both parts and octaves, the split, release after the split moves, blip start and landing, click only on the onset, decay, wave brightness order, push adding harmonics while bounding the peak, mono sub cut / return / no click, poly sub stealing, sub hold, test-tone hold and dive, detune width, bend, bleep voice stealing, block-size independence, every preset at 44.1 to 192 kHz, and CPU (about 70x real time with all 12 voices on one core).
