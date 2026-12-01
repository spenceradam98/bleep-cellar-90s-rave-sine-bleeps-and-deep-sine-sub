#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Themes.h"

namespace bc
{
class BleepCellarContent;

// Output waveform, stabilised on a rising zero crossing.
class Scope : public juce::Component
{
public:
    Scope (BleepCellarProcessor& p, BleepCellarContent& o) : proc (p), owner (o) {}
    void paint (juce::Graphics&) override;
private:
    BleepCellarProcessor& proc;
    BleepCellarContent& owner;
    std::array<float, 2048> buf {};
};

// The on-screen keyboard, coloured on each side of the split, with a marker at the split key.
class SplitKeyboard : public juce::MidiKeyboardComponent
{
public:
    SplitKeyboard (BleepCellarProcessor& p, BleepCellarContent& o);
    void setSplit (int key) { if (key != split) { split = key; repaint(); } }
protected:
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver, juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver, juce::Colour noteFillColour) override;
private:
    BleepCellarContent& owner;
    int split = 48;
};

class BleepCellarContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1000, H = 540;

    explicit BleepCellarContent (BleepCellarProcessor&);
    ~BleepCellarContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    const Theme& theme() const { return lnf.theme(); }
    void refreshNow() { timerCallback(); }
    std::function<void (float)> onScaleChange;

private:
    struct Knob
    {
        juce::String label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    struct Panel { juce::String title; juce::Rectangle<int> bounds; bool sub; };

    Knob& addKnob (const juce::String& label, const char* paramId, const juce::String& tip, bool sub = false);
    void addToggle (juce::ToggleButton&, const char* paramId, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>&, const juce::String& tip, bool sub);
    void placeKnobs (const std::vector<Knob*>&, juce::Rectangle<int> area);
    void applyTheme (int index);
    void showPresetMenu();
    void savePresetDialog();
    void timerCallback() override;
    Knob* knob (const juce::String& label);

    BleepCellarProcessor& proc;
    CellarLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Panel> panels;
    Scope scope;
    SplitKeyboard keyboard;

    juce::ComboBox waveBox, themeBox, scaleBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAtt;
    juce::ToggleButton monoToggle { "MONO" }, testToggle { "ON" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAtt, testAtt;
    juce::TextButton presetButton, prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };

    juce::Image background;
    juce::String shownPreset;
    int shownBleeps = -1, shownSubs = -1;
    std::unique_ptr<juce::AlertWindow> saveWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BleepCellarContent)
};

class BleepCellarEditor : public juce::AudioProcessorEditor
{
public:
    explicit BleepCellarEditor (BleepCellarProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    BleepCellarContent& getContent() { return content; }
    void setScale (float s);

private:
    BleepCellarProcessor& proc;
    BleepCellarContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BleepCellarEditor)
};
} // namespace bc
