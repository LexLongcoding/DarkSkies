// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Theme.h"
#include "BinaryData.h"
#include <map>

namespace
{
    juce::Typeface::Ptr loadTypeface (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, static_cast<size_t> (size));
    }
}

Theme::Typefaces::Typefaces()
    : bold  (loadTypeface (BinaryData::DecuDisplayBold_ttf,  BinaryData::DecuDisplayBold_ttfSize)),
      black (loadTypeface (BinaryData::DecuDisplayBlack_ttf, BinaryData::DecuDisplayBlack_ttfSize)),
      mono  (loadTypeface (BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize))
{
}

namespace
{
    // Shared and reference-counted: lives while any editor (FontKeeper) or call holds it,
    // so nothing is left to destruct after JUCE shuts down when the plugin unloads.
    juce::SharedResourcePointer<Theme::Typefaces> typefaces() { return {}; }
}

namespace Theme
{
    juce::Font display (float height, bool black)
    {
        return juce::Font (juce::FontOptions().withTypeface (black ? typefaces()->black : typefaces()->bold)
                                              .withHeight (height).withKerningFactor (0.06f));
    }

    juce::Font mono (float height)
    {
        return juce::Font (juce::FontOptions().withTypeface (typefaces()->mono)
                                              .withHeight (height).withKerningFactor (0.06f));
    }

    namespace
    {
        // Value noise + fBm for the abalone inlay (generated once).
        float hash (int x, int y)
        {
            uint32_t h = static_cast<uint32_t> (x) * 374761393u + static_cast<uint32_t> (y) * 668265263u;
            h = (h ^ (h >> 13)) * 1274126177u;
            return static_cast<float> ((h ^ (h >> 16)) & 0xffffu) / 65535.0f;
        }
        float vnoise (float x, float y)
        {
            const int ix = static_cast<int> (std::floor (x)), iy = static_cast<int> (std::floor (y));
            float fx = x - static_cast<float> (ix), fy = y - static_cast<float> (iy);
            fx = fx * fx * (3.0f - 2.0f * fx); fy = fy * fy * (3.0f - 2.0f * fy);
            const float a = hash (ix, iy), b = hash (ix + 1, iy), c = hash (ix, iy + 1), d = hash (ix + 1, iy + 1);
            return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
        }
        float fbm (float x, float y)
        {
            float v = 0.0f, amp = 0.5f;
            for (int o = 0; o < 4; ++o) { v += amp * vnoise (x, y); x *= 2.03f; y *= 2.03f; amp *= 0.5f; }
            return v;
        }

        juce::Image makeAbalone (int n)
        {
            juce::Image img (juce::Image::ARGB, n, n, true);
            juce::Image::BitmapData px (img, juce::Image::BitmapData::writeOnly);
            const juce::Colour deep (0xff16063a), purple (0xff6a1fe0), violetHi (0xffa24bff), pinkHi (0xffff5ad8), blueHi (0xff4d5bff);
            for (int y = 0; y < n; ++y)
                for (int x = 0; x < n; ++x)
                {
                    const float u = static_cast<float> (x) / static_cast<float> (n) * 2.6f, v = static_cast<float> (y) / static_cast<float> (n) * 2.6f;
                    const float qx = fbm (u, v), qy = fbm (u + 5.2f, v + 1.3f);
                    const float rx = fbm (u + 3.5f * qx + 1.7f, v + 3.5f * qy + 9.2f), ry = fbm (u + 3.5f * qx + 8.3f, v + 3.5f * qy + 2.8f);
                    const float f = fbm (u + 3.0f * rx, v + 3.0f * ry);
                    const float band = 0.5f + 0.5f * std::sin (f * 11.0f + rx * 3.0f);
                    auto c = deep.interpolatedWith (purple, juce::jlimit (0.0f, 1.0f, band * 1.1f));
                    c = c.interpolatedWith (violetHi, juce::jlimit (0.0f, 1.0f, (band - 0.55f) * 2.2f));
                    c = c.interpolatedWith (pinkHi, juce::jlimit (0.0f, 1.0f, (ry - 0.42f) * 2.6f) * band * 0.85f);
                    c = c.interpolatedWith (blueHi, juce::jlimit (0.0f, 1.0f, (qx - 0.55f) * 2.0f) * (1.0f - band) * 0.8f);
                    if (band < 0.06f) c = c.darker (0.9f);                      // dark growth lines
                    const float sheen = 0.75f + 0.5f * std::pow (band, 3.0f);    // nacre shimmer
                    c = c.withMultipliedBrightness (sheen);
                    px.setPixelColour (x, y, c);
                }
            return img;
        }

        // The knob artwork lives in a shared, reference-counted object held by every open editor (KnobArtKeeper),
        // never in a function-level static: a static juce::Image would be destroyed when the plug-in library
        // unloads - after JUCE has shut down - which can hang the host on exit.
        Theme::KnobArt& art()
        {
            juce::SharedResourcePointer<Theme::KnobArt> p;   // cheap while an editor holds one
            return *p;
        }

