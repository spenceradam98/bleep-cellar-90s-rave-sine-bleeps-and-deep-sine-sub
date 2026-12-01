#include "Themes.h"

using namespace juce;

namespace bc
{
const std::vector<Theme>& themes()
{
    static const std::vector<Theme> list = []
    {
        std::vector<Theme> v;
        Theme t;

        // Cellar: dark brick, rubber knobs, green bleeps and a red sub
        t = {};
        t.name = "Cellar";
        t.bgTop = Colour (0xff1d1714); t.bgBottom = Colour (0xff0d0a09);
        t.panel = Colour (0xe0141414); t.panelEdge = Colour (0xff3a332e);
        t.text = Colour (0xffe9e4dc); t.textDim = Colour (0xff8e857b);
        t.accent = Colour (0xff3dff7a); t.accent2 = Colour (0xffff3d3d);
        t.knobFace = Colour (0xff2a2a2a); t.knobRim = Colour (0xff0a0a0a); t.track = Colour (0xff2c2c2c);
        t.scopeBg = Colour (0xff050806); t.scope = Colour (0xff3dff7a);
        t.knobStyle = 0; t.texture = 1; t.corner = 6.0f;
        v.push_back (t);

        // Test Card: light grey studio card with colour bars, flat white caps
        t = {};
        t.name = "Test Card";
        t.bgTop = Colour (0xffcfd2d4); t.bgBottom = Colour (0xffa9adb1);
        t.panel = Colour (0xf5f4f4f2); t.panelEdge = Colour (0xff1c1c1c);
        t.text = Colour (0xff141414); t.textDim = Colour (0xff5d6166);
        t.accent = Colour (0xff1f5fd6); t.accent2 = Colour (0xffd62a1f);
        t.knobFace = Colour (0xffffffff); t.knobRim = Colour (0xff141414); t.track = Colour (0x26000000);
        t.scopeBg = Colour (0xff141414); t.scope = Colour (0xfff2f2f2);
        t.knobStyle = 1; t.texture = 2; t.corner = 2.0f;
        v.push_back (t);

        // Phosphor: a black CRT, scan lines and a grid, LED segment rings in amber
        t = {};
        t.name = "Phosphor";
        t.bgTop = Colour (0xff040604); t.bgBottom = Colour (0xff000000);
        t.panel = Colour (0xd0081008); t.panelEdge = Colour (0xff1f4a2a);
        t.text = Colour (0xffffc860); t.textDim = Colour (0xff8a7040);
        t.accent = Colour (0xffffb028); t.accent2 = Colour (0xff43ff9a);
        t.knobFace = Colour (0xff101810); t.knobRim = Colour (0xff1f4a2a); t.track = Colour (0xff1a2418);
        t.scopeBg = Colour (0xff000000); t.scope = Colour (0xff43ff9a);
        t.knobStyle = 2; t.texture = 3; t.corner = 0.0f;
        v.push_back (t);

        // White Label: plain record-label paper and black ink
        t = {};
        t.name = "White Label";
        t.bgTop = Colour (0xfff3efe4); t.bgBottom = Colour (0xffe6e0d0);
        t.panel = Colour (0x00000000); t.panelEdge = Colour (0xff1a1a1a);
        t.text = Colour (0xff111111); t.textDim = Colour (0xff6b665c);
        t.accent = Colour (0xff111111); t.accent2 = Colour (0xff111111);
        t.knobFace = Colour (0xfff3efe4); t.knobRim = Colour (0xff111111); t.track = Colour (0x33111111);
        t.scopeBg = Colour (0xfffaf7ef); t.scope = Colour (0xff111111);
        t.knobStyle = 3; t.texture = 4; t.corner = 14.0f;
        v.push_back (t);
        return v;
    }();
    return list;
}

CellarLookAndFeel::CellarLookAndFeel() { setTheme (themes().front()); }

void CellarLookAndFeel::setTheme (const Theme& th)
{
    t = th;
    const bool light = t.bgTop.getPerceivedBrightness() > 0.55f;
    const auto popupBg = light ? Colour (0xfffbfaf7) : t.bgTop.brighter (0.1f).withAlpha (1.0f);
    const auto popupText = light ? t.text : Colour (0xfff2f2f2);
    setColour (ComboBox::backgroundColourId, Colours::transparentBlack);
    setColour (ComboBox::textColourId, t.text);
    setColour (ComboBox::outlineColourId, t.panelEdge);
    setColour (ComboBox::arrowColourId, t.textDim);
    setColour (PopupMenu::backgroundColourId, popupBg);
    setColour (PopupMenu::textColourId, popupText);
    setColour (PopupMenu::headerTextColourId, t.accent);
    setColour (PopupMenu::highlightedBackgroundColourId, t.accent.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, light ? Colours::black : Colours::white);
    setColour (TextButton::textColourOffId, t.text);
    setColour (TextButton::textColourOnId, t.text);
    setColour (TextButton::buttonColourId, Colours::transparentBlack);
    setColour (Label::textColourId, t.text);
    setColour (Slider::textBoxTextColourId, t.text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (TextEditor::backgroundColourId, popupBg);
    setColour (TextEditor::textColourId, popupText);
    setColour (TextEditor::outlineColourId, t.panelEdge);
    setColour (TextEditor::highlightColourId, t.accent.withAlpha (0.35f));
    setColour (CaretComponent::caretColourId, t.accent);
    setColour (AlertWindow::backgroundColourId, popupBg);
    setColour (AlertWindow::textColourId, popupText);
    setColour (TooltipWindow::backgroundColourId, popupBg);
    setColour (TooltipWindow::textColourId, popupText);
    setColour (TooltipWindow::outlineColourId, t.panelEdge);
}

void CellarLookAndFeel::paintBackdrop (Graphics& g, int w, int h) const
{
    g.setGradientFill (ColourGradient (t.bgTop, 0, 0, t.bgBottom, 0, (float) h, false));
    g.fillAll();
    Random rnd (11);
    switch (t.texture)
    {
        case 1:   // brick wall, offset courses, a damp glow at the bottom
        {
            const int bw = 64, bh = 22;
            for (int row = 0, y = 0; y < h; ++row, y += bh)
                for (int x = (row % 2) ? -bw / 2 : 0; x < w; x += bw)
                {
                    g.setColour (Colour (0xff6a3324).withAlpha (0.10f + 0.10f * rnd.nextFloat()));
                    g.fillRect (x + 2, y + 2, bw - 4, bh - 4);
                }
            g.setGradientFill (ColourGradient (t.accent.withAlpha (0.07f), w * 0.5f, (float) h, t.accent.withAlpha (0.0f), w * 0.5f, h - 260.0f, false));
            g.fillAll();
            break;
        }
        case 2:   // colour bars along the top, a thin centre cross
        {
            const Colour bars[] = { Colour (0xffc0c0c0), Colour (0xffc0c000), Colour (0xff00c0c0), Colour (0xff00c000),
                                    Colour (0xffc000c0), Colour (0xffc00000), Colour (0xff0000c0) };
            const float bwid = w / 7.0f;
            for (int i = 0; i < 7; ++i) { g.setColour (bars[i]); g.fillRect (i * bwid, 0.0f, bwid + 1, 6.0f); }
            g.setColour (Colours::black.withAlpha (0.06f));
            for (int x = 0; x < w; x += 40) g.drawVerticalLine (x, 0, (float) h);
            for (int y = 0; y < h; y += 40) g.drawHorizontalLine (y, 0, (float) w);
            break;
        }
        case 3:   // CRT: scope grid and scan lines, vignette
        {
            g.setColour (t.accent2.withAlpha (0.05f));
            for (int x = 0; x < w; x += 25) g.drawVerticalLine (x, 0, (float) h);
            for (int y = 0; y < h; y += 25) g.drawHorizontalLine (y, 0, (float) w);
            g.setColour (Colours::black.withAlpha (0.35f));
            for (int y = 0; y < h; y += 3) g.drawHorizontalLine (y, 0, (float) w);
            g.setGradientFill (ColourGradient (Colours::transparentBlack, w * 0.5f, h * 0.5f, Colours::black.withAlpha (0.6f), 0, 0, true));
            g.fillAll();
            break;
        }
        case 4:   // record label: concentric rings around a spindle hole, off the right edge
        {
            const float cx = w * 0.82f, cy = h * 0.42f;
            for (int i = 0; i < 18; ++i)
            {
                const float r = 40.0f + i * 22.0f;
                g.setColour (t.text.withAlpha (i % 6 == 0 ? 0.08f : 0.035f));
                g.drawEllipse (cx - r, cy - r, r * 2, r * 2, i % 6 == 0 ? 1.6f : 0.8f);
            }
            g.setColour (t.text.withAlpha (0.08f));
            g.fillEllipse (cx - 9, cy - 9, 18, 18);
            for (int i = 0; i < w * h / 500; ++i)   // paper fibres
            {
                g.setColour (t.text.withAlpha (0.015f + 0.02f * rnd.nextFloat()));
                const float x = rnd.nextFloat() * w, y = rnd.nextFloat() * h;
                g.drawLine (x, y, x + 3 + rnd.nextFloat() * 6, y + rnd.nextFloat() * 2 - 1, 0.6f);
            }
            break;
        }
        default: break;
    }
}

void CellarLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float d = jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = d * 0.5f;
    const float angle = start + pos * (end - start);
    const bool bipolar = s.getProperties()["bipolar"];
    const bool sub = s.getProperties()["sub"];
    const float from = bipolar ? (start + end) * 0.5f : start;
    const auto acc = ! s.isEnabled() ? t.textDim : sub ? t.accent2 : t.accent;
    auto arc = [&] (float rad, float a0, float a1, Colour col, float thick)
    {
        Path p;
        p.addCentredArc (c.x, c.y, rad, rad, 0.0f, jmin (a0, a1), jmax (a0, a1), true);
        g.setColour (col);
        g.strokePath (p, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::butt));
    };

