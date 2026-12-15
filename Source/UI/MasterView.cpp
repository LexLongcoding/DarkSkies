// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "MasterView.h"

using namespace Theme;

MasterView::MasterView (UiContext& c)
    : ctx (c), tube (c),
      tubeOn (c, "tube_on", "TUBE ON", amber), compOn (c, "comp_on", "COMP ON", magenta),
      protectOn (c, "master_protect", "PROTECT", lavender)
{
    for (auto* b : { &tubeOn, &compOn, &protectOn })
        addAndMakeVisible (b);
    addAndMakeVisible (tube);
    addAndMakeVisible (gr);
    addAndMakeVisible (meterL);
    addAndMakeVisible (meterR);

    for (int pad = 0; pad < PadMap::numPads; ++pad)
    {
        const int idx = SynthProcessor::paramIndexForId (juce::String (Params::voicePrefixes[pad]) + "_send");
        sends.push_back (std::make_unique<Knob> (ctx, idx, PadMap::isCore (pad) ? violet : orchid,
                                                 juce::String (PadMap::names[static_cast<size_t> (pad)]).toUpperCase()));
        addAndMakeVisible (*sends.back());
    }
}

Knob& MasterView::knob (const char* id, juce::Colour c, const juce::String& label)
{
    knobs.push_back (std::make_unique<Knob> (ctx, SynthProcessor::paramIndexForId (id), c, label));
    addAndMakeVisible (*knobs.back());
    return *knobs.back();
}

void MasterView::resized()
{
    knobs.clear();
    sections.clear();
    auto r = getLocalBounds().reduced (20, 0).withTrimmedTop (6).withTrimmedBottom (8);
    auto top = r.removeFromTop (390);
    r.removeFromTop (14);
    auto bottom = r;
    const int arrow = 34;

    auto row = [] (std::vector<Knob*> ks, juce::Rectangle<int> area)
    {
        const int w = area.getWidth() / juce::jmax (1, static_cast<int> (ks.size()));
        for (auto* k : ks) k->setBounds (area.removeFromLeft (w));
    };

    // TUBE
    auto tubeArea = top.removeFromLeft (520);
    sections.push_back ({ "TUBE // 12AX7 TRIODE", amber, tubeArea });
    {
        auto a = tubeArea.reduced (16, 12).withTrimmedTop (26);
        auto left = a.removeFromLeft (200);
        tubeOn.setBounds (left.removeFromBottom (28).reduced (30, 0));
        left.removeFromBottom (6);
        tube.setBounds (left);
        a.removeFromLeft (12);
        auto grid = a.withSizeKeepingCentre (a.getWidth(), juce::jmin (a.getHeight(), 300));
        auto r1 = grid.removeFromTop (grid.getHeight() / 2);
        row ({ &knob ("tube_drive", amber), &knob ("tube_bias", amber) }, r1);
        row ({ &knob ("tube_mix", amber), &knob ("tube_out", amber) }, grid);
    }
    top.removeFromLeft (arrow);

    // TRANSIENT
    auto transArea = top.removeFromLeft (230);
    sections.push_back ({ "TRANSIENT", lavender, transArea });
    {
        auto a = transArea.reduced (16, 12).withTrimmedTop (26);
        auto grid = a.withSizeKeepingCentre (a.getWidth(), juce::jmin (a.getHeight(), 300));
        knob ("trans_attack", lavender).setBounds (grid.removeFromTop (grid.getHeight() / 2));
        knob ("trans_sustain", lavender).setBounds (grid);
    }
    top.removeFromLeft (arrow);

    // COMPRESSOR
    auto compArea = top;
    sections.push_back ({ "BUS COMPRESSOR", magenta, compArea });
    {
        auto a = compArea.reduced (16, 12).withTrimmedTop (26);
        auto meter = a.removeFromRight (18);
        gr.setBounds (meter.withTrimmedTop (36).withTrimmedBottom (40));
        a.removeFromRight (10);
        compOn.setBounds (a.removeFromBottom (28).withSizeKeepingCentre (110, 26));
        auto grid = a.withSizeKeepingCentre (a.getWidth(), juce::jmin (a.getHeight(), 300));
        auto r1 = grid.removeFromTop (grid.getHeight() / 2);
        row ({ &knob ("comp_thresh", magenta), &knob ("comp_ratio", magenta), &knob ("comp_mix", magenta) }, r1);
        row ({ &knob ("comp_attack", magenta), &knob ("comp_release", magenta) }, grid.withTrimmedRight (grid.getWidth() / 3));
    }

    // ROOM with the per-voice sends
    auto roomArea = bottom.removeFromLeft (760);
    sections.push_back ({ "ROOM // SHORT + DARK  -  SENDS", lavender, roomArea });
    {
        auto a = roomArea.reduced (16, 12).withTrimmedTop (26);
        auto left = a.removeFromLeft (110);
        const int h = left.getHeight() / 3;
        knob ("room_level", lavender).setBounds (left.removeFromTop (h));
        knob ("room_size", lavender).setBounds (left.removeFromTop (h));
        knob ("room_damp", lavender).setBounds (left);
        a.removeFromLeft (16);
        const int cw = a.getWidth() / 8, ch = a.getHeight() / 2;
        for (int i = 0; i < PadMap::numPads; ++i)
            sends[static_cast<size_t> (i)]->setBounds (a.getX() + (i % 8) * cw, a.getY() + (i / 8) * ch, cw, ch);
    }
    bottom.removeFromLeft (arrow);

    // STEREO
    auto stereoArea = bottom.removeFromLeft (170);
    sections.push_back ({ "STEREO", lavender, stereoArea });
    {
        auto a = stereoArea.reduced (16, 12).withTrimmedTop (26);
        knob ("width_amount", lavender).setBounds (a.removeFromTop (a.getHeight() / 2));
        knob ("width_mono", lavender).setBounds (a);
    }
    bottom.removeFromLeft (arrow);

    // OUTPUT
    auto outArea = bottom;
    sections.push_back ({ "OUTPUT", magenta, outArea });
    {
        auto a = outArea.reduced (16, 12).withTrimmedTop (26);
        auto meters = a.removeFromRight (30);
        meterL.setBounds (meters.removeFromLeft (12));
        meterR.setBounds (meters.removeFromRight (12));
        a.removeFromRight (10);
        outputsArea = a.removeFromBottom (86);
        protectOn.setBounds (a.removeFromBottom (28).withSizeKeepingCentre (110, 26));
        knob ("master_level", magenta).setBounds (a);
    }
}

