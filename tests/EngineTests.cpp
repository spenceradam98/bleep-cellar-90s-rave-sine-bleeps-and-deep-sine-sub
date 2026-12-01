// Engine tests: parameter table, pitch accuracy of both parts, the split, the blip and click,
// bleep decay, sub push adding harmonics without blowing up, mono sub (cut, return to the held
// note, no click) and poly sub, test-tone hold and dive, detune stereo spread, pitch bend,
// releasing notes after the split moves, voice stealing, block-size independence, every
// preset stable at every common sample rate, and CPU headroom.
#include "Engine.h"
#include "Presets.h"

#include <chrono>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace bc;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d: ", __FILE__, __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

struct Ev { double t; MidiEvent::Type type; int note; float value; };
struct Stereo { std::vector<float> l, r; std::vector<float> mid() const { std::vector<float> m (l.size()); for (size_t i = 0; i < l.size(); ++i) m[i] = 0.5f * (l[i] + r[i]); return m; } };

static Stereo render (Engine& e, double fs, double seconds, const std::vector<Ev>& evs, int block = 256)
{
    const int total = (int) (seconds * fs);
    Stereo s { std::vector<float> ((size_t) total), std::vector<float> ((size_t) total) };
    std::vector<MidiEvent> blockEv;
    size_t next = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        blockEv.clear();
        while (next < evs.size() && (int) (evs[next].t * fs) < pos + n)
        {
            MidiEvent m; m.offset = std::max (0, (int) (evs[next].t * fs) - pos); m.type = evs[next].type; m.note = evs[next].note; m.value = evs[next].value;
            blockEv.push_back (m); ++next;
        }
        e.process (s.l.data() + pos, s.r.data() + pos, n, blockEv.data(), (int) blockEv.size());
    }
    return s;
}

static double rms (const std::vector<float>& x, double fs, double t0, double t1)
{
    double s = 0; size_t a = (size_t) (t0 * fs), b = std::min (x.size(), (size_t) (t1 * fs));
    for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / std::max<size_t> (1, b - a));
}
static double hfRms (const std::vector<float>& x, double fs, double t0, double t1)
{
    double s = 0; size_t a = (size_t) (t0 * fs) + 1, b = std::min (x.size(), (size_t) (t1 * fs));
    for (size_t i = a; i < b; ++i) { const double d = x[i] - x[i - 1]; s += d * d; }
    return std::sqrt (s / std::max<size_t> (1, b - a));
}
// Frequency from rising zero crossings (linear interpolation) between t0 and t1.
static double freq (const std::vector<float>& x, double fs, double t0, double t1)
{
    size_t a = (size_t) (t0 * fs), b = std::min (x.size(), (size_t) (t1 * fs));
    double first = -1, last = -1; int count = 0;
    for (size_t i = a + 1; i < b; ++i)
        if (x[i - 1] < 0 && x[i] >= 0)
        {
            const double t = (double) (i - 1) + x[i - 1] / (x[i - 1] - x[i]);
            if (first < 0) first = t; else ++count;
            last = t;
        }
    return count > 0 ? count * fs / (last - first) : 0.0;
}
static bool finite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static float peak (const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max (p, std::abs (v)); return p; }
static float maxStep (const std::vector<float>& x, double fs, double t0, double t1)
{
    float m = 0; size_t a = (size_t) (t0 * fs) + 1, b = std::min (x.size(), (size_t) (t1 * fs));
    for (size_t i = a; i < b; ++i) m = std::max (m, std::abs (x[i] - x[i - 1]));
    return m;
}

static void setup (Engine& e, double fs, std::initializer_list<std::pair<P, float>> set = {})
{
    for (const auto& s : set) e.setParam (s.first, s.second);
    e.prepare (fs, 512);
}

// A clean sine bleep: no blip, no click, no detune, long decay.
static const std::initializer_list<std::pair<P, float>> kCleanBleep = { { BleepWave, 0 }, { BlipAmt, 0 }, { Click, 0 }, { Detune, 0 }, { BleepDecay, 3000 } };

