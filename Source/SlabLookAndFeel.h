#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>

// SLAB-9 by NONGNINE - vintage console look.
namespace slab::col
{
    inline const juce::Colour panel   { 0xffcfc6a8 };   // aged cream
    inline const juce::Colour panelDk { 0xffbbb190 };
    inline const juce::Colour ink     { 0xff2b2621 };
    inline const juce::Colour header  { 0xff25201b };
    inline const juce::Colour cream   { 0xffece3c6 };
    inline const juce::Colour sand    { 0xff9c8a62 };

    inline const juce::Colour red     { 0xffb5372b };
    inline const juce::Colour orange  { 0xffd0802a };
    inline const juce::Colour yellow  { 0xffd9b43c };
    inline const juce::Colour green   { 0xff557f4f };
    inline const juce::Colour blue    { 0xff3f6c8f };
    inline const juce::Colour black   { 0xff2a2724 };
    inline const juce::Colour brown   { 0xff7a5a3a };
}

class SlabLook : public juce::LookAndFeel_V4
{
public:
    SlabLook()
    {
        bebasFace  = juce::Typeface::createSystemTypefaceFor (BinaryData::BebasNeueRegular_ttf,
                                                              BinaryData::BebasNeueRegular_ttfSize);
        barlowFace = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedMedium_ttf,
                                                              BinaryData::BarlowCondensedMedium_ttfSize);

        using namespace slab::col;
        setColour (juce::ComboBox::textColourId,               cream);
        setColour (juce::PopupMenu::backgroundColourId,        juce::Colour (0xff2a251f));
        setColour (juce::PopupMenu::textColourId,              cream);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, orange.darker (0.2f));
        setColour (juce::PopupMenu::highlightedTextColourId,   ink);
        setColour (juce::TextButton::buttonColourId,           juce::Colour (0xff3a332b));
        setColour (juce::TextButton::buttonOnColourId,         orange);
        setColour (juce::TextButton::textColourOffId,          cream);
        setColour (juce::TextButton::textColourOnId,           ink);
    }

    juce::Font bebas (float h, float kern = 0.06f) const
    {
        juce::Font f { juce::FontOptions (bebasFace) };
        f.setHeight (h);
        f.setExtraKerningFactor (kern);
        return f;
    }

    juce::Font barlow (float h, float kern = 0.02f) const
    {
        juce::Font f { juce::FontOptions (barlowFace) };
        f.setHeight (h);
        f.setExtraKerningFactor (kern);
        return f;
    }

    juce::Font getLabelFont (juce::Label&) override                          { return barlow (15.f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override                    { return barlow (20.f, 0.06f); }
    juce::Font getPopupMenuFont() override                                   { return barlow (19.f, 0.05f); }
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return bebas (juce::jmin (24.f, (float) buttonHeight * 0.66f), 0.08f);
    }

    //==========================================================================
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider& s) override
    {
        using namespace slab::col;
        const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float angle = a0 + pos * (a1 - a0);
        const juce::Colour capCol = s.findColour (juce::Slider::rotarySliderFillColourId);

        // scale ticks
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.f;
            const float sn = std::sin (a), cs = -std::cos (a);
            const bool major = (i % 5 == 0);
            const float r0 = R * 0.80f, r1 = R * (major ? 0.99f : 0.91f);
            g.setColour (ink.withAlpha (0.8f));
            g.drawLine (c.x + sn * r0, c.y + cs * r0, c.x + sn * r1, c.y + cs * r1, major ? 1.9f : 1.1f);
        }

        // drop shadow
        const float rs = R * 0.70f, rc = R * 0.50f;
        g.setColour (juce::Colours::black.withAlpha (0.38f));
        g.fillEllipse (juce::Rectangle<float> (rs * 2.f, rs * 2.f).withCentre (c.translated (1.5f, 3.f)));

        // skirt
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4d463d), c.x - rs * 0.5f, c.y - rs * 0.7f,
                                                 juce::Colour (0xff16130f), c.x + rs * 0.6f, c.y + rs * 0.9f, false));
        g.fillEllipse (juce::Rectangle<float> (rs * 2.f, rs * 2.f).withCentre (c));

        // knurling
        g.setColour (cream.withAlpha (0.20f));
        for (int i = 0; i < 40; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 40.f;
            const float sn = std::sin (a), cs = -std::cos (a);
            g.drawLine (c.x + sn * rs * 0.87f, c.y + cs * rs * 0.87f, c.x + sn * rs * 0.98f, c.y + cs * rs * 0.98f, 1.0f);
        }

        // cap
        g.setGradientFill (juce::ColourGradient (capCol.brighter (0.35f), c.x - rc * 0.6f, c.y - rc * 0.8f,
                                                 capCol.darker (0.55f),   c.x + rc * 0.7f, c.y + rc * 0.9f, false));
        g.fillEllipse (juce::Rectangle<float> (rc * 2.f, rc * 2.f).withCentre (c));
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (juce::Rectangle<float> (rc * 2.f, rc * 2.f).withCentre (c), 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.fillEllipse (juce::Rectangle<float> (rc * 1.1f, rc * 0.7f).withCentre (c.translated (-rc * 0.15f, -rc * 0.45f)));

        // pointer
        const float sn = std::sin (angle), cs = -std::cos (angle);
        juce::Line<float> ln (c.x + sn * rc * 0.18f, c.y + cs * rc * 0.18f, c.x + sn * rc * 0.95f, c.y + cs * rc * 0.95f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawLine (ln.getStartX() + 0.8f, ln.getStartY() + 1.2f, ln.getEndX() + 0.8f, ln.getEndY() + 1.2f, 2.8f);
        g.setColour (cream);
        g.drawLine (ln, 2.6f);
    }

    //==========================================================================
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        using namespace slab::col;
        auto r = juce::Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (0.5f);
        g.setColour (juce::Colour (0xff17130f));
        g.fillRoundedRectangle (r, 3.f);
        g.setColour (brown);
        g.drawRoundedRectangle (r, 3.f, 1.3f);

        juce::Path p;
        const float ax = (float) w - 18.f, ay = (float) h * 0.5f;
        p.addTriangle (ax - 5.f, ay - 3.f, ax + 5.f, ay - 3.f, ax, ay + 4.f);
        g.setColour (orange);
        g.fillPath (p);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (10, 1, box.getWidth() - 36, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        juce::Colour base = b.getToggleState() ? findColour (juce::TextButton::buttonOnColourId)
                                               : findColour (juce::TextButton::buttonColourId);
        if (down)      base = base.darker (0.25f);
        else if (over) base = base.brighter (0.08f);

        g.setColour (base);
        g.fillRoundedRectangle (r, 3.f);
        g.setColour (juce::Colour (0xff0e0c0a).withAlpha (0.85f));
        g.drawRoundedRectangle (r, 3.f, 1.3f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawLine (r.getX() + 3.f, r.getY() + 1.6f, r.getRight() - 3.f, r.getY() + 1.6f, 1.f);
    }

private:
    juce::Typeface::Ptr bebasFace, barlowFace;
};