void MasterView::paint (juce::Graphics& g)
{
    for (const auto& s : sections)
    {
        const auto r = s.area.toFloat();
        g.setGradientFill (juce::ColourGradient (panel, 0.0f, r.getY(), panelLo, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (s.colour.withAlpha (0.2f));
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
        g.setColour (s.colour);
        g.fillRoundedRectangle (r.withHeight (3.0f), 2.0f);
        g.setFont (display (12.0f));
        g.drawText (s.title, s.area.reduced (16, 12).removeFromTop (16), juce::Justification::centredLeft);
    }

    // signal-flow arrows between neighbouring sections
    g.setColour (lavender.withAlpha (0.45f));
    for (size_t i = 0; i + 1 < sections.size(); ++i)
    {
        const auto a = sections[i].area, b = sections[i + 1].area;
        if (a.getY() != b.getY()) continue;
        const float y = static_cast<float> (a.getCentreY()), x0 = static_cast<float> (a.getRight()) + 6.0f, x1 = static_cast<float> (b.getX()) - 6.0f;
        g.drawArrow ({ x0, y, x1, y }, 1.5f, 8.0f, 8.0f);
    }
    if (sections.size() >= 4)   // compressor -> (next row) room return is summed before the tube; show the bus order
    {
        g.setColour (dim);
        g.setFont (mono (11.0f));
        g.drawText ("ROOM RETURN JOINS THE BUS BEFORE THE TUBE  //  KICK + LOWS STAY MONO",
                    sections[3].area.withY (sections[3].area.getY() - 14).withHeight (12), juce::Justification::centredLeft);
    }

    if (gr.getHeight() > 0)
    {
        g.setColour (dim);
        g.setFont (mono (10.0f));
        g.drawText ("GR", gr.getBounds().withY (gr.getY() - 16).withHeight (14).expanded (6, 0), juce::Justification::centred);
        g.drawText (juce::String (ctx.proc.getGainReductionDb(), 1), gr.getBounds().withY (gr.getBottom() + 2).withHeight (14).expanded (10, 0), juce::Justification::centred);
    }

    // multi-out map
    if (! outputsArea.isEmpty())
    {
        auto oa = outputsArea;
        g.setColour (dim);
        g.setFont (mono (10.0f));
        g.drawText ("OWN OUTPUTS (SWITCH ON IN YOUR DAW) - DRY, NO BUS", oa.removeFromTop (14), juce::Justification::centredLeft);
        auto grid = oa.withTrimmedTop (4);
        const int cw = grid.getWidth() / 8, ch = juce::jmin (30, grid.getHeight() / 2);
        const uint32_t mask = ctx.proc.getOwnOutputMask();
        for (int i = 0; i < PadMap::numPads; ++i)
        {
            auto cell = juce::Rectangle<int> (grid.getX() + (i % 8) * cw, grid.getY() + (i / 8) * ch, cw, ch).reduced (2).toFloat();
            const bool on = ((mask >> i) & 1u) != 0;
            const auto col = PadMap::isCore (i) ? violet : orchid;
            g.setColour (on ? col : panelLo);
            g.fillRoundedRectangle (cell, 3.0f);
            g.setColour (col.withAlpha (on ? 1.0f : 0.35f));
            g.drawRoundedRectangle (cell, 3.0f, 1.0f);
            g.setColour (on ? bg : dim);
            g.drawText (juce::String (i + 1), cell.toNearestInt(), juce::Justification::centred);
        }
    }
}

void MasterView::tick()
{
    tube.tick();
    gr.setGr (ctx.proc.getGainReductionDb());
    meterL.setLevel (ctx.proc.getMeter (0));
    meterR.setLevel (ctx.proc.getMeter (1));
    static int count = 0;
    if (++count % 6 == 0)
    {
        repaint (gr.getBounds().withY (gr.getBottom() + 2).withHeight (14).expanded (12, 0));
        if (const auto mask = ctx.proc.getOwnOutputMask(); mask != lastMask) { lastMask = mask; repaint(); }
    }
}

void MasterView::collectLearnTargets (std::vector<LearnTarget>& out)
{
    for (auto& k : knobs) out.push_back ({ k.get(), -1, k->getParamIndex() });
    for (auto& k : sends) out.push_back ({ k.get(), -1, k->getParamIndex() });
}
