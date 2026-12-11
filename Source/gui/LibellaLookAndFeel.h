// LIBELLA look & feel: black knob caps with cream pointer, silver caps for non-programmable
// controls, rectangular panel switches with amber LEDs. Matches tools/render_gui_preview.py.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PanelLayout.h"

namespace libella::gui
{
inline juce::Colour col (unsigned int argb) { return juce::Colour ((juce::uint32) argb); }

inline juce::Font panelFont (float h, bool bold = false, float kerning = 0.0f)
{
    auto opts = juce::FontOptions (h).withKerningFactor (kerning);
    if (bold) opts = opts.withStyle ("Bold");
    return juce::Font (opts);
}

class LibellaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    LibellaLookAndFeel()
    {
        setColour (juce::BubbleComponent::backgroundColourId, col (0xff111214));
        setColour (juce::BubbleComponent::outlineColourId, col (kColLine));
        setColour (juce::TooltipWindow::textColourId, col (kColAccent));
        setColour (juce::ComboBox::backgroundColourId, col (0xff1b1c1f));
        setColour (juce::ComboBox::outlineColourId, col (kColLine));
        setColour (juce::ComboBox::textColourId, col (kColText));
        setColour (juce::ComboBox::arrowColourId, col (kColText));
        setColour (juce::PopupMenu::backgroundColourId, col (0xff1b1c1f));
        setColour (juce::PopupMenu::textColourId, col (kColText));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col (kColAccent).withAlpha (0.25f));
        setColour (juce::PopupMenu::highlightedTextColourId, col (kColText));
        setColour (juce::TextButton::buttonColourId, col (0xff1b1c1f));
        setColour (juce::TextButton::textColourOffId, col (kColText));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const bool silver = (bool) s.getProperties()["silver"];
        const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
        const float r = kKnobR;

        // drop shadow
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - r - 1 + 1.5f, c.y - r - 1 + 2.5f, 2 * r + 2, 2 * r + 2);

        // cap
        juce::ColourGradient grad = silver
            ? juce::ColourGradient (col (0xffeceef0), c.x - r * 0.3f, c.y - r * 0.4f, col (0xff7e8288), c.x + r, c.y + r, true)
            : juce::ColourGradient (col (0xff3a3c40), c.x - r * 0.3f, c.y - r * 0.4f, col (kColKnobCap), c.x + r, c.y + r, true);
        if (! silver) grad.addColour (0.55, col (0xff1c1d20));
        g.setGradientFill (grad);
        g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
        g.setColour (silver ? col (0xffd8dbde) : col (0xff5a5e64));
        g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.0f);

        // pointer
        const float a = startAngle + pos * (endAngle - startAngle);
        const juce::Point<float> p1 (c.x + 6.0f * std::sin (a), c.y - 6.0f * std::cos (a));
        const juce::Point<float> p2 (c.x + (r - 3.0f) * std::sin (a), c.y - (r - 3.0f) * std::cos (a));
        g.setColour (silver ? col (0xff222222) : col (kColText));
        g.drawLine ({ p1, p2 }, 3.0f);

        if (s.isMouseOverOrDragging())
        {
            g.setColour (col (kColAccent).withAlpha (0.35f));
            g.drawEllipse (c.x - r - 2, c.y - r - 2, 2 * r + 4, 2 * r + 4, 1.2f);
        }
    }

    juce::Font getSliderPopupFont (juce::Slider&) override { return panelFont (13.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return panelFont (12.0f); }
    juce::Font getPopupMenuFont() override { return panelFont (13.0f); }
};

// Panel switch: rectangular key with an amber LED, toggles its parameter.
class PanelSwitch : public juce::Button
{
public:
    PanelSwitch() : juce::Button ("switch") { setClickingTogglesState (true); }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat();
        const auto c = b.getCentre();
        const juce::Rectangle<float> body (c.x - kSwitchW / 2, c.y - kSwitchH / 2, kSwitchW, kSwitchH);
        g.setColour (col (0xff1a1b1e));
        g.fillRoundedRectangle (body, 4.0f);
        g.setColour (over ? col (kColAccent).withAlpha (0.5f) : col (kColLine));
        g.drawRoundedRectangle (body, 4.0f, 1.0f);
        g.setColour (down ? col (0xff35373c) : col (0xff2a2c30));
        g.fillRoundedRectangle ({ body.getX() + 4, c.y - 2, kSwitchW - 8, kSwitchH / 2 - 2 }, 3.0f);

        const juce::Point<float> led (c.x, c.y - 10);
        if (getToggleState())
        {
            juce::ColourGradient glow (col (kColAccent).withAlpha (0.9f), led.x, led.y,
                                       col (kColAccent).withAlpha (0.0f), led.x + 9, led.y, true);
            g.setGradientFill (glow);
            g.fillEllipse (led.x - 9, led.y - 9, 18, 18);
            g.setColour (col (kColAccent));
        }
        else
            g.setColour (col (0xff3b3d42));
        g.fillEllipse (led.x - 3.6f, led.y - 3.6f, 7.2f, 7.2f);
    }
};
} // namespace libella::gui
