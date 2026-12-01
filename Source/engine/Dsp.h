// Small scalar DSP building blocks (no SIMD intrinsics, no -march flags).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace bc
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
inline double noteHz (double note) { return 440.0 * std::pow (2.0, (note - 69.0) / 12.0); }

// Coefficient for an exponential segment that falls ~40 dB (to 1%) in `ms`.
inline float expCoef (double fs, double ms) { return (float) std::exp (-4.6 / std::max (1.0, ms * 0.001 * fs)); }

// 2-sample polynomial band-limited step residual.
inline float polyBlep (double t, double dt)
{
    if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
    return 0.0f;
}

// Phase oscillator: pure sine, or a PolyBLEP pulse (pw 0.5 = square) with DC removed.
struct Osc
{
    double phase = 0;
    float sine() const { return (float) std::sin (kTwoPi * phase); }
    float pulse (double dt, double pw) const
    {
        double p2 = phase + (1.0 - pw); if (p2 >= 1.0) p2 -= 1.0;
        float y = phase < pw ? 1.0f : -1.0f;
        y += polyBlep (phase, dt);
        y -= polyBlep (p2, dt);
        return y - (float) (2.0 * pw - 1.0);
    }
    void advance (double dt) { phase += dt; if (phase >= 1.0) phase -= 1.0; }
};

// Soft clip that keeps a unit sine near unit peak at any drive. push 0 = clean.
inline float speakerPush (float x, float push)
{
    if (push <= 0.0f) return x;
    const float g = 1.0f + 8.0f * push;
    return (1.0f - push) * x + push * std::tanh (g * x) / std::tanh (g);
}

struct OnePole
{
    float a = 0, z = 0;
    void setHz (double fs, double hz) { a = (float) std::exp (-kTwoPi * hz / fs); }
    float lp (float x) { z = x + a * (z - x); return z; }
    float hp (float x) { return x - lp (x); }
};
} // namespace bc
