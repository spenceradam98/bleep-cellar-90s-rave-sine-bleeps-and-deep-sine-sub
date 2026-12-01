#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

namespace bc
{
// ---- Scope -------------------------------------------------------------------------------------

void Scope::paint (Graphics& g)
{
    const auto& t = owner.theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (t.scopeBg);
    g.fillRoundedRectangle (r, t.corner * 0.6f);
    g.setColour (t.scope.withAlpha (0.12f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (r.getHeight() * i / 4), 4.0f, r.getWidth() - 4);

    proc.getEngine().copyScope (buf.data(), (int) buf.size());
    const int show = 1000;
    int start = (int) buf.size() - show - 1;
    for (int i = start; i > 1; --i)
        if (buf[(size_t) i - 1] < 0 && buf[(size_t) i] >= 0) { start = i; break; }
    float pk = 0.05f;
    for (int i = 0; i < show; ++i) pk = jmax (pk, std::abs (buf[(size_t) (start + i)]));
    Path p;
    for (int i = 0; i < show; ++i)
    {
        const float x = r.getX() + 4 + (r.getWidth() - 8) * i / (float) (show - 1);
        const float y = r.getCentreY() - buf[(size_t) (start + i)] / pk * r.getHeight() * 0.42f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    if (t.knobStyle != 3) { g.setColour (t.scope.withAlpha (0.25f)); g.strokePath (p, PathStrokeType (4.0f)); }
    g.setColour (t.scope);
    g.strokePath (p, PathStrokeType (1.5f));
}

// ---- SplitKeyboard -----------------------------------------------------------------------------

SplitKeyboard::SplitKeyboard (BleepCellarProcessor& p, BleepCellarContent& o)
    : MidiKeyboardComponent (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard), owner (o)
{
    setAvailableRange (24, 96);
    setLowestVisibleKey (24);
    setOctaveForMiddleC (4);
}

void SplitKeyboard::drawWhiteNote (int note, Graphics& g, Rectangle<float> area, bool isDown, bool isOver, Colour lineColour, Colour)
{
    const auto& t = owner.theme();
    const bool sub = note < split;
    const auto part = sub ? t.accent2 : t.accent;
    g.setColour (Colour (0xfff4f1ea));
    g.fillRect (area);
    g.setColour (part.withAlpha (0.16f));
    g.fillRect (area.withTrimmedTop (area.getHeight() * 0.78f));
    if (isDown) { g.setColour (part.withAlpha (0.7f)); g.fillRect (area); }
    else if (isOver) { g.setColour (part.withAlpha (0.2f)); g.fillRect (area); }
    g.setColour (lineColour);
    g.fillRect (area.withWidth (1.0f));
    if (note == split)
    {
        g.setColour (t.text.getPerceivedBrightness() < 0.5f ? Colours::black : t.accent);
        g.fillRect (area.withWidth (3.0f));
    }
    if (note % 12 == 0)
    {
        g.setColour (Colour (0xff777777));
        g.setFont (Font (FontOptions (10.0f)));
        g.drawText (MidiMessage::getMidiNoteName (note, true, true, 4), area.withTrimmedBottom (3).toNearestInt(), Justification::centredBottom);
    }
}

void SplitKeyboard::drawBlackNote (int note, Graphics& g, Rectangle<float> area, bool isDown, bool isOver, Colour)
{
    const auto& t = owner.theme();
    const auto part = note < split ? t.accent2 : t.accent;
    g.setColour (Colour (0xff1a1a1a));
    g.fillRect (area);
    if (isDown) { g.setColour (part.withAlpha (0.8f)); g.fillRect (area); }
    else if (isOver) { g.setColour (part.withAlpha (0.3f)); g.fillRect (area); }
    g.setColour (part.withAlpha (0.55f));
    g.fillRect (area.reduced (area.getWidth() * 0.2f, 0).withTrimmedTop (area.getHeight() - 4).translated (0, -2));
}

// ---- Content ---------------------------------------------------------------------------------

BleepCellarContent::BleepCellarContent (BleepCellarProcessor& p)
    : proc (p), scope (p, *this), keyboard (p, *this)
{
    setLookAndFeel (&lnf);

    addKnob ("WIDTH", "bleep_pw", "Pulse width, used when Bleep Wave is Pulse. Narrow is thin and nasal.");
    addKnob ("DECAY", "bleep_decay", "How long each bleep rings. Short for ticks, long for tones.");
    addKnob ("BLIP", "blip_amt", "The tiny pitch blip: each bleep starts this many semitones high and falls onto the note.");
    addKnob ("TIME", "blip_time", "How fast the blip falls onto the note.");
    addKnob ("CLICK", "click", "A very short tick on the front edge of each bleep.");
    addKnob ("OCTAVE", "bleep_octave", "Transposes the bleeps by octaves.");
    addKnob ("DETUNE", "detune", "Adds a second, detuned oscillator to the bleeps, spread left and right. The sub is never detuned.");
    addKnob ("LEVEL", "bleep_level", "Bleep level.");

    addKnob ("LEVEL", "sub_level", "Sub level.", true);
    addKnob ("DECAY", "sub_decay", "How long the sub rings while the key is held. Turn fully up to hold.", true);
    addKnob ("PUSH", "sub_push", "Speaker push: soft clipping on the sub so it reads on small speakers and pushes the cones.", true);
    addKnob ("OCTAVE", "sub_octave", "Transposes the sub by octaves.", true);

    addKnob ("DEPTH", "dive_depth", "How far test-tone notes dive, in semitones.");
    addKnob ("TIME", "dive_time", "How long the dive takes.");

    addKnob ("SPLIT", "split_key", "Split key. Notes below it play the sub; this key and above play the bleeps.");
    addKnob ("BEND", "bend_range", "Pitch wheel range in semitones.");
    addKnob ("OUTPUT", "output", "Output level.").slider.getProperties().set ("bipolar", true);

    if (auto* ch = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("bleep_wave"))) waveBox.addItemList (ch->choices, 1);
    waveBox.setTooltip ("Bleep wave: pure sine, square, or pulse (set its width with WIDTH).");
    addAndMakeVisible (waveBox);
    waveAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "bleep_wave", waveBox);

    addToggle (monoToggle, "mono_sub", monoAtt, "Mono sub: one sub note at a time, a new note cuts the last one. Off: 4 sub voices.", true);
    addToggle (testToggle, "test_tone", testAtt, "Test-tone mode: notes hold while the key is down and dive slowly in pitch, for warning tones and intro drones.", false);

    addAndMakeVisible (scope);
    keyboard.setKeyWidth ((W - 32) / 43.0f);
    addAndMakeVisible (keyboard);

    addAndMakeVisible (presetButton);
    presetButton.onClick = [this] { showPresetMenu(); };
    presetButton.setTooltip ("Presets");
    for (auto* b : { &prevButton, &nextButton, &saveButton }) addAndMakeVisible (*b);
    prevButton.onClick = [this] { proc.stepPreset (-1); };
    nextButton.onClick = [this] { proc.stepPreset (1); };
    saveButton.onClick = [this] { savePresetDialog(); };

    for (size_t i = 0; i < themes().size(); ++i) themeBox.addItem (themes()[i].name, (int) i + 1);
    themeBox.onChange = [this] { applyTheme (themeBox.getSelectedItemIndex()); };
    addAndMakeVisible (themeBox);
    themeBox.setTooltip ("UI theme");
    const float scales[] = { 0.75f, 1.0f, 1.25f, 1.5f };
    for (int i = 0; i < 4; ++i) scaleBox.addItem (String (roundToInt (scales[i] * 100)) + "%", i + 1);
    scaleBox.setSelectedItemIndex (proc.uiScale < 0.9f ? 0 : proc.uiScale < 1.1f ? 1 : proc.uiScale < 1.4f ? 2 : 3, dontSendNotification);
    scaleBox.onChange = [this, scales]
    {
        proc.uiScale = scales[jlimit (0, 3, scaleBox.getSelectedItemIndex())];
        if (onScaleChange) onScaleChange (proc.uiScale);
    };
    addAndMakeVisible (scaleBox);
    scaleBox.setTooltip ("UI size");

    themeBox.setSelectedItemIndex (jlimit (0, (int) themes().size() - 1, proc.themeIndex), dontSendNotification);
    applyTheme (themeBox.getSelectedItemIndex());
    setSize (W, H);
    startTimerHz (30);
}

BleepCellarContent::~BleepCellarContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

BleepCellarContent::Knob& BleepCellarContent::addKnob (const String& label, const char* paramId, const String& tip, bool sub)
{
    auto k = std::make_unique<Knob>();
    k->label = label;
    k->slider.setName (paramId);
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
    k->slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    k->slider.setTooltip (tip);
    k->slider.getProperties().set ("sub", sub);
    addAndMakeVisible (k->slider);
    k->attach = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k->slider);
    if (auto* p = proc.apvts.getParameter (paramId))
        k->slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    knobs.push_back (std::move (k));
    return *knobs.back();
}