        const juce::Image& abalone()
        {
            auto& a = art();
            if (a.shell.isNull())
                a.shell = makeAbalone (512);   // one large shell; each knob shows its own close-up
            return a.shell;
        }
    }

    namespace
    {
        // A knob's own piece of shell, square, unrotated, at the size it is drawn. Cached by (seed, size).
        const juce::Image& inlayFor (int seed, int size)
        {
            auto& cache = art().inlays;
            size = juce::jlimit (8, 400, size);
            auto& slot = cache[{ seed, size }];
            if (slot.isValid())
                return slot;
            if (cache.size() > 600) { cache.clear(); return inlayFor (seed, size); }   // window resized many times

            const auto& shell = abalone();
            juce::Random rng (static_cast<juce::int64> (seed) * 7919 + 17);
            const float window = static_cast<float> (shell.getWidth()) * (0.30f + 0.10f * rng.nextFloat());
            const float ox = window * 0.5f + rng.nextFloat() * (static_cast<float> (shell.getWidth()) - window);
            const float oy = window * 0.5f + rng.nextFloat() * (static_cast<float> (shell.getHeight()) - window);
            const float baseRot = rng.nextFloat() * juce::MathConstants<float>::twoPi;
            const float flip = rng.nextBool() ? -1.0f : 1.0f;
            const float sc = static_cast<float> (size) / window * 1.42f;   // cover the corners when rotated
            static const juce::Colour tints[] = { juce::Colour (0xffff4fd8), juce::Colour (0xff4d5bff), juce::Colour (0xff8a3cff), juce::Colour (0xff2a0a5e) };
            const auto tint = tints[rng.nextInt (4)].withAlpha (0.10f + 0.12f * rng.nextFloat());

            juce::Image img (juce::Image::ARGB, size, size, true);
            juce::Graphics ig (img);
            ig.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            const float h = static_cast<float> (size) * 0.5f;
            ig.drawImageTransformed (shell, juce::AffineTransform::translation (-ox, -oy).scaled (sc * flip, sc).rotated (baseRot).translated (h, h));
            ig.setColour (tint);
            ig.fillAll();
            ig.setColour (juce::Colours::black.withAlpha (size < 40 ? 0.28f : 0.18f));   // deeper, calmer finish
            ig.fillAll();
            slot = img;
            return slot;
        }
    }

