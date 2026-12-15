// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Views.h"
#include "../VoicePresets.h"

using namespace Theme;

namespace
{
    void drawSectionLabel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, juce::Colour c, juce::Colour line)
    {
        g.setColour (c);
        g.setFont (mono (12.0f));
        const int w = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), t);
        g.drawText (t, r, juce::Justification::centredLeft, false);
        g.setColour (line);
        g.fillRect (r.getX() + w + 12, r.getCentreY(), r.getRight() - (r.getX() + w + 12), 1);
    }
}

//==============================================================================
namespace
{
    const char* titleFor (int pad) { return Params::groups[static_cast<size_t> (pad)].title; }
}

RackView::RackView (UiContext& c)
    : ctx (c), bus (c, false)
{
    // the rack groups instruments by engine (the pad grid orders them by note)
    using namespace PadMap;
    const int coreOrder[] = { Kick1, Kick2, Snare1, Snare2, ClosedHat, OpenHat, Ride, Crash };
    const int bottomOrder[] = { LoTom, HiTom, Rim, Clap, Shaker, Bell, Zap, Phantom };
    auto add = [this] (int pad, int cols, auto& list)
    {
        auto strip = std::make_unique<VoiceStrip> (ctx, titleFor (pad), Params::voicePrefixes[pad], pad, ! PadMap::isCore (pad), cols);
        addAndMakeVisible (*strip);
        list.push_back (std::move (strip));
    };
    for (int pad : coreOrder) add (pad, 3, core);
    for (int pad : bottomOrder) add (pad, pad == LoTom || pad == HiTom ? 3 : 2, perc);
    addAndMakeVisible (bus);
    refreshNotes();
}

void RackView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().reduced (20, 0);
    drawSectionLabel (g, r.withHeight (14), "CORE INSTRUMENTS // KICK - SNARE - FM CYMBAL", lavender, lavender.withAlpha (0.25f));
    drawSectionLabel (g, r.withY (bottomRowY - 24).withHeight (14), "TOMS // PERCUSSION + FX", orchid, orchid.withAlpha (0.3f));
}

void RackView::resized()
{
    auto r = getLocalBounds().reduced (20, 0);
    r.removeFromTop (24);
    auto top = r.removeFromTop (342);
    r.removeFromTop (12 + 14 + 10);
    bottomRowY = r.getY();
    auto bottom = r.withTrimmedBottom (4);

    const int gap = 8;
    const int n = static_cast<int> (core.size());
    const int w = (top.getWidth() - gap * (n - 1)) / n;
    for (auto& s : core)
    {
        s->setBounds (top.removeFromLeft (w));
        top.removeFromLeft (gap);
    }
    for (auto& s : perc)
    {
        const int pad = s->getPad().getPad();
        const int sw = (pad == PadMap::LoTom || pad == PadMap::HiTom) ? w : 112;
        s->setBounds (bottom.removeFromLeft (sw));
        bottom.removeFromLeft (gap);
    }
    bus.setBounds (bottom);
}

void RackView::collectLearnTargets (std::vector<LearnTarget>& out)
{
    for (auto& s : core) s->collectLearnTargets (out);
    for (auto& s : perc) s->collectLearnTargets (out);
    bus.collectLearnTargets (out);
}

void RackView::refreshNotes()
{
    for (auto* list : { &core, &perc })
        for (auto& s : *list)
            s->getPad().setNoteText (padNoteText (ctx.proc.noteMap, s->getPad().getPad(), true));
}

void RackView::flashPad (int pad)
{
    for (auto* list : { &core, &perc })
        for (auto& s : *list)
            if (s->getPad().getPad() == pad)
            {
                s->getPad().flash();
                s->repaint (0, 0, s->getWidth(), 60);   // preset name under the title
            }
}

void RackView::tick()
{
    for (auto* list : { &core, &perc })
        for (auto& s : *list)
            s->getPad().decayFlash();
    bus.tick();
}

//==============================================================================
PadView::PadView (UiContext& c) : ctx (c), bus (c, true)
{
    for (int i = 0; i < PadMap::numPads; ++i)
    {
        tiles.push_back (std::make_unique<PadTile> (ctx, i, true, PadMap::isCore (i) ? violet : orchid));
        addAndMakeVisible (*tiles.back());
    }
    addAndMakeVisible (bus);
    presetButton.setColour (juce::TextButton::buttonOnColourId, lavender);
    juce::Component::SafePointer<PadView> safeThis (this);
    presetButton.onClick = [this, safeThis]
    {
        showVoicePresetMenu (ctx, selected, &presetButton, [safeThis] { if (safeThis != nullptr) safeThis->repaint(); });
    };
    addAndMakeVisible (presetButton);
    selectPad (PadMap::Kick1);
    refreshNotes();
}

