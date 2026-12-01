#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

namespace bc
{
namespace
{
String formatValue (const ParamDef& d, float v)
{
    const String unit (d.unit);
    if (unit == "dB") return (v > 0 ? "+" : "") + String (v, 1) + " dB";
    if (unit == "msHold" && v >= kSubDecayHold - 1.0f) return "Hold";
    if (unit == "ms" || unit == "msHold")
        return v >= 1000 ? String (v / 1000.0f, 2) + " s" : v < 10 ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms";
    if (unit == "ct") return String (v, 1) + " ct";
    if (unit == "st") return String (v, 1) + " st";
    if (unit == "pw") return String (roundToInt (v * 100.0f)) + "%";
    return String (roundToInt (v * 100.0f)) + "%";
}
const Identifier idState ("BleepCellar"), idTheme ("theme"), idScale ("scale"), idPreset ("preset"), idProgram ("program");
} // namespace

AudioProcessorValueTreeState::ParameterLayout BleepCellarProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i)
    {
        const auto& d = defs[i];
        const ParameterID pid { d.id, 1 };
        switch (d.kind)
        {
            case Kind::Bool:
                p.push_back (std::make_unique<AudioParameterBool> (pid, d.name, d.def > 0.5f));
                break;
            case Kind::Choice:
                p.push_back (std::make_unique<AudioParameterChoice> (pid, d.name, StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
                break;
            case Kind::Int:
            {
                const String unit (d.unit);
                auto attrs = AudioParameterIntAttributes().withStringFromValueFunction ([unit] (int v, int)
                {
                    if (unit == "oct") return (v > 0 ? "+" : "") + String (v) + " oct";
                    if (unit == "st") return String (v) + " st";
                    if (unit == "note") return MidiMessage::getMidiNoteName (v, true, true, 4);
                    return String (v);
                });
                p.push_back (std::make_unique<AudioParameterInt> (pid, d.name, (int) d.min, (int) d.max, (int) d.def, attrs));
                break;
            }
            case Kind::Float:
            default:
            {
                NormalisableRange<float> range (d.min, d.max);
                if (d.centre > d.min && d.centre < d.max) range.setSkewForCentre (d.centre);
                const String unit (d.unit);
                const auto attrs = AudioParameterFloatAttributes()
                                       .withLabel (unit == "dB" || unit == "ms" ? unit : String())
                                       .withStringFromValueFunction ([d] (float v, int) { return formatValue (d, v); });
                p.push_back (std::make_unique<AudioParameterFloat> (pid, d.name, range, d.def, attrs));
                break;
            }
        }
    }
    return { p.begin(), p.end() };
}

BleepCellarProcessor::BleepCellarProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BleepCellar", createLayout())
{
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue (defs[i].id);
    events.reserve (512);
}

bool BleepCellarProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::mono() || out == AudioChannelSet::stereo();
}

void BleepCellarProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (int i = 0; i < NumParams; ++i) engine.setParam (i, raw[(size_t) i]->load());
    engine.prepare (sampleRate, samplesPerBlock);
    keyboardState.reset();
}

void BleepCellarProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0 || buffer.getNumChannels() == 0) return;

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    for (int i = 0; i < NumParams; ++i) engine.setParam (i, raw[(size_t) i]->load());

    events.clear();
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        MidiEvent e; e.offset = jlimit (0, n - 1, meta.samplePosition);
        if (m.isNoteOn()) { e.type = MidiEvent::NoteOn; e.note = m.getNoteNumber(); e.value = m.getFloatVelocity(); }
        else if (m.isNoteOff()) { e.type = MidiEvent::NoteOff; e.note = m.getNoteNumber(); }
        else if (m.isPitchWheel()) { e.type = MidiEvent::Bend; e.value = (float) (m.getPitchWheelValue() - 8192) / 8192.0f; }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) e.type = MidiEvent::AllOff;
        else continue;
        if (events.size() < events.capacity()) events.push_back (e);
    }
    midi.clear();

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    engine.process (l, r, n, events.data(), (int) events.size());
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.copyFrom (c, 0, buffer, 0, 0, n);
}

AudioProcessorEditor* BleepCellarProcessor::createEditor() { return new BleepCellarEditor (*this); }