BleepCellarContent::Knob* BleepCellarContent::knob (const String& paramId)
{
    for (auto& k : knobs) if (k->slider.getName() == paramId) return k.get();
    jassertfalse;
    return nullptr;
}

void BleepCellarContent::addToggle (ToggleButton& b, const char* paramId, std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment>& att, const String& tip, bool sub)
{
    b.setTooltip (tip);
    b.getProperties().set ("sub", sub);
    addAndMakeVisible (b);
    att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, paramId, b);
}

void BleepCellarContent::placeKnobs (const std::vector<Knob*>& list, Rectangle<int> area)
{
    const int n = (int) list.size();
    const int w = area.getWidth() / jmax (1, n);
    for (int i = 0; i < n; ++i)
        list[(size_t) i]->slider.setBounds (Rectangle<int> (area.getX() + i * w, area.getY() + 16, w, area.getHeight() - 16).reduced (4, 0));
}

void BleepCellarContent::resized()
{
    panels.clear();
    auto panel = [this] (const String& title, int x, int y, int w, int h, bool sub)
    {
        panels.push_back ({ title, { x, y, w, h }, sub });
        return Rectangle<int> (x + 10, y + 26, w - 20, h - 34);
    };

    // header
    prevButton.setBounds (394, 16, 32, 32);
    presetButton.setBounds (430, 16, 230, 32);
    nextButton.setBounds (664, 16, 32, 32);
    saveButton.setBounds (702, 16, 60, 32);
    themeBox.setBounds (W - 228, 20, 124, 26);
    scaleBox.setBounds (W - 96, 20, 80, 26);

    const int knobH = 108;
    auto bl = panel ("BLEEPS", 16, 70, 700, 150, false);
    waveBox.setBounds (bl.getRight() - 120, 74, 120, 20);
    placeKnobs ({ knob ("bleep_pw"), knob ("bleep_decay"), knob ("blip_amt"), knob ("blip_time"), knob ("click"),
                  knob ("bleep_octave"), knob ("detune"), knob ("bleep_level") }, bl.withHeight (knobH));
    auto sc = panel ("SCOPE", 728, 70, 256, 150, false);
    scope.setBounds (sc.withTrimmedTop (2));

    auto sub = panel ("SUB", 16, 232, 420, 150, true);
    monoToggle.setBounds (sub.getRight() - 70, 236, 70, 18);
    placeKnobs ({ knob ("sub_level"), knob ("sub_decay"), knob ("sub_push"), knob ("sub_octave") }, sub.withHeight (knobH));
    auto tt = panel ("TEST TONE", 448, 232, 260, 150, false);
    testToggle.setBounds (tt.getRight() - 50, 236, 50, 18);
    placeKnobs ({ knob ("dive_depth"), knob ("dive_time") }, tt.withHeight (knobH));
    auto ms = panel ("MASTER", 720, 232, 264, 150, false);
    placeKnobs ({ knob ("split_key"), knob ("bend_range"), knob ("output") }, ms.withHeight (knobH));

    keyboard.setBounds (16, 394, W - 32, H - 394 - 14);
    background = {};
}