int main()
{
    const double fs = 48000.0;
    using T = MidiEvent::Type;

    // ---- parameter table
    {
        std::set<std::string> ids;
        const auto* d = paramDefs();
        for (int i = 0; i < NumParams; ++i)
        {
            CHECK (ids.insert (d[i].id).second, "duplicate id %s", d[i].id);
            CHECK (d[i].def >= d[i].min && d[i].def <= d[i].max, "default out of range for %s", d[i].id);
            CHECK (paramIndex (d[i].id) == i, "paramIndex for %s", d[i].id);
        }
        CHECK (paramIndex ("nope") == -1, "unknown id");
    }

    // ---- bleep pitch: A4 sine is 440 Hz
    {
        Engine e; setup (e, fs, kCleanBleep);
        auto s = render (e, fs, 0.4, { { 0, T::NoteOn, 69, 1 } });
        const double f = freq (s.l, fs, 0.05, 0.35);
        CHECK (std::abs (f - 440.0) < 0.5, "bleep A4 = %.3f Hz", f);
        CHECK (e.activeBleeps() == 1 && e.activeSubs() == 0, "A4 goes to the bleeps (%d, %d)", e.activeBleeps(), e.activeSubs());
    }
    // bleep octave
    {
        Engine e; setup (e, fs, kCleanBleep); e.setParam (BleepOct, 1);
        auto s = render (e, fs, 0.4, { { 0, T::NoteOn, 69, 1 } });
        const double f = freq (s.l, fs, 0.05, 0.35);
        CHECK (std::abs (f - 880.0) < 1.0, "bleep octave +1 = %.3f Hz", f);
    }

    // ---- sub pitch: A1 is 55 Hz, sub octave -1 is 27.5 Hz
    {
        Engine e; setup (e, fs, { { SubPush, 0 }, { SubDecay, kSubDecayHold } });
        auto s = render (e, fs, 1.0, { { 0, T::NoteOn, 33, 1 } });
        const double f = freq (s.l, fs, 0.1, 0.95);
        CHECK (std::abs (f - 55.0) < 0.1, "sub A1 = %.3f Hz", f);
        CHECK (e.activeSubs() == 1 && e.activeBleeps() == 0, "A1 goes to the sub");
        CHECK (rms (s.l, fs, 0.1, 0.9) > 0.3, "sub is loud at 0 dB (%.3f)", rms (s.l, fs, 0.1, 0.9));
        CHECK (std::abs (rms (s.l, fs, 0.1, 0.9) - rms (s.r, fs, 0.1, 0.9)) < 1e-6, "sub is centred");
    }
    {
        Engine e; setup (e, fs, { { SubPush, 0 }, { SubDecay, kSubDecayHold }, { SubOct, -1 } });
        auto s = render (e, fs, 1.5, { { 0, T::NoteOn, 33, 1 } });
        const double f = freq (s.l, fs, 0.2, 1.45);
        CHECK (std::abs (f - 27.5) < 0.1, "sub octave -1 = %.3f Hz", f);
    }

    // ---- the split
    {
        Engine e; setup (e, fs, { { SplitKey, 48 } });
        render (e, fs, 0.05, { { 0, T::NoteOn, 47, 1 } });
        CHECK (e.activeSubs() == 1 && e.activeBleeps() == 0, "47 below split 48 is sub");
        render (e, fs, 0.05, { { 0, T::NoteOn, 48, 1 } });
        CHECK (e.activeBleeps() == 1, "48 at the split is a bleep");
        e.setParam (SplitKey, 60);
        render (e, fs, 0.05, { { 0, T::NoteOn, 55, 1 } });
        CHECK (e.lastNoteWasSub(), "55 below split 60 is sub");
    }
    // releasing a note after the split moved under it
    {
        Engine e; setup (e, fs, kCleanBleep); e.setParam (SplitKey, 48);
        render (e, fs, 0.05, { { 0, T::NoteOn, 50, 1 } });
        e.setParam (SplitKey, 60);
        render (e, fs, 0.3, { { 0, T::NoteOff, 50, 0 } });
        CHECK (e.activeBleeps() == 0, "bleep released after the split moved");
    }

    // ---- blip: starts above the note and lands on it
    {
        Engine e; setup (e, fs, { { BleepWave, 0 }, { BlipAmt, 12 }, { BlipTime, 10 }, { Click, 0 }, { BleepDecay, 3000 } });
        render (e, fs, 1.0 / fs * 8, { { 0, T::NoteOn, 72, 1 } }, 8);
        CHECK (e.bleepPitch (0) > 72 + 10.0, "blip starts high (%.2f)", e.bleepPitch (0));
        auto s = render (e, fs, 0.1, {});
        CHECK (std::abs (e.bleepPitch (0) - 72.0) < 0.01, "blip lands on the note (%.3f)", e.bleepPitch (0));
        const double f = freq (s.l, fs, 0.05, 0.1);
        CHECK (std::abs (f - noteHz (72)) < 1.0, "pitch after blip %.2f", f);
    }

    // ---- click adds a high tick to the front edge only
    {
        Engine a; setup (a, fs, kCleanBleep);
        Engine b; setup (b, fs, kCleanBleep); b.setParam (Click, 1.0f);
        auto sa = render (a, fs, 0.2, { { 0, T::NoteOn, 60, 1 } });
        auto sb = render (b, fs, 0.2, { { 0, T::NoteOn, 60, 1 } });
        CHECK (hfRms (sb.l, fs, 0, 0.003) > 2.0 * hfRms (sa.l, fs, 0, 0.003), "click brightens the onset");
        CHECK (std::abs (rms (sb.l, fs, 0.05, 0.15) - rms (sa.l, fs, 0.05, 0.15)) < 1e-4, "click is gone after 50 ms");
    }

    // ---- bleep decay
    {
        Engine a; setup (a, fs, kCleanBleep); a.setParam (BleepDecay, 80);
        Engine b; setup (b, fs, kCleanBleep); b.setParam (BleepDecay, 1500);
        auto sa = render (a, fs, 0.4, { { 0, T::NoteOn, 72, 1 } });
        auto sb = render (b, fs, 0.4, { { 0, T::NoteOn, 72, 1 } });
        CHECK (rms (sa.l, fs, 0.2, 0.3) < 0.01 && rms (sb.l, fs, 0.2, 0.3) > 0.1, "decay sets bleep length (%.4f, %.4f)", rms (sa.l, fs, 0.2, 0.3), rms (sb.l, fs, 0.2, 0.3));
        CHECK (a.activeBleeps() == 0, "a decayed bleep frees its voice while held");
    }
    // release
    {
        Engine e; setup (e, fs, kCleanBleep);
        auto s = render (e, fs, 0.5, { { 0, T::NoteOn, 72, 1 }, { 0.2, T::NoteOff, 72, 0 } });
        CHECK (e.activeBleeps() == 0 && rms (s.l, fs, 0.3, 0.5) < 1e-4, "bleep releases on note off");
    }

    // ---- waves: square and pulse are brighter than sine; pulse width changes the tone
    {
        auto bright = [&] (int wave, float pw)
        {
            Engine e; setup (e, fs, kCleanBleep); e.setParam (BleepWave, (float) wave); e.setParam (BleepPW, pw);
            auto s = render (e, fs, 0.2, { { 0, T::NoteOn, 60, 1 } });
            CHECK (finite (s.l) && peak (s.l) < 1.5f, "wave %d bounded", wave);
            return hfRms (s.l, fs, 0.05, 0.15) / rms (s.l, fs, 0.05, 0.15);
        };
        const double sine = bright (0, 0.5f), sq = bright (1, 0.5f), narrow = bright (2, 0.08f);
        CHECK (sq > 3.0 * sine, "square brighter than sine (%.3f vs %.3f)", sq, sine);
        CHECK (narrow > sq, "narrow pulse brighter than square (%.3f vs %.3f)", narrow, sq);
    }

    // ---- sub push adds harmonics and stays bounded
    {
        auto run = [&] (float push)
        {
            Engine e; setup (e, fs, { { SubPush, push }, { SubDecay, kSubDecayHold }, { SubLevel, 6 } });
            return render (e, fs, 0.6, { { 0, T::NoteOn, 36, 1 } }).l;
        };
        const auto clean = run (0), pushed = run (1);
        const double hc = hfRms (clean, fs, 0.1, 0.5) / rms (clean, fs, 0.1, 0.5);
        const double hp = hfRms (pushed, fs, 0.1, 0.5) / rms (pushed, fs, 0.1, 0.5);
        CHECK (hp > 1.5 * hc, "push adds harmonics (%.4f vs %.4f)", hp, hc);
        CHECK (peak (pushed) <= 1.01f, "push soft clips the peak (%.3f)", peak (pushed));
        CHECK (peak (clean) > 1.5f, "clean sub at +6 dB is not clipped (%.3f)", peak (clean));
    }

    // ---- mono sub: a new note cuts the last, releasing it returns to the held note, no clicks
    {
        Engine e; setup (e, fs, { { SubPush, 0 }, { SubDecay, kSubDecayHold }, { MonoSub, 1 } });
        auto s = render (e, fs, 1.2, { { 0, T::NoteOn, 36, 1 }, { 0.4, T::NoteOn, 43, 1 } });
        CHECK (e.activeSubs() == 1, "mono sub: one voice (%d)", e.activeSubs());
        CHECK (std::abs (e.subPitch() - 43) < 1e-9, "mono sub plays the newest note");
        const double f = freq (s.l, fs, 0.6, 1.15);
        CHECK (std::abs (f - noteHz (43)) < 0.2, "mono sub pitch %.2f", f);
        CHECK (maxStep (s.l, fs, 0.35, 0.45) < 0.05f, "no click on the note change (%.4f)", maxStep (s.l, fs, 0.35, 0.45));
        auto s2 = render (e, fs, 0.6, { { 0, T::NoteOff, 43, 0 } });
        CHECK (e.activeSubs() == 1 && std::abs (e.subPitch() - 36) < 1e-9, "back to the held note");
        CHECK (rms (s2.l, fs, 0.1, 0.5) > 0.3, "still sounding after returning");
        render (e, fs, 0.4, { { 0, T::NoteOff, 36, 0 } });
        CHECK (e.activeSubs() == 0, "mono sub releases");
    }
    // poly sub
    {
        Engine e; setup (e, fs, { { SubDecay, kSubDecayHold }, { MonoSub, 0 } });
        render (e, fs, 0.2, { { 0, T::NoteOn, 36, 1 }, { 0.05, T::NoteOn, 43, 1 } });
        CHECK (e.activeSubs() == 2, "poly sub: two voices (%d)", e.activeSubs());
        render (e, fs, 0.2, { { 0, T::NoteOn, 30, 1 }, { 0, T::NoteOn, 31, 1 }, { 0, T::NoteOn, 32, 1 } });
        CHECK (e.activeSubs() == kSubVoices, "poly sub steals at %d (%d)", kSubVoices, e.activeSubs());
    }
    // sub decay
    {
        Engine a; setup (a, fs, { { SubDecay, 200 }, { SubPush, 0 } });
        Engine b; setup (b, fs, { { SubDecay, kSubDecayHold }, { SubPush, 0 } });
        auto sa = render (a, fs, 3.0, { { 0, T::NoteOn, 36, 1 } });
        auto sb = render (b, fs, 3.0, { { 0, T::NoteOn, 36, 1 } });
        CHECK (rms (sa.l, fs, 2.5, 3.0) < 0.001, "short sub decay dies");
        CHECK (std::abs (rms (sb.l, fs, 2.5, 3.0) - rms (sb.l, fs, 0.2, 0.7)) < 0.01, "hold sub keeps its level");
    }

    // ---- test tone: holds while the key is down and dives slowly
    {
        Engine e; setup (e, fs, { { TestTone, 1 }, { DiveDepth, 12 }, { DiveTime, 2000 }, { BleepDecay, 30 }, { SubDecay, 100 },
                                  { BleepWave, 0 }, { BlipAmt, 0 }, { Click, 0 }, { SubPush, 0 } });
        auto s = render (e, fs, 1.0, { { 0, T::NoteOn, 69, 1 }, { 0, T::NoteOn, 33, 1 } });
        const double midB = e.bleepPitch (0), midS = e.subPitch();
        CHECK (midB < 69 - 4 && midB > 69 - 12, "bleep dives part way after 1 s (%.2f)", midB);
        CHECK (midS < 33 - 4 && midS > 33 - 12, "sub dives with it (%.2f)", midS);
        auto s2 = render (e, fs, 1.5, {});
        CHECK (std::abs (e.bleepPitch (0) - 57) < 1e-6, "dive ends a full octave down (%.3f)", e.bleepPitch (0));
        CHECK (rms (s2.l, fs, 1.0, 1.5) > 0.2, "test tone holds past both decays");
        CHECK (e.activeBleeps() == 1 && e.activeSubs() == 1, "both still sounding");
        render (e, fs, 0.5, { { 0, T::NoteOff, 69, 0 }, { 0, T::NoteOff, 33, 0 } });
        CHECK (e.activeBleeps() == 0 && e.activeSubs() == 0, "test tone releases");
    }

    // ---- detune spreads the bleeps in stereo; zero detune is mono
    {
        Engine a; setup (a, fs, kCleanBleep);
        Engine b; setup (b, fs, kCleanBleep); b.setParam (Detune, 20);
        auto sa = render (a, fs, 0.5, { { 0, T::NoteOn, 72, 1 } });
        auto sb = render (b, fs, 0.5, { { 0, T::NoteOn, 72, 1 } });
        double da = 0, db = 0;
        for (size_t i = 0; i < sa.l.size(); ++i) { da += std::abs (sa.l[i] - sa.r[i]); db += std::abs (sb.l[i] - sb.r[i]); }
        CHECK (da < 1e-6, "no detune is mono");
        CHECK (db / sb.l.size() > 0.02, "detune is wide (%.4f)", db / sb.l.size());
    }

    // ---- pitch bend
    {
        Engine e; setup (e, fs, kCleanBleep); e.setParam (BendRange, 2);
        auto s = render (e, fs, 0.5, { { 0, T::Bend, 0, 1.0f }, { 0, T::NoteOn, 69, 1 } });
        const double f = freq (s.l, fs, 0.2, 0.45);
        CHECK (std::abs (f - noteHz (71)) < 1.0, "bend +2 st = %.2f Hz", f);
    }

    // ---- bleep voice stealing
    {
        Engine e; setup (e, fs, kCleanBleep);
        std::vector<Ev> evs;
        for (int i = 0; i < 10; ++i) evs.push_back ({ 0.001 * i, T::NoteOn, 60 + i, 1 });
        render (e, fs, 0.1, evs);
        CHECK (e.activeBleeps() == kBleepVoices, "bleeps steal at %d (%d)", kBleepVoices, e.activeBleeps());
    }

    // ---- block size independence
    {
        const std::vector<Ev> evs = { { 0, T::NoteOn, 36, 0.8f }, { 0.01, T::NoteOn, 72, 1 }, { 0.13, T::NoteOn, 79, 0.6f },
                                      { 0.2, T::NoteOff, 72, 0 }, { 0.25, T::NoteOn, 40, 1 }, { 0.3, T::Bend, 0, -0.5f } };
        Engine a; setup (a, fs, { { Detune, 12 }, { SubPush, 0.6f } });
        Engine b; setup (b, fs, { { Detune, 12 }, { SubPush, 0.6f } });
        auto sa = render (a, fs, 0.5, evs, 64);
        auto sb = render (b, fs, 0.5, evs, 500);
        float d = 0;
        for (size_t i = 0; i < sa.l.size(); ++i) d = std::max (d, std::abs (sa.l[i] - sb.l[i]));
        CHECK (d < 1e-5f, "block size independent (%.2e)", d);
    }

    // ---- presets at every common rate
    {
        CHECK (factoryPresets().size() >= 12, "at least 12 presets");
        std::set<std::string> names;
        for (const auto& p : factoryPresets())
        {
            CHECK (names.insert (p.name).second, "duplicate preset %s", p.name.c_str());
            const auto* d = paramDefs();
            for (int i = 0; i < NumParams; ++i)
                CHECK (p.values[(size_t) i] >= d[i].min && p.values[(size_t) i] <= d[i].max, "%s: %s out of range", p.name.c_str(), d[i].id);
            for (double rate : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
            {
                Engine e;
                for (int i = 0; i < NumParams; ++i) e.setParam (i, p.values[(size_t) i]);
                e.prepare (rate, 512);
                auto s = render (e, rate, 1.0, { { 0, T::NoteOn, 36, 1 }, { 0, T::NoteOn, 72, 1 }, { 0.1, T::NoteOn, 76, 1 }, { 0.2, T::NoteOn, 79, 1 },
                                                 { 0.5, T::NoteOff, 72, 0 }, { 0.6, T::NoteOff, 36, 0 } });
                CHECK (finite (s.l) && finite (s.r), "%s @ %.0f finite", p.name.c_str(), rate);
                CHECK (peak (s.l) < 2.5f && peak (s.r) < 2.5f, "%s @ %.0f peak %.2f", p.name.c_str(), rate, peak (s.l));
                CHECK (rms (s.mid(), rate, 0, 0.5) > 0.02, "%s @ %.0f makes sound", p.name.c_str(), rate);
            }
        }
    }

    // ---- CPU: all 12 voices, detune on, 10 s at 48 kHz
    {
        Engine e; setup (e, fs, { { Detune, 15 }, { MonoSub, 0 }, { SubDecay, kSubDecayHold }, { BleepDecay, 3000 }, { SubPush, 0.5f } });
        std::vector<Ev> evs;
        for (int i = 0; i < kBleepVoices; ++i) evs.push_back ({ 0, T::NoteOn, 60 + i * 2, 1 });
        for (int i = 0; i < kSubVoices; ++i) evs.push_back ({ 0, T::NoteOn, 30 + i * 3, 1 });
        const auto t0 = std::chrono::steady_clock::now();
        auto s = render (e, fs, 10.0, evs, 256);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("CPU: 10 s of 12 voices rendered in %.3f s (%.0fx real time)\n", secs, 10.0 / secs);
        CHECK (secs < 2.0, "CPU headroom (%.3f s for 10 s)", secs);
        CHECK (finite (s.l), "full load finite");
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
