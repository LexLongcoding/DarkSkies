// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

// Look of the editor: black and slate surfaces with deep purple highlights - a dark, spectral purple aura
// over brushed-black hardware. Core instruments are deep purple, the added percussion / FX pads orchid;
// magenta marks accents; amber is reserved for the glowing 12AX7. Knobs are black knurled metal with a
// purple abalone inlay that turns with the value.
namespace Theme
{
    const juce::Colour bg       { 0xff060709 };   // black
    const juce::Colour panel    { 0xff16181d };   // slate
    const juce::Colour panelLo  { 0xff0d0e12 };
    const juce::Colour slateLine{ 0xff2b2f38 };
    const juce::Colour text     { 0xffdcdde6 };
    const juce::Colour dim      { 0xff737886 };
    const juce::Colour violet   { 0xff8a3cff };   // deep purple: core voices, selected states
    const juce::Colour magenta  { 0xffff4fd8 };   // accents
    const juce::Colour lavender { 0xffb994ff };   // highlights, LCD
    const juce::Colour orchid   { 0xffcf5bff };   // percussion / FX voices
    const juce::Colour amber    { 0xffffa040 };   // tube heater glow only
    const juce::Colour lcdBg    { 0xff030405 };
    const juce::Colour learn    { 0xffffe14d };   // MIDI learn highlight

    // Fixed design canvas; the editor scales it to the window size.
    constexpr int designWidth  = 1440;
    constexpr int designHeight = 900;

    struct Typefaces
    {
        Typefaces();   // loads the embedded fonts (Theme.cpp)
        juce::Typeface::Ptr bold, black, mono;
    };
    // Hold one of these (the editor does) to keep the embedded fonts loaded.
    using FontKeeper = juce::SharedResourcePointer<Typefaces>;

    // The abalone shell and each knob's cached close-up. Shared and reference-counted, held by the editor
    // (KnobArtKeeper), so it is freed with the last editor - while JUCE is still running.
    struct KnobArt
    {
        juce::Image shell;
        std::map<std::pair<int, int>, juce::Image> inlays;
    };
    using KnobArtKeeper = juce::SharedResourcePointer<KnobArt>;

    juce::Font display (float height, bool black = false);   // titles (Orbitron-derived)
    juce::Font mono (float height);                           // labels, LCD (Share Tech Mono)

    // Knob body as drawn in the mockup. Used by the LookAndFeel and by placeholder knobs.
    void drawKnob (juce::Graphics&, juce::Rectangle<float> area, float angleRadians,
                   juce::Colour accent, bool enabled, int inlaySeed = 0);

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float startAngle, float endAngle, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
        juce::Font getTextButtonFont (juce::TextButton&, int) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        juce::Font getPopupMenuFont() override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    };
}
