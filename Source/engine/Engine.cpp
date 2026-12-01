#include "Engine.h"

#include <cstring>

namespace bc
{
int paramIndex (const char* id)
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (std::strcmp (d[i].id, id) == 0) return i;
    return -1;
}

Engine::Engine()
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) values[(size_t) i] = d[i].def;
    settingsFromParams();
}

void Engine::prepare (double sampleRate, int)
{
    fs = sampleRate > 0 ? sampleRate : 48000.0;
    for (auto& v : bleeps) v.prepare (fs);
    for (auto& v : subs) v.prepare (fs);
    smCoef = expCoef (fs, 8.0);
    reset();
}

void Engine::reset()
{
    for (auto& v : bleeps) v.reset();
    for (auto& v : subs) v.reset();
    numHeld = 0; order = 0;
    lastMono = values[MonoSub] > 0.5f;
    settingsFromParams();
    bleepSm = dbToGain (values[BleepLevel]); subSm = dbToGain (values[SubLevel]);
    outSm = dbToGain (values[Output]); pushSm = values[SubPush];
    bendSm = bendTarget = 0;
    scope.fill (0.0f);
}

void Engine::settingsFromParams()
{
    vs.wave = (int) values[BleepWave]; vs.pw = values[BleepPW];
    vs.bleepDecayMs = values[BleepDecay]; vs.blipSemis = values[BlipAmt]; vs.blipMs = values[BlipTime];
    vs.click = values[Click]; vs.detuneCents = values[Detune];
    vs.subDecayMs = values[SubDecay];
    vs.testTone = values[TestTone] > 0.5f; vs.diveSemis = values[DiveDepth]; vs.diveMs = values[DiveTime];
}

void Engine::subNoteOn (int note, float vel)
{
    const bool mono = values[MonoSub] > 0.5f;
    if (mono)
    {
        for (int i = 0; i < numHeld; ++i)
            if (held[(size_t) i] == note) { for (int j = i; j < numHeld - 1; ++j) held[(size_t) j] = held[(size_t) j + 1]; --numHeld; break; }
        if (numHeld == (int) held.size()) { for (int j = 0; j < numHeld - 1; ++j) held[(size_t) j] = held[(size_t) j + 1]; --numHeld; }
        held[(size_t) numHeld++] = note;
        subs[0].noteOn (note, subPitchFor (note), vel, ++order);   // a new note cuts the last one
        return;
    }
    int pick = -1;
    for (int i = 0; i < kSubVoices; ++i) if (! subs[(size_t) i].active) { pick = i; break; }
    if (pick < 0)
    {
        pick = 0;
        for (int i = 1; i < kSubVoices; ++i) if (subs[(size_t) i].age < subs[(size_t) pick].age) pick = i;
    }
    subs[(size_t) pick].noteOn (note, subPitchFor (note), vel, ++order);
}

void Engine::subNoteOff (int note)
{
    if (values[MonoSub] > 0.5f)
    {
        int idx = -1;
        for (int i = 0; i < numHeld; ++i) if (held[(size_t) i] == note) { idx = i; break; }
        if (idx < 0) return;
        const bool wasTop = idx == numHeld - 1;
        for (int j = idx; j < numHeld - 1; ++j) held[(size_t) j] = held[(size_t) j + 1];
        --numHeld;
        if (numHeld == 0) subs[0].noteOff();
        else if (wasTop) { const int back = held[(size_t) numHeld - 1]; subs[0].retarget (back, subPitchFor (back)); }
        return;
    }
    for (auto& v : subs) if (v.active && v.gate && v.note == note) v.noteOff();
}

void Engine::handle (const MidiEvent& e)
{
    switch (e.type)
    {
        case MidiEvent::NoteOn:
        {
            uiNote.store (e.note);
            if (e.note < (int) values[SplitKey])
            {
                uiLastSub.store (true);
                subNoteOn (e.note, e.value);
                break;
            }
            uiLastSub.store (false);
            for (auto& v : bleeps) if (v.active && v.gate && v.note == e.note) v.noteOff();   // repeated key
            int pick = -1;
            for (int i = 0; i < kBleepVoices; ++i) if (! bleeps[(size_t) i].active) { pick = i; break; }
            if (pick < 0)
            {
                pick = 0;
                for (int i = 1; i < kBleepVoices; ++i) if (bleeps[(size_t) i].age < bleeps[(size_t) pick].age) pick = i;
            }
            bleeps[(size_t) pick].noteOn (e.note, e.note + 12.0 * values[BleepOct], e.value, ++order);
            break;
        }
        case MidiEvent::NoteOff:
            // release in both parts so moving the split while a key is down can't leave a note hanging
            for (auto& v : bleeps) if (v.active && v.gate && v.note == e.note) v.noteOff();
            subNoteOff (e.note);
            break;
        case MidiEvent::Bend: bendTarget = e.value * values[BendRange]; break;
        case MidiEvent::AllOff:
            for (auto& v : bleeps) v.noteOff();
            for (auto& v : subs) v.noteOff();
            numHeld = 0;
            break;
    }
}

void Engine::process (float* outL, float* outR, int n, const MidiEvent* events, int numEvents)
{
    settingsFromParams();
    const bool mono = values[MonoSub] > 0.5f;
    if (mono != lastMono)   // switching modes: let everything ring out, start fresh
    {
        for (auto& v : subs) v.noteOff();
        numHeld = 0; lastMono = mono;
    }
    const float bleepT = dbToGain (values[BleepLevel]), subT = dbToGain (values[SubLevel]);
    const float outT = dbToGain (values[Output]), pushT = values[SubPush];

    int ev = 0, w = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        while (ev < numEvents && events[ev].offset <= i) handle (events[ev++]);
        bleepSm = bleepT + (bleepSm - bleepT) * smCoef;
        subSm = subT + (subSm - subT) * smCoef;
        outSm = outT + (outSm - outT) * smCoef;
        pushSm = pushT + (pushSm - pushT) * smCoef;
        bendSm = bendTarget + (bendSm - bendTarget) * smCoef;

        float l = 0, r = 0;
        for (auto& v : bleeps) v.render (vs, bendSm, l, r);
        float sub = 0;
        for (auto& v : subs) sub += v.render (vs, bendSm);
        sub = speakerPush (sub * subSm, pushSm);   // the sub is always dead centre

        l = (l * bleepSm + sub) * outSm;
        r = (r * bleepSm + sub) * outSm;
        if (outR != nullptr && outR != outL) { outL[i] = l; outR[i] = r; }
        else outL[i] = 0.5f * (l + r);
        scope[(size_t) w] = 0.5f * (l + r); w = (w + 1) & (kScopeSize - 1);
    }
    while (ev < numEvents) handle (events[ev++]);
    scopeWrite.store (w, std::memory_order_release);

    int nb = 0, ns = 0;
    for (auto& v : bleeps) nb += v.active ? 1 : 0;
    for (auto& v : subs) ns += v.active ? 1 : 0;
    uiBleeps.store (nb); uiSubs.store (ns);
}

void Engine::copyScope (float* dest, int count) const
{
    count = std::min (count, kScopeSize);
    const int w = scopeWrite.load (std::memory_order_acquire);
    for (int i = 0; i < count; ++i) dest[i] = scope[(size_t) ((w - count + i + kScopeSize) & (kScopeSize - 1))];
}
} // namespace bc
