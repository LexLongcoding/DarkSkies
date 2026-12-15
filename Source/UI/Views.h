// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Widgets.h"

// Common interface for the switchable editor views.
class SynthView : public juce::Component
{
public:
    virtual void collectLearnTargets (std::vector<LearnTarget>&) = 0;
    virtual void refreshNotes() = 0;      // pad note labels from the NoteMap
    virtual void flashPad (int pad) = 0;
    virtual void tick() {}                 // ~30 Hz: decay flashes, meters, tube glow
};

//==============================================================================
// RACK VIEW (the DECU6000 rack layout): the eight core instruments as voice strips on top, toms and the
// percussion / FX voices along the bottom with the drum-bus panel (glowing 12AX7) at the right.
class RackView : public SynthView
{
public:
    explicit RackView (UiContext&);

    void paint (juce::Graphics&) override;
    void resized() override;

    void collectLearnTargets (std::vector<LearnTarget>&) override;
    void refreshNotes() override;
    void flashPad (int pad) override;
    void tick() override;

private:
    UiContext& ctx;
    std::vector<std::unique_ptr<VoiceStrip>> core, perc;
    BusPanel bus;
    int bottomRowY = 0;
};

//==============================================================================
// PAD VIEW: the 4x4 grid like the hardware. Click a pad to hear it and edit it: its knobs appear large on
// the right (select, shape, audition without opening anything else), voice presets above them, the drum
// bus underneath.
class PadView : public SynthView
{
public:
    explicit PadView (UiContext&);

    void paint (juce::Graphics&) override;
    void resized() override;

    void collectLearnTargets (std::vector<LearnTarget>&) override;
    void refreshNotes() override;
    void flashPad (int pad) override;
    void tick() override;

    void selectPad (int pad);
    int  getSelectedPad() const { return selected; }

private:
    void layoutVoiceKnobs();

    UiContext& ctx;
    std::vector<std::unique_ptr<PadTile>> tiles;
    std::vector<std::unique_ptr<Knob>> voiceKnobs;
    BusPanel bus;
    juce::TextButton presetButton { "VOICE PRESETS" };
    juce::Rectangle<int> voiceArea;
    int selected = 0;
};

//==============================================================================
// Shown over the active view in MIDI LEARN mode. Outlines every pad and knob
// with its current note / CC; click one to arm it, right-click to clear it.
class LearnOverlay : public juce::Component
{
public:
    LearnOverlay (UiContext&, std::function<SynthView*()> currentView);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    std::function<void (const LearnTarget&)> onArmed;    // for LCD messages
    std::function<void()> onCancelled;

private:
    std::vector<std::pair<LearnTarget, juce::Rectangle<int>>> targetsWithBounds();

    UiContext& ctx;
    std::function<SynthView*()> view;
};