void BleepCellarContent::paint (Graphics& g)
{
    const auto& t = theme();
    if (background.isNull())
    {
        background = Image (Image::ARGB, W, H, true);
        Graphics bg (background);
        lnf.paintBackdrop (bg, W, H);
    }
    g.drawImageAt (background, 0, 0);

    // logo: a sine dot-line under the name
    g.setColour (t.text);
    g.setFont (Font (FontOptions (32.0f, Font::bold)).withExtraKerningFactor (0.04f));
    g.drawText ("BLEEP CELLAR", 18, 10, 300, 38, Justification::centredLeft);
    for (int i = 0; i < 48; ++i)
    {
        const float x = 20.0f + i * 5.0f, y = 53.0f - 4.0f * std::sin (i * 0.42f);
        g.setColour ((i < 24 ? t.accent : t.accent2).withAlpha (0.9f));
        g.fillEllipse (x, y, 2.4f, 2.4f);
    }

    // activity lamps
    auto lamp = [&] (int x, const String& name, bool lit, Colour c)
    {
        auto r = Rectangle<float> ((float) x, 26.0f, 12.0f, 12.0f);
        if (lit && t.knobStyle != 3) { g.setColour (c.withAlpha (0.35f)); g.fillEllipse (r.expanded (4)); }
        g.setColour (lit ? c : t.track);
        g.fillEllipse (r);
        g.setColour (t.panelEdge); g.drawEllipse (r, 1.0f);
        g.setColour (t.textDim);
        g.setFont (Font (FontOptions (11.0f, Font::bold)));
        g.drawText (name, x + 16, 24, 50, 16, Justification::centredLeft);
    };
    lamp (272, "BLEEP", shownBleeps > 0, t.accent);
    lamp (344, "SUB", shownSubs > 0, t.accent2);

    for (const auto& p : panels)
    {
        auto r = p.bounds.toFloat();
        if (t.panel.getAlpha() > 0)
        {
            g.setColour (Colours::black.withAlpha (0.2f));
            g.fillRoundedRectangle (r.translated (0, 3), t.corner);
            g.setColour (t.panel);
            g.fillRoundedRectangle (r, t.corner);
        }
        g.setColour (t.panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), t.corner, t.knobStyle == 3 ? 1.6f : 1.2f);
        g.setColour (p.sub ? t.accent2 : t.accent);
        g.setFont (Font (FontOptions (12.0f, Font::bold)).withExtraKerningFactor (0.14f));
        g.drawText (p.title, p.bounds.getX() + 12, p.bounds.getY() + 6, p.bounds.getWidth() - 24, 16, Justification::centredLeft);
    }

    g.setFont (Font (FontOptions (11.0f, Font::bold)).withExtraKerningFactor (0.08f));
    g.setColour (t.textDim);
    for (const auto& k : knobs)
    {
        auto b = k->slider.getBounds();
        g.drawText (k->label, b.getX() - 6, b.getY() - 16, b.getWidth() + 12, 14, Justification::centred);
    }
}