void PadView::selectPad (int pad)
{
    pad = juce::jlimit (0, PadMap::numPads - 1, pad);
    if (pad == selected && ! voiceKnobs.empty())
        return;

    selected = pad;
    for (auto& t : tiles)
        t->setSelected (t->getPad() == selected);

    voiceKnobs.clear();
    const juce::String prefix (Params::voicePrefixes[pad]);
    const auto accent = PadMap::isCore (pad) ? violet : orchid;
    for (int i = 0; i < Params::numParams; ++i)
        if (juce::String (Params::specs[i].id).upToFirstOccurrenceOf ("_", false, false) == prefix)
        {
            voiceKnobs.push_back (std::make_unique<Knob> (ctx, i, accent));
            addAndMakeVisible (*voiceKnobs.back());
        }
    presetButton.setVisible (! VoicePresets::categoriesFor (pad).empty());
    layoutVoiceKnobs();
    repaint();
}

void PadView::paint (juce::Graphics& g)
{
    const auto accent = PadMap::isCore (selected) ? violet : orchid;
    g.setGradientFill (juce::ColourGradient (panel, 0.0f, static_cast<float> (voiceArea.getY()), panelLo, 0.0f,
                                             static_cast<float> (voiceArea.getBottom()), false));
    g.fillRoundedRectangle (voiceArea.toFloat(), 4.0f);
    g.setColour (accent.withAlpha (0.25f));
    g.drawRoundedRectangle (voiceArea.toFloat().reduced (0.5f), 4.0f, 1.0f);
    g.setColour (accent);
    g.fillRoundedRectangle (voiceArea.toFloat().withHeight (3.0f), 2.0f);

    auto title = voiceArea.reduced (24, 0).withTrimmedTop (22).withHeight (34);
    g.setColour (text);
    g.setFont (display (24.0f, true));
    g.drawText (juce::String (Params::groups[static_cast<size_t> (selected)].title), title, juce::Justification::centredLeft);
    g.setColour (accent);
    g.setFont (mono (15.0f));
    g.drawText ("PAD " + juce::String (selected + 1).paddedLeft ('0', 2) + "  //  NOTE "
                    + padNoteText (ctx.proc.noteMap, selected, true),
                title, juce::Justification::centredRight);
    g.setColour (dim);
    g.setFont (mono (12.0f));
    const auto& preset = ctx.proc.voicePresetName[static_cast<size_t> (selected)];
    g.drawText (preset.isNotEmpty() ? "PRESET  " + preset : juce::String ("CLICK ANY PAD TO HEAR AND EDIT IT"),
                voiceArea.reduced (24, 0).withTrimmedTop (60).withHeight (16), juce::Justification::centredLeft);
}

void PadView::resized()
{
    auto r = getLocalBounds().reduced (20, 0);

    const int grid = juce::jmin (r.getHeight() - 8, 760);
    auto gridArea = r.removeFromLeft (grid).withHeight (grid);
    const int cell = grid / 4;
    for (int i = 0; i < PadMap::numPads; ++i)
    {
        const int col = i % 4, row = i / 4;   // pad 1 bottom-left, like the hardware
        tiles[static_cast<size_t> (i)]->setBounds (gridArea.getX() + col * cell,
                                                   gridArea.getBottom() - (row + 1) * cell, cell, cell);
    }

    r.removeFromLeft (24);
    r = r.withHeight (grid).reduced (0, 5);
    bus.setBounds (r.removeFromBottom (170));
    r.removeFromBottom (12);
    voiceArea = r;
    presetButton.setBounds (voiceArea.getRight() - 24 - 150, voiceArea.getY() + 56, 150, 26);
    layoutVoiceKnobs();
}

void PadView::layoutVoiceKnobs()
{
    if (voiceArea.isEmpty()) return;
    auto r = voiceArea.reduced (24, 0).withTrimmedTop (100).withTrimmedBottom (20);
    const int cols = 4;
    const int rows = (static_cast<int> (voiceKnobs.size()) + cols - 1) / cols;
    const int cw = r.getWidth() / cols;
    const int ch = juce::jmin (150, r.getHeight() / juce::jmax (1, rows));
    for (size_t i = 0; i < voiceKnobs.size(); ++i)
    {
        const int col = static_cast<int> (i) % cols, row = static_cast<int> (i) / cols;
        voiceKnobs[i]->setBounds (r.getX() + col * cw, r.getY() + row * ch, cw, ch);
    }
}

