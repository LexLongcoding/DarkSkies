// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"
#include <functional>
#include <memory>
#include <vector>

// Shared by every widget: the processor plus callbacks into the editor.
struct UiContext
{
    explicit UiContext (SynthProcessor& p) : proc (p) {}

    SynthProcessor& proc;
    bool learnMode = false;
    std::function<void (const juce::String&, juce::Colour)> setLcd;
    std::function<void (int pad)> padClicked;        // audition, or arm pad learn in learn mode
    std::function<void (int param)> armKnobLearn;    // from a knob's right-click menu
};

// Something MIDI learn can be pointed at: a pad (note) or a parameter (CC).
struct LearnTarget
{
    juce::Component* comp = nullptr;
    int pad = -1;
    int param = -1;
};

juce::String groupTitleFor (const juce::String& paramId);
juce::String padNoteText (const NoteMap&, int pad, bool withName);
juce::String noteName (int note);   // "C1 (36)" style, middle C = C3

//==============================================================================
// A parameter knob with its label underneath; right-click for MIDI CC learn.
class Knob : public juce::Component
{
public:
    Knob (UiContext&, int paramIndex, juce::Colour accent, juce::String labelOverride = {});
    ~Knob() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;   // via listener on the slider

    int getParamIndex() const { return paramIndex; }

private:
    void reportValue();

    UiContext& ctx;
    const int paramIndex;
    juce::String label, title;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Same look, no parameter yet ("coming soon" controls from the mockup).
class PlaceholderKnob : public juce::Component
{
public:
    PlaceholderKnob (juce::String labelText, float angleDegrees, bool large = false);
    void paint (juce::Graphics&) override;

private:
    juce::String label;
    float angle;
    bool isLarge;
};

//==============================================================================
// Base for anything that triggers a pad: click to audition (or arm learn),
// right-click to clear its notes, flashes when the pad is hit.
class PadControl : public juce::Component
{
public:
    PadControl (UiContext&, int pad, bool implemented);

    void mouseDown (const juce::MouseEvent&) override;
    void setNoteText (const juce::String&);
    void flash()       { flashLevel = 1.0f; repaint(); }
    void decayFlash();
    int  getPad() const { return pad; }

protected:
    UiContext& ctx;
    const int pad;
    const bool implemented;
    juce::String noteText;
    float flashLevel = 0.0f;
};

// The trigger button at the bottom of a rack-view voice strip.
class StripPad : public PadControl
{
public:
    StripPad (UiContext&, int pad, bool implemented, bool percStyle);
    void paint (juce::Graphics&) override;

private:
    const bool perc;
};

// A large square tile in the 4x4 pad view.
class PadTile : public PadControl
{
public:
    PadTile (UiContext&, int pad, bool implemented, juce::Colour rowColour);
    void paint (juce::Graphics&) override;
    void setSelected (bool s) { if (s != selected) { selected = s; repaint(); } }
    void updateMeter();   // level meter along the tile's bottom edge

private:
    const juce::Colour colour;
    bool selected = false;
    float meter = 0.0f;
};

//==============================================================================
// One voice column of the rack view: title (click for the voice's presets), knob grid, trigger pad.
class VoiceStrip : public juce::Component
{
public:
    VoiceStrip (UiContext&, juce::String title, const char* prefix, int pad, bool percStyle, int columns);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    StripPad& getPad() { return *padButton; }
    void collectLearnTargets (std::vector<LearnTarget>&);

    static constexpr int titleHeight = 30, rowHeight = 56, padHeight = 46;

private:
    juce::Rectangle<int> titleArea() const;
    UiContext& ctx;
    juce::String title;
    const int padIndex;
    const bool perc;
    const int cols;
    bool hasPresets = false, titleHover = false;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::unique_ptr<StripPad> padButton;
};

// The voice-preset menu for a pad (categories as sections). Calls back after loading.
void showVoicePresetMenu (UiContext&, int pad, juce::Component* target, std::function<void()> afterLoad = {});

// A latching button bound to a Toggle parameter (TUBE / COMP / PROTECT ...).
class ParamToggle : public juce::TextButton
{
public:
    ParamToggle (UiContext&, const char* paramId, const juce::String& label, juce::Colour accent);
    int getParamIndex() const { return paramIndex; }
private:
    int paramIndex;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

// The 12AX7 itself: glass, plates, heater. The heater glows amber while the tube is engaged and brightens
// with DRIVE and with the signal through it. Click it to switch the tube on or off.
class TubeDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TubeDisplay (UiContext&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void tick();   // follows the tube's state and level (repaints only when the glow changes)

private:
    UiContext& ctx;
    float glow = 0.0f, shown = -1.0f;
    juce::Random flicker;
};

class LevelMeter : public juce::Component
{
public:
    void setLevel (float linearPeak);
    void paint (juce::Graphics&) override;

private:
    float level = 0.0f;   // displayed (decaying) 0..1
};

// Gain-reduction meter (dB, grows downward).
class GrMeter : public juce::Component
{
public:
    void setGr (float db);
    void paint (juce::Graphics&) override;
private:
    float gr = 0.0f;
};

// Compact drum-bus panel for the rack and pad views: the glowing tube with its switch, DRIVE, ROOM,
// LEVEL, output meters. The full chain lives in MASTER VIEW.
class BusPanel : public juce::Component
{
public:
    BusPanel (UiContext&, bool compact);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();
    void collectLearnTargets (std::vector<LearnTarget>&);

private:
    UiContext& ctx;
    const bool compact;
    TubeDisplay tube;
    ParamToggle tubeOn;
    std::vector<std::unique_ptr<Knob>> knobs;
    LevelMeter meterL, meterR;
};