// ---- presets -------------------------------------------------------------------------------

int BleepCellarProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const String BleepCellarProcessor::getProgramName (int index)
{
    const auto& f = factoryPresets();
    return isPositiveAndBelow (index, (int) f.size()) ? String (f[(size_t) index].name) : String();
}

void BleepCellarProcessor::applyValues (const std::array<float, NumParams>& v)
{
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (auto* p = apvts.getParameter (defs[i].id))
            p->setValueNotifyingHost (p->convertTo0to1 (v[(size_t) i]));
}

void BleepCellarProcessor::loadFactoryPreset (int index)
{
    const auto& f = factoryPresets();
    if (! isPositiveAndBelow (index, (int) f.size())) return;
    applyValues (f[(size_t) index].values);
    currentProgram = index;
    presetName = f[(size_t) index].name;
}

File BleepCellarProcessor::userPresetFolder()
{
    return File::getSpecialLocation (File::userApplicationDataDirectory)
#if JUCE_MAC
        .getChildFile ("Application Support")
#endif
        .getChildFile ("Bleep Cellar").getChildFile ("Presets");
}

Array<File> BleepCellarProcessor::userPresets() const
{
    auto files = userPresetFolder().findChildFiles (File::findFiles, false, "*.bcpreset");
    files.sort();
    return files;
}

ValueTree BleepCellarProcessor::presetTree (const String& name) const
{
    ValueTree t ("BleepCellarPreset");
    t.setProperty ("name", name, nullptr);
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i) t.setProperty (defs[i].id, raw[(size_t) i]->load(), nullptr);
    return t;
}

void BleepCellarProcessor::applyPresetTree (const ValueTree& t)
{
    auto v = defaultValues();
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (t.hasProperty (defs[i].id)) v[(size_t) i] = jlimit (defs[i].min, defs[i].max, (float) t[defs[i].id]);
    applyValues (v);
}

bool BleepCellarProcessor::saveUserPreset (const String& name)
{
    const auto clean = File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    auto folder = userPresetFolder();
    if (! folder.createDirectory()) return false;
    auto xml = presetTree (clean).createXml();
    if (xml == nullptr || ! xml->writeTo (folder.getChildFile (clean + ".bcpreset"))) return false;
    presetName = clean; currentProgram = -1;
    return true;
}

bool BleepCellarProcessor::loadUserPreset (const File& f)
{
    auto xml = parseXML (f);
    if (xml == nullptr || ! xml->hasTagName ("BleepCellarPreset")) return false;
    applyPresetTree (ValueTree::fromXml (*xml));
    presetName = f.getFileNameWithoutExtension(); currentProgram = -1;
    return true;
}

void BleepCellarProcessor::stepPreset (int delta)
{
    const int nf = getNumPrograms();
    const auto users = userPresets();
    const int total = nf + users.size();
    int cur = currentProgram;
    if (cur < 0) { cur = nf; for (int i = 0; i < users.size(); ++i) if (users[i].getFileNameWithoutExtension() == presetName) cur = nf + i; }
    const int next = ((cur + delta) % total + total) % total;
    if (next < nf) loadFactoryPreset (next);
    else loadUserPreset (users[next - nf]);
}

// ---- state ---------------------------------------------------------------------------------

void BleepCellarProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    ValueTree root (idState);
    root.setProperty (idTheme, themeIndex, nullptr);
    root.setProperty (idScale, uiScale, nullptr);
    root.setProperty (idPreset, presetName, nullptr);
    root.setProperty (idProgram, currentProgram, nullptr);
    root.addChild (state, -1, nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, destData);
}

void BleepCellarProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto root = ValueTree::fromXml (*xml);
    if (! root.hasType (idState)) return;
    auto params = root.getChildWithName (apvts.state.getType());
    if (params.isValid()) apvts.replaceState (params);
    themeIndex = jlimit (0, (int) themes().size() - 1, (int) root.getProperty (idTheme, 0));
    uiScale = jlimit (0.75f, 1.5f, (float) root.getProperty (idScale, 1.0f));
    presetName = root.getProperty (idPreset, presetName).toString();
    currentProgram = (int) root.getProperty (idProgram, -1);
}
} // namespace bc

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new bc::BleepCellarProcessor(); }
