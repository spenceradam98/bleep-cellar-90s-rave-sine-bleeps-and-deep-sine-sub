// Bleep Cellar engine: plain C++, no JUCE. Two parts split at a key: polyphonic bleeps above
// the split, a sine sub below it (mono with last-note priority, or 4-voice poly), the sub's
// own soft-clip "speaker push", and a test-tone mode with a slow pitch dive.
#pragma once

#include "Params.h"
#include "Voice.h"

#include <array>
#include <atomic>

namespace bc
{
struct MidiEvent
{
    enum Type { NoteOn, NoteOff, Bend, AllOff };
    int offset = 0;        // sample position inside the block
    Type type = NoteOn;
    int note = 0;
    float value = 0;       // velocity 0..1, bend -1..1
};

constexpr int kBleepVoices = 8;
constexpr int kSubVoices = 4;
constexpr int kScopeSize = 2048;

class Engine
{
public:
    Engine();
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setParam (int index, float value) { if (index >= 0 && index < NumParams) values[(size_t) index] = value; }
    float param (int index) const { return values[(size_t) index]; }

    // Renders n stereo samples. Events must be sorted by offset. outR may be null (mono sum).
    void process (float* outL, float* outR, int n, const MidiEvent* events, int numEvents);

    // ---- read by the UI and tests
    int activeBleeps() const { return uiBleeps.load(); }
    int activeSubs() const { return uiSubs.load(); }
    int lastNote() const { return uiNote.load(); }
    bool lastNoteWasSub() const { return uiLastSub.load(); }
    int splitKey() const { return (int) values[SplitKey]; }
    void copyScope (float* dest, int count) const;   // newest `count` samples (mono sum)

    // ---- tests
    double subPitch (int voice = 0) const { return subs[(size_t) voice].currentPitch (vs); }
    double bleepPitch (int voice) const { return bleeps[(size_t) voice].currentPitch (vs); }
    bool subActive (int voice) const { return subs[(size_t) voice].active; }

private:
    void handle (const MidiEvent&);
    void settingsFromParams();
    void subNoteOn (int note, float vel);
    void subNoteOff (int note);
    double subPitchFor (int note) const { return note + 12.0 * values[SubOct]; }

    double fs = 48000.0;
    std::array<float, NumParams> values {};
    VoiceSettings vs;
    std::array<BleepVoice, kBleepVoices> bleeps;
    std::array<SubVoice, kSubVoices> subs;
    long long order = 0;

    // mono sub note stack (last-note priority)
    std::array<int, 16> held {};
    int numHeld = 0;
    bool lastMono = true;

    float bleepSm = 0.5f, subSm = 1, outSm = 1, pushSm = 0.2f, bendSm = 0, bendTarget = 0, smCoef = 0;

    std::array<float, kScopeSize> scope {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<int> uiBleeps { 0 }, uiSubs { 0 }, uiNote { -1 };
    std::atomic<bool> uiLastSub { false };
};
} // namespace bc
