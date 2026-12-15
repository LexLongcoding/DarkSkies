// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Views.h"

// MASTER VIEW: the drum bus in signal-flow order -
//   TUBE 12AX7 -> TRANSIENT -> COMPRESSOR  (top row)
//   ROOM (return + every voice's send) -> STEREO -> OUTPUT  (bottom row)
// plus which pads are routed to their own outputs (multi-out, switched on in the DAW).
class MasterView : public SynthView
{
public:
    explicit MasterView (UiContext&);

    void paint (juce::Graphics&) override;
    void resized() override;

    void collectLearnTargets (std::vector<LearnTarget>&) override;
    void refreshNotes() override {}
    void flashPad (int) override {}
    void tick() override;

private:
    struct Section { juce::String title; juce::Colour colour; juce::Rectangle<int> area; };
    Knob& knob (const char* id, juce::Colour c, const juce::String& label = {});

    UiContext& ctx;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Knob>> sends;
    TubeDisplay tube;
    ParamToggle tubeOn, compOn, protectOn;
    GrMeter gr;
    LevelMeter meterL, meterR;
    std::vector<Section> sections;
    juce::Rectangle<int> outputsArea;
    uint32_t lastMask = 0xffffffffu;
};