void PadView::collectLearnTargets (std::vector<LearnTarget>& out)
{
    for (auto& t : tiles)
        out.push_back ({ t.get(), t->getPad(), -1 });
    for (auto& k : voiceKnobs)
        out.push_back ({ k.get(), -1, k->getParamIndex() });
    bus.collectLearnTargets (out);
}

void PadView::refreshNotes()
{
    for (auto& t : tiles)
        t->setNoteText (padNoteText (ctx.proc.noteMap, t->getPad(), true));
}

void PadView::flashPad (int pad)
{
    tiles[static_cast<size_t> (pad)]->flash();
}

void PadView::tick()
{
    for (auto& t : tiles)
    {
        t->decayFlash();
        t->updateMeter();
    }
    bus.tick();
}

//==============================================================================
LearnOverlay::LearnOverlay (UiContext& c, std::function<SynthView*()> currentView)
    : ctx (c), view (std::move (currentView))
{
}

std::vector<std::pair<LearnTarget, juce::Rectangle<int>>> LearnOverlay::targetsWithBounds()
{
    std::vector<LearnTarget> targets;
    if (auto* v = view())
        v->collectLearnTargets (targets);

    std::vector<std::pair<LearnTarget, juce::Rectangle<int>>> out;
    // visible within the editor (not isShowing(), which also depends on the host window)
    auto visibleInEditor = [this] (juce::Component* c)
    {
        for (; c != nullptr && c != getParentComponent(); c = c->getParentComponent())
            if (! c->isVisible()) return false;
        return c != nullptr;
    };
    for (const auto& t : targets)
        if (visibleInEditor (t.comp))
            out.emplace_back (t, getLocalArea (t.comp, t.comp->getLocalBounds()));
    return out;
}

void LearnOverlay::paint (juce::Graphics& g)
{
    g.fillAll (bg.withAlpha (0.45f));

    const int armedPad = ctx.proc.getArmedPad();
    const int armedParam = ctx.proc.getArmedCcParam();

    for (const auto& [t, r] : targetsWithBounds())
    {
        const bool armed = (t.pad >= 0 && t.pad == armedPad) || (t.param >= 0 && t.param == armedParam);
        juce::String badge;
        bool mapped = false;
        if (t.pad >= 0)
        {
            badge = padNoteText (ctx.proc.noteMap, t.pad, false);
            mapped = badge != "--";
            if (mapped) badge = "N " + badge;
        }
        else
        {
            const int cc = ctx.proc.ccForParam (t.param);
            mapped = cc >= 0;
            badge = mapped ? "CC " + juce::String (cc) : juce::String ("--");
        }

        const auto rf = r.toFloat().reduced (1.0f);
        if (armed)
        {
            g.setColour (learn.withAlpha (0.28f));
            g.fillRoundedRectangle (rf, 4.0f);
        }
        g.setColour (learn.withAlpha (armed ? 1.0f : (mapped ? 0.85f : 0.4f)));
        g.drawRoundedRectangle (rf, 4.0f, armed ? 2.5f : 1.2f);

        g.setFont (mono (10.0f));
        if (armed) badge = t.pad >= 0 ? "HIT KEY" : "MOVE CC";
        const int bw = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), badge) + 8;
        auto br = juce::Rectangle<int> (r.getRight() - bw - 2, r.getY() + 2, bw, 13).toFloat();
        g.setColour (mapped || armed ? learn : panelLo);
        g.fillRoundedRectangle (br, 3.0f);
        g.setColour (mapped || armed ? bg : dim);
        g.drawText (badge, br.toNearestInt(), juce::Justification::centred, false);
    }
}

void LearnOverlay::mouseDown (const juce::MouseEvent& e)
{
    for (const auto& [t, r] : targetsWithBounds())
    {
        if (! r.contains (e.getPosition()))
            continue;

        if (e.mods.isPopupMenu())   // right-click clears that mapping
        {
            if (t.pad >= 0) ctx.proc.noteMap.clearPad (t.pad);
            else            ctx.proc.clearCcForParam (t.param);
            repaint();
            return;
        }

        const bool alreadyArmed = (t.pad >= 0 && ctx.proc.getArmedPad() == t.pad)
                               || (t.param >= 0 && ctx.proc.getArmedCcParam() == t.param);
        if (alreadyArmed)
        {
            ctx.proc.cancelAllLearning();
            if (onCancelled) onCancelled();
        }
        else
        {
            if (t.pad >= 0) ctx.proc.armLearn (t.pad);
            else            ctx.proc.armCcLearn (t.param);
            if (onArmed) onArmed (t);
        }
        repaint();
        return;
    }

    ctx.proc.cancelAllLearning();   // click on empty space
    if (onCancelled) onCancelled();
    repaint();
}
