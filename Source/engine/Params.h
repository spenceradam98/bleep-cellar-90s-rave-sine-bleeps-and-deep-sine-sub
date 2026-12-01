// The parameter table: the single source of truth for the engine, the plugin's
// AudioProcessorValueTreeState, the presets and the editor.
#pragma once

namespace bc
{
enum class Kind { Float, Choice, Bool, Int };

struct ParamDef
{
    const char* id;
    const char* name;
    Kind kind;
    float min, max, def;
    float centre;          // value at 12 o'clock for skewed ranges (0 = linear)
    const char* unit;
    const char* choices;   // '|' separated, for Choice
};

constexpr float kSubDecayHold = 10000.0f;   // Sub Decay at the top of its range holds forever

// X(enumName, id, display name, kind, min, max, default, centre, unit, choices)
#define BC_PARAMS(X) \
    X (SplitKey,    "split_key",    "Split Key",       Int,    24, 96, 48, 0, "note", "") \
    X (BleepWave,   "bleep_wave",   "Bleep Wave",      Choice,  0, 2, 1, 0, "", "Sine|Square|Pulse") \
    X (BleepPW,     "bleep_pw",     "Pulse Width",     Float, 0.05f, 0.5f, 0.25f, 0, "pw", "") \
    X (BleepDecay,  "bleep_decay",  "Bleep Decay",     Float,  15, 3000, 220, 250, "ms", "") \
    X (BlipAmt,     "blip_amt",     "Blip Amount",     Float,   0, 24, 7, 0, "st", "") \
    X (BlipTime,    "blip_time",    "Blip Time",       Float,   1, 100, 6, 12, "ms", "") \
    X (Click,       "click",        "Click",           Float,   0, 1, 0.3f, 0, "", "") \
    X (BleepOct,    "bleep_octave", "Bleep Octave",    Int,    -2, 2, 0, 0, "oct", "") \
    X (Detune,      "detune",       "Detune",          Float,   0, 50, 0, 0, "ct", "") \
    X (BleepLevel,  "bleep_level",  "Bleep Level",     Float, -36, 6, -6, 0, "dB", "") \
    X (SubLevel,    "sub_level",    "Sub Level",       Float, -36, 6, 0, 0, "dB", "") \
    X (SubDecay,    "sub_decay",    "Sub Decay",       Float,  50, 10000, 1500, 1000, "msHold", "") \
    X (SubPush,     "sub_push",     "Sub Push",        Float,   0, 1, 0.2f, 0, "", "") \
    X (SubOct,      "sub_octave",   "Sub Octave",      Int,    -2, 1, 0, 0, "oct", "") \
    X (MonoSub,     "mono_sub",     "Mono Sub",        Bool,    0, 1, 1, 0, "", "") \
    X (TestTone,    "test_tone",    "Test Tone",       Bool,    0, 1, 0, 0, "", "") \
    X (DiveDepth,   "dive_depth",   "Dive Depth",      Float,   0, 36, 12, 0, "st", "") \
    X (DiveTime,    "dive_time",    "Dive Time",       Float, 100, 20000, 4000, 3000, "ms", "") \
    X (BendRange,   "bend_range",   "Bend Range",      Int,     0, 12, 2, 0, "st", "") \
    X (Output,      "output",       "Output",          Float, -24, 12, 0, 0, "dB", "")

enum P : int
{
#define BC_ENUM(e, ...) e,
    BC_PARAMS (BC_ENUM)
#undef BC_ENUM
    NumParams
};

inline const ParamDef* paramDefs()
{
#define BC_DEF(e, id, name, kind, mn, mx, df, ct, unit, ch) ParamDef { id, name, Kind::kind, (float) (mn), (float) (mx), (float) (df), (float) (ct), unit, ch },
    static const ParamDef defs[NumParams] = { BC_PARAMS (BC_DEF) };
#undef BC_DEF
    return defs;
}

int paramIndex (const char* id);   // index for an id string, or -1
} // namespace bc