    switch (t.knobStyle)
    {
        case 1:   // test card: flat white cap, black ring, black pointer, value arc outside
        {
            arc (r - 2, start, end, t.track, 3.0f);
            arc (r - 2, from, angle, acc, 3.0f);
            auto face = Rectangle<float> (d * 0.66f, d * 0.66f).withCentre (c);
            g.setColour (t.knobFace); g.fillEllipse (face);
            g.setColour (t.knobRim); g.drawEllipse (face, 1.5f);
            g.drawLine (Line<float> (c, c.getPointOnCircumference (d * 0.33f, angle)), 2.5f);
            break;
        }
        case 2:   // phosphor: ring of LED segments, small dark cap
        {
            const int segs = 21;
            for (int i = 0; i < segs; ++i)
            {
                const float a = start + (end - start) * (i + 0.5f) / segs;
                const bool lit = bipolar ? (a >= jmin (from, angle) && a <= jmax (from, angle)) : a <= angle;
                g.setColour (lit ? acc : t.track);
                g.drawLine (Line<float> (c.getPointOnCircumference (r - 7, a), c.getPointOnCircumference (r - 1, a)), 2.6f);
            }
            auto face = Rectangle<float> (d * 0.5f, d * 0.5f).withCentre (c);
            g.setColour (t.knobFace); g.fillEllipse (face);
            g.setColour (t.knobRim); g.drawEllipse (face, 1.2f);
            g.setColour (acc);
            g.fillEllipse (Rectangle<float> (3.5f, 3.5f).withCentre (c.getPointOnCircumference (d * 0.17f, angle)));
            break;
        }
        case 3:   // white label: thin ink circle, tick marks, line pointer
        {
            for (int i = 0; i <= 10; ++i)
            {
                const float a = start + (end - start) * i / 10.0f;
                g.setColour (t.text.withAlpha (i % 5 == 0 ? 0.8f : 0.35f));
                g.drawLine (Line<float> (c.getPointOnCircumference (r - 1, a), c.getPointOnCircumference (r - (i % 5 == 0 ? 6.0f : 4.0f), a)), 1.0f);
            }
            auto face = Rectangle<float> (d * 0.6f, d * 0.6f).withCentre (c);
            g.setColour (t.knobRim); g.drawEllipse (face, 1.2f);
            g.drawLine (Line<float> (c.getPointOnCircumference (d * 0.06f, angle), c.getPointOnCircumference (d * 0.3f, angle)), 2.0f);
            g.fillEllipse (Rectangle<float> (4, 4).withCentre (c));
            break;
        }
        default:  // cellar: black rubber knob with a lit dot, a thin glowing arc
        {
            arc (r - 3, start, end, t.track, 3.0f);
            if (s.isEnabled()) arc (r - 3, from, angle, acc.withAlpha (0.22f), 8.0f);
            arc (r - 3, from, angle, acc, 2.5f);
            auto face = Rectangle<float> (d * 0.64f, d * 0.64f).withCentre (c);
            g.setColour (Colours::black.withAlpha (0.6f)); g.fillEllipse (face.translated (0, 2.5f));
            g.setGradientFill (ColourGradient (t.knobFace.brighter (0.4f), face.getX(), face.getY(), t.knobRim, face.getRight(), face.getBottom(), false));
            g.fillEllipse (face);
            const auto dot = c.getPointOnCircumference (d * 0.22f, angle);
            g.setColour (acc.withAlpha (0.3f)); g.fillEllipse (Rectangle<float> (9, 9).withCentre (dot));
            g.setColour (acc); g.fillEllipse (Rectangle<float> (4.5f, 4.5f).withCentre (dot));
            break;
        }
    }
}

void CellarLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const auto col = b.getProperties()["sub"] ? t.accent2 : t.accent;
    const float h = jmin (r.getHeight(), 16.0f);
    auto led = Rectangle<float> (h - 4, h - 4).withPosition (r.getX() + 2, r.getCentreY() - (h - 4) * 0.5f);
    if (on && t.knobStyle != 3) { g.setColour (col.withAlpha (0.3f)); g.fillEllipse (led.expanded (3)); }
    g.setColour (on ? col : t.track);
    if (t.knobStyle == 1 || t.knobStyle == 2) g.fillRect (led); else g.fillEllipse (led);
    g.setColour (t.panelEdge.withAlpha (highlighted ? 1.0f : 0.7f));
    if (t.knobStyle == 1 || t.knobStyle == 2) g.drawRect (led, 1.0f); else g.drawEllipse (led, 1.0f);
    g.setColour (t.text);
    g.setFont (Font (FontOptions (12.0f, Font::bold)));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (h + 4).toNearestInt(), Justification::centredLeft);
}

void CellarLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    auto fill = t.panel.getAlpha() > 0 ? t.panel.withAlpha (1.0f) : t.bgTop;
    if (down) fill = fill.darker (0.15f); else if (highlighted) fill = fill.brighter (0.08f);
    const float cr = jmin (t.corner, r.getHeight() * 0.5f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, cr);
    g.setColour (highlighted ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (r, cr, 1.2f);
}

void CellarLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    const float cr = jmin (t.corner * 0.6f, r.getHeight() * 0.5f);
    auto fill = t.panel.getAlpha() > 0 ? t.panel.withAlpha (1.0f) : t.bgTop;
    g.setColour (fill.brighter (box.isMouseOver() ? 0.08f : 0.02f));
    g.fillRoundedRectangle (r, cr);
    g.setColour (t.panelEdge);
    g.drawRoundedRectangle (r, cr, 1.0f);
    Path arrow;
    const float ax = (float) w - 11.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (t.textDim);
    g.fillPath (arrow);
}

Font CellarLookAndFeel::getComboBoxFont (ComboBox&) { return Font (FontOptions (12.5f)); }
Font CellarLookAndFeel::getTextButtonFont (TextButton&, int h) { return Font (FontOptions (jmin (14.0f, (float) h * 0.55f), Font::bold)); }
Font CellarLookAndFeel::getPopupMenuFont() { return Font (FontOptions (14.0f)); }
Font CellarLookAndFeel::getLabelFont (Label& l) { return Font (FontOptions ((float) jmin (14, l.getHeight() - 4), Font::bold)); }
} // namespace bc
