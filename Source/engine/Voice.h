// The two kinds of voice in Bleep Cellar.
//
// BleepVoice: above the split. A sine, square or pulse with a tiny upward pitch "blip" that
// falls onto the note, a short click, an optional detuned second oscillator spread in stereo,
// and a plain exponential decay. Pure on purpose: no filter.
//
// SubVoice: below the split. A sine with a short de-click attack and a long decay. Legato
// retargets (mono sub) keep the phase running, so a new note never clicks.
//
// Both follow the test-tone mode: the note holds while the key is down and the pitch dives
// slowly downwards.
#pragma once

#include "Dsp.h"

namespace bc
{
struct VoiceSettings
{
    int wave = 1; float pw = 0.25f;
    float bleepDecayMs = 220, blipSemis = 7, blipMs = 6, click = 0.3f, detuneCents = 0;
    float subDecayMs = 1500;
    bool testTone = false; float diveSemis = 12, diveMs = 4000;
};

// Pitch offset for the test-tone dive, t in samples since the note started.
inline double diveOffset (const VoiceSettings& s, double t, double fs)
{
    if (! s.testTone || s.diveSemis <= 0) return 0.0;
    const double x = std::min (1.0, t / std::max (1.0, s.diveMs * 0.001 * fs));
    return -s.diveSemis * (1.0 - (1.0 - x) * (1.0 - x));   // eases into the bottom
}

class BleepVoice
{
public:
    void prepare (double sampleRate) { fs = sampleRate; relCoef = expCoef (fs, 12.0); testRelCoef = expCoef (fs, 60.0); clickCoef = expCoef (fs, 2.5); reset(); }
    void reset() { a = {}; b = {}; amp = 0; active = false; gate = false; t = 0; clickEnv = 0; clickPhase = 0; }

    void noteOn (int n, double pitch, float velocity, long long order)
    {
        note = n; basePitch = pitch; vel = velocity; age = order;
        a.phase = 0; b.phase = 0.25;           // phase reset: every bleep starts identically
        amp = 1.0f; gate = true; active = true; t = 0;
        clickEnv = 1.0f; clickPhase = 0;
    }
    void noteOff() { gate = false; }
    void kill() { active = false; amp = 0; }

    // Adds one stereo sample into l / r.
    void render (const VoiceSettings& s, double bendSemis, float& l, float& r)
    {
        if (! active) return;

        // ---- envelope: instant attack, exponential decay; test tone holds while gated
        if (gate)
        {
            if (! s.testTone) amp *= coefFor (s.bleepDecayMs);
        }
        else amp *= s.testTone ? testRelCoef : relCoef;
        if (amp < 1.0e-4f) { kill(); return; }

        // ---- pitch: note + blip (falls exponentially onto the note) + dive + bend
        const double blipT = std::max (1.0, s.blipMs * 0.001 * fs);
        const double blip = s.blipSemis * std::exp (-3.0 * t / blipT);
        const double p = basePitch + blip + diveOffset (s, t, fs) + bendSemis;
        const double hz = noteHz (p);
        const double det = s.detuneCents * 0.5 / 1200.0;
        const double dtA = std::min (0.45, hz * std::exp2 (det) / fs);
        const double dtB = std::min (0.45, hz * std::exp2 (-det) / fs);

        auto osc = [&] (const Osc& o, double dt)
        {
            switch (s.wave)
            {
                case 0:  return o.sine();
                case 1:  return o.pulse (dt, 0.5) * 0.62f;
                default: return o.pulse (dt, s.pw) * (0.62f / (0.5f + std::abs (0.5f - s.pw)));
            }
        };
        const float ya = osc (a, dtA);
        a.advance (dtA);

        float yl, yr;
        if (s.detuneCents > 0.01f)
        {
            const float yb = osc (b, dtB);
            b.advance (dtB);
            const float w = std::min (1.0f, s.detuneCents / 25.0f) * 0.6f;   // detuned pair spreads in stereo
            yl = 0.5f * (ya * (1.0f + w) + yb * (1.0f - w));
            yr = 0.5f * (ya * (1.0f - w) + yb * (1.0f + w));
        }
        else yl = yr = ya;

        // ---- click: a very short 3 kHz tick on the front edge
        float c = 0;
        if (s.click > 0 && clickEnv > 1.0e-4f)
        {
            c = (float) std::sin (kTwoPi * clickPhase) * clickEnv * s.click * 0.8f;
            clickPhase += 3000.0 / fs; if (clickPhase >= 1.0) clickPhase -= 1.0;
            clickEnv *= clickCoef;
        }

        const float g = amp * (0.35f + 0.65f * vel);
        l += (yl + c) * g;
        r += (yr + c) * g;
        t += 1.0;
    }

    bool active = false, gate = false;
    int note = -1;
    long long age = 0;
    double currentPitch (const VoiceSettings& s) const { return basePitch + s.blipSemis * std::exp (-3.0 * t / std::max (1.0, s.blipMs * 0.001 * fs)) + diveOffset (s, t, fs); }

private:
    float coefFor (float ms) { if (ms != cachedMs) { cachedMs = ms; decCoef = expCoef (fs, ms); } return decCoef; }

    double fs = 48000;
    Osc a, b;
    double basePitch = 60, t = 0, clickPhase = 0;
    float vel = 1, amp = 0, clickEnv = 0;
    float cachedMs = -1, decCoef = 0, relCoef = 0, testRelCoef = 0, clickCoef = 0;
};

class SubVoice
{
public:
    void prepare (double sampleRate) { fs = sampleRate; atkStep = (float) (1.0 / std::max (1.0, 0.003 * fs)); relCoef = expCoef (fs, 40.0); reset(); }
    void reset() { osc = {}; env = 0; level = 0; active = false; gate = false; t = 0; }

    void noteOn (int n, double pitch, float velocity, long long order)
    {
        if (! active) osc.phase = 0;            // phase continues if the voice is still sounding
        note = n; pitch_ = pitch; vel = velocity; age = order;
        attacking = true; gate = true; active = true; t = 0;
        level = 1.0f;
    }
    // Mono sub: change pitch while another key is still held (no retrigger, no dive restart).
    void retarget (int n, double pitch) { note = n; pitch_ = pitch; }
    void noteOff() { gate = false; }
    void kill() { active = false; env = 0; }

    float render (const VoiceSettings& s, double bendSemis)
    {
        if (! active) return 0.0f;
        if (attacking)
        {
            env += atkStep;
            if (env >= level) { env = level; attacking = false; }
        }
        else if (gate)
        {
            if (! s.testTone && s.subDecayMs < kSubDecayHold - 1.0f) env *= coefFor (s.subDecayMs);
        }
        else env *= relCoef;
        if (! attacking && env < 1.0e-4f) { kill(); return 0.0f; }

        const double hz = noteHz (pitch_ + diveOffset (s, t, fs) + bendSemis);
        const float y = osc.sine();
        osc.advance (std::min (0.45, hz / fs));
        t += 1.0;
        return y * env * (0.45f + 0.55f * vel);
    }

    bool active = false, gate = false;
    int note = -1;
    long long age = 0;
    double currentPitch (const VoiceSettings& s) const { return pitch_ + diveOffset (s, t, fs); }

private:
    float coefFor (float ms) { if (ms != cachedMs) { cachedMs = ms; decCoef = expCoef (fs, ms); } return decCoef; }
    double fs = 48000, pitch_ = 36, t = 0;
    Osc osc;
    bool attacking = false;
    float vel = 1, env = 0, level = 0, atkStep = 0, relCoef = 0, cachedMs = -1, decCoef = 0;
};
} // namespace bc
