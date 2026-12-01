#include "Presets.h"

#include <utility>

namespace bc
{
std::array<float, NumParams> defaultValues()
{
    std::array<float, NumParams> v {};
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = d[i].def;
    return v;
}

namespace
{
Preset make (const char* name, std::initializer_list<std::pair<P, float>> overrides)
{
    Preset p { name, defaultValues() };
    for (const auto& o : overrides) p.values[(size_t) o.first] = o.second;
    return p;
}
} // namespace

const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list = {
        make ("Bleep Cellar",      {}),
        make ("Pure Sine Bleeps",  { { BleepWave, 0 }, { BleepDecay, 180 }, { BlipAmt, 12 }, { BlipTime, 4 }, { Click, 0.15f }, { SubPush, 0.1f } }),
        make ("Square Steps",      { { BleepWave, 1 }, { BleepDecay, 120 }, { BlipAmt, 5 }, { BlipTime, 3 }, { Click, 0.4f }, { BleepLevel, -9 } }),
        make ("Narrow Pulse",      { { BleepWave, 2 }, { BleepPW, 0.1f }, { BleepDecay, 260 }, { BlipAmt, 3 }, { Click, 0.2f }, { BleepLevel, -8 } }),
        make ("Blip Heavy",        { { BleepWave, 0 }, { BlipAmt, 24 }, { BlipTime, 18 }, { BleepDecay, 300 }, { Click, 0.0f } }),
        make ("Detuned Pair",      { { BleepWave, 1 }, { Detune, 18 }, { BleepDecay, 400 }, { BlipAmt, 4 }, { BleepLevel, -9 } }),
        make ("Short Ticks",       { { BleepWave, 0 }, { BleepDecay, 35 }, { BlipAmt, 2 }, { BlipTime, 2 }, { Click, 0.8f }, { BleepOct, 1 }, { BleepLevel, -4 } }),
        make ("Low Bleeps",        { { BleepWave, 1 }, { BleepOct, -1 }, { BleepDecay, 500 }, { BlipAmt, 9 }, { BlipTime, 10 }, { SplitKey, 36 } }),
        make ("Speaker Push",      { { SubPush, 0.75f }, { SubDecay, 2500 }, { SubLevel, -2 }, { BleepWave, 0 } }),
        make ("Chest Pressure",    { { SubOct, -1 }, { SubDecay, kSubDecayHold }, { SubPush, 0.35f }, { SubLevel, 2 }, { BleepWave, 0 }, { BleepDecay, 150 } }),
        make ("Poly Sub",          { { MonoSub, 0 }, { SubDecay, 3000 }, { SubPush, 0.15f }, { SplitKey, 55 } }),
        make ("Test Tone Dive",    { { TestTone, 1 }, { BleepWave, 0 }, { DiveDepth, 12 }, { DiveTime, 6000 }, { BlipAmt, 0 }, { Click, 0 } }),
        make ("Warning Tone",      { { TestTone, 1 }, { BleepWave, 1 }, { DiveDepth, 24 }, { DiveTime, 12000 }, { BlipAmt, 0 }, { Click, 0.1f }, { BleepLevel, -10 } }),
        make ("Intro Drone",       { { TestTone, 1 }, { BleepWave, 0 }, { Detune, 8 }, { DiveDepth, 5 }, { DiveTime, 20000 }, { BlipAmt, 0 }, { Click, 0 }, { SubDecay, kSubDecayHold } }),
        make ("Cold Room",         { { BleepWave, 2 }, { BleepPW, 0.3f }, { Detune, 6 }, { BleepDecay, 700 }, { BlipAmt, 7 }, { BlipTime, 8 }, { SubPush, 0.3f }, { SubDecay, 1200 } }),
        make ("Stripped Back",     { { BleepWave, 0 }, { BlipAmt, 0 }, { Click, 0 }, { SubPush, 0 }, { BleepDecay, 250 } }),
    };
    return list;
}
} // namespace bc
