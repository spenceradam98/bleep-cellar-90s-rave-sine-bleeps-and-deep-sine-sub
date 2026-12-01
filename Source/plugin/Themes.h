// UI themes. Each one changes the backdrop texture and the knob drawing, not only the colours.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace bc
{
struct Theme
{
    juce::String name;
    juce::Colour bgTop, bgBottom, panel, panelEdge, text, textDim;
    juce::Colour accent;    // bleeps
    juce::Colour accent2;   // sub
    juce::Colour knobFace, knobRim, track, scopeBg, scope;
    int knobStyle = 0;   // 0 rubber knob + LED dot, 1 flat test-card cap, 2 LED segment ring, 3 ink line
    int texture = 0;     // 1 brick, 2 colour bars, 3 CRT scanlines + grid, 4 record-label rings
    float corner = 6.0f;
};

const std::vector<Theme>& themes();

class CellarLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CellarLookAndFeel();
    void setTheme (const Theme&);
    const Theme& theme() const { return t; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;

    void paintBackdrop (juce::Graphics&, int w, int h) const;

private:
    Theme t;
};
} // namespace bc