    void drawKnob (juce::Graphics& g, juce::Rectangle<float> area, float angle, juce::Colour accent, bool enabled, int seed)
    {
        const float d = juce::jmin (area.getWidth(), area.getHeight()) - 6.0f;
        const auto c = area.getCentre();
        const float R = d * 0.5f;
        const float alpha = enabled ? 1.0f : 0.4f;
        auto circle = [&c] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c); };

        // shadow, faint purple aura
        g.setColour (juce::Colours::black.withAlpha (0.7f * alpha));
        g.fillEllipse (circle (R + 1.5f).translated (0.0f, 2.0f));
        if (enabled)
        {
            g.setColour (accent.withAlpha (0.16f));
            g.drawEllipse (circle (R + 1.5f), 1.6f);
        }

        // knurled black skirt
        juce::ColourGradient skirt (juce::Colour (0xff26272d), c.x, c.y - R, juce::Colour (0xff030304), c.x, c.y + R, false);
        skirt.multiplyOpacity (alpha);
        g.setGradientFill (skirt);
        g.fillEllipse (circle (R));
        const int ticks = R > 30.0f ? 72 : 48;
        for (int i = 0; i < ticks; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float> (i) / static_cast<float> (ticks);
            const float sx = std::sin (a), sy = -std::cos (a);
            const float lit = 0.5f + 0.5f * -sy;   // knurl catches light on top
            g.setColour (juce::Colours::white.withAlpha ((0.04f + 0.10f * lit) * alpha));
            g.drawLine (c.x + sx * R * 0.84f, c.y + sy * R * 0.84f, c.x + sx * R * 0.985f, c.y + sy * R * 0.985f, 1.0f);
        }

        // polished black bezel
        const float rb = R * 0.80f;
        juce::ColourGradient bez (juce::Colour (0xff4a4b54), c.x - rb * 0.6f, c.y - rb * 0.8f, juce::Colour (0xff050506), c.x + rb * 0.5f, c.y + rb, false);
        bez.multiplyOpacity (alpha);
        g.setGradientFill (bez);
        g.fillEllipse (circle (rb));

        // abalone inlay, turning with the value
        const float ri = R * 0.68f;
        {
            juce::Graphics::ScopedSaveState save (g);
            juce::Path clip;
            clip.addEllipse (circle (ri));
            g.reduceClipRegion (clip);
            // every knob is a close-up of a different part of the shell, with its own orientation, mirroring
            // and tint, so no two look alike (stable per parameter, so a knob keeps its look). The close-up is
            // rendered once per knob and size, then only rotated when the value changes.
            const float scale = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
            const auto& inlay = inlayFor (seed, juce::roundToInt (ri * 2.0f * scale));
            const float k = (ri * 2.0f) / static_cast<float> (inlay.getWidth());
            g.setOpacity (alpha);
            g.drawImageTransformed (inlay, juce::AffineTransform::translation (-inlay.getWidth() * 0.5f, -inlay.getHeight() * 0.5f)
                                               .scaled (k).rotated (angle).translated (c.x, c.y));
            // dome: edge shade + gloss
            juce::ColourGradient vign (juce::Colours::transparentBlack, c.x, c.y, juce::Colours::black.withAlpha (0.55f), c.x + ri, c.y, true);
            g.setGradientFill (vign);
            g.fillEllipse (circle (ri));
            juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.42f * alpha), c.x, c.y - ri,
                                        juce::Colours::white.withAlpha (0.0f), c.x, c.y - ri * 0.05f, false);
            g.setGradientFill (gloss);
            g.fillEllipse (juce::Rectangle<float> (ri * 1.5f, ri * 1.0f).withCentre ({ c.x - ri * 0.08f, c.y - ri * 0.45f }));
        }
        g.setColour (juce::Colours::black.withAlpha (0.8f * alpha));
        g.drawEllipse (circle (ri), 1.0f);

        // pointer: long, bold and bright - from inside the inlay out to the knurled edge
        const float sx = std::sin (angle), sy = -std::cos (angle);
        const float pw = R > 30.0f ? 4.5f : 3.2f;
        const float r0 = ri * 0.45f, r1 = R * 0.97f;
        auto line = [&] (float w, juce::Colour col)
        {
            g.setColour (col);
            g.drawLine (c.x + sx * r0, c.y + sy * r0, c.x + sx * r1, c.y + sy * r1, w);
        };
        if (enabled)
        {
            line (pw + 6.0f, accent.withAlpha (0.18f));   // glow
            line (pw + 3.0f, accent.withAlpha (0.45f));
        }
        line (pw + 1.2f, juce::Colours::black.withAlpha (0.55f * alpha));   // dark outline: reads over the shell
        line (pw, accent.brighter (1.6f).interpolatedWith (juce::Colours::white, 0.55f).withAlpha (alpha));
    }

    //==============================================================================
    LookAndFeel::LookAndFeel()
    {
        setColour (juce::ComboBox::backgroundColourId, lcdBg);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::outlineColourId, slateLine);
        setColour (juce::ComboBox::arrowColourId, violet);
        setColour (juce::PopupMenu::backgroundColourId, panelLo);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, violet.withAlpha (0.35f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::PopupMenu::headerTextColourId, lavender);
        setColour (juce::TextButton::buttonColourId, panel);
        setColour (juce::TextButton::buttonOnColourId, violet);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::TooltipWindow::backgroundColourId, panelLo);
        setColour (juce::TooltipWindow::textColourId, text);
        setColour (juce::TooltipWindow::outlineColourId, violet);
        setColour (juce::Label::textColourId, text);
    }

    void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider& s)
    {
        const float angle = startAngle + pos * (endAngle - startAngle);
        drawKnob (g, juce::Rectangle<int> (x, y, w, h).toFloat(), angle,
                  s.findColour (juce::Slider::rotarySliderFillColourId), s.isEnabled(),
                  static_cast<int> (s.getProperties().getWithDefault ("inlaySeed", 0)));
    }

    void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        const auto accent = b.findColour (juce::TextButton::buttonOnColourId);

        if (on)
        {
            g.setColour (accent.withAlpha (0.25f));   // glow
            g.fillRoundedRectangle (r.expanded (2.0f), 4.0f);
        }
        g.setGradientFill (juce::ColourGradient (on ? accent.brighter (0.1f) : (over ? panel.brighter (0.12f) : panel), 0.0f, r.getY(),
                                                 on ? accent.darker (0.5f) : panelLo, 0.0f, r.getBottom(), false));
        if (down) g.setColour (accent.withAlpha (0.7f));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (on ? accent.brighter (0.3f) : (over ? accent.withAlpha (0.7f) : slateLine));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
    }

    juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int) { return display (11.0f); }

    void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
    {
        auto r = juce::Rectangle<int> (w, h).toFloat().reduced (0.5f);
        g.setColour (findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);

        juce::Path arrow;
        const float ax = static_cast<float> (w) - 16.0f, ay = static_cast<float> (h) * 0.5f;
        arrow.addTriangle (ax - 5.0f, ay - 2.5f, ax + 5.0f, ay - 2.5f, ax, ay + 3.5f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }

    juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox&) { return mono (13.0f); }
    juce::Font LookAndFeel::getPopupMenuFont()                { return mono (14.0f); }

    void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
    {
        label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
}