void BleepCellarContent::applyTheme (int index)
{
    index = jlimit (0, (int) themes().size() - 1, index);
    proc.themeIndex = index;
    lnf.setTheme (themes()[(size_t) index]);
    const auto& t = theme();
    for (auto& k : knobs)
    {
        k->slider.setColour (Slider::textBoxTextColourId, t.text);
        k->slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    }
    background = {};
    sendLookAndFeelChange();
    repaint();
}

void BleepCellarContent::showPresetMenu()
{
    PopupMenu m;
    m.addSectionHeader ("Factory");
    const auto& f = factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i) m.addItem (i + 1, f[(size_t) i].name, true, proc.getPresetName() == String (f[(size_t) i].name));
    const auto users = proc.userPresets();
    if (! users.isEmpty())
    {
        m.addSectionHeader ("User");
        for (int i = 0; i < users.size(); ++i) m.addItem (1000 + i, users[i].getFileNameWithoutExtension());
    }
    m.addSeparator();
    m.addItem (2000, "Reveal preset folder");
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (presetButton), [this, users] (int r)
    {
        if (r >= 1 && r < 1000) proc.loadFactoryPreset (r - 1);
        else if (r >= 1000 && r < 2000) proc.loadUserPreset (users[r - 1000]);
        else if (r == 2000) { auto d = BleepCellarProcessor::userPresetFolder(); d.createDirectory(); d.revealToUser(); }
    });
}

void BleepCellarContent::savePresetDialog()
{
    saveWindow = std::make_unique<AlertWindow> ("Save preset", "Name:", MessageBoxIconType::NoIcon, this);
    saveWindow->addTextEditor ("name", proc.getPresetName());
    saveWindow->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    saveWindow->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    saveWindow->enterModalState (true, ModalCallbackFunction::create ([this] (int r)
    {
        if (r == 1 && saveWindow != nullptr) proc.saveUserPreset (saveWindow->getTextEditorContents ("name"));
        saveWindow.reset();
    }), false);
}

void BleepCellarContent::timerCallback()
{
    scope.repaint();
    const auto name = proc.getPresetName();
    if (name != shownPreset) { shownPreset = name; presetButton.setButtonText (name); }
    const auto& e = proc.getEngine();
    keyboard.setSplit (e.splitKey());
    knob ("bleep_pw")->slider.setEnabled (proc.apvts.getRawParameterValue ("bleep_wave")->load() > 1.5f);
    const bool tt = proc.apvts.getRawParameterValue ("test_tone")->load() > 0.5f;
    knob ("dive_depth")->slider.setEnabled (tt);
    knob ("dive_time")->slider.setEnabled (tt);
    const int nb = e.activeBleeps(), ns = e.activeSubs();
    if ((nb > 0) != (shownBleeps > 0) || (ns > 0) != (shownSubs > 0) || shownBleeps < 0)
    {
        shownBleeps = nb; shownSubs = ns;
        repaint (270, 16, 120, 32);
    }
}

// ---- Editor ----------------------------------------------------------------------------------

BleepCellarEditor::BleepCellarEditor (BleepCellarProcessor& p) : AudioProcessorEditor (p), proc (p), content (p)
{
    addAndMakeVisible (content);
    content.onScaleChange = [this] (float s) { setScale (s); };
    setScale (proc.uiScale);
}

void BleepCellarEditor::setScale (float s)
{
    content.setTransform (AffineTransform::scale (s));
    setSize (roundToInt (BleepCellarContent::W * s), roundToInt (BleepCellarContent::H * s));
}

void BleepCellarEditor::resized() { content.setBounds (0, 0, BleepCellarContent::W, BleepCellarContent::H); }
} // namespace bc
