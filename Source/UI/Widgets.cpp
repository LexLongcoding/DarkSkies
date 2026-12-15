// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Widgets.h"
#include "../VoicePresets.h"

using namespace Theme;

juce::String groupTitleFor (const juce::String& paramId)
{
    const auto prefix = paramId.upToFirstOccurrenceOf ("_", false, false);
    for (const auto& g : Params::groups)
        if (prefix == g.prefix)
            return g.title;
    return prefix.toUpperCase();
}

juce::String noteName (int note)
{
    return juce::MidiMessage::getMidiNoteName (note, true, true, 3) + " (" + juce::String (note) + ")";
}

juce::String padNoteText (const NoteMap& map, int pad, bool withName)
{
    const auto n = map.notesForPad (pad);
    if (n.count == 0)
        return "--";
    // the pad's own grid note (36 + pad) when it still plays this pad, else its lowest note
    const int home = PadMap::firstNote + pad;
    const int shown = map.padForNote (home) == pad ? home : n.firstNote;
    juce::String t (shown);
    if (withName)
        t << "  " << juce::MidiMessage::getMidiNoteName (shown, true, true, 3);
    if (n.count > 1)
        t << " +" << (n.count - 1);
    return t;
}

//==============================================================================
Knob::Knob (UiContext& c, int index, juce::Colour accent, juce::String labelOverride)
    : ctx (c), paramIndex (index)
{
    const auto& spec = Params::specs[index];
    label = labelOverride.isNotEmpty() ? labelOverride : juce::String (spec.knob);
    title = groupTitleFor (spec.id);

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setTooltip (spec.name);
    slider.getProperties().set ("inlaySeed", index + 1);   // this knob's own piece of abalone
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ctx.proc.apvts, spec.id, slider);
    slider.setDoubleClickReturnValue (true, spec.def);
    slider.onDragStart   = [this] { reportValue(); };
    slider.onValueChange = [this] { if (slider.isMouseButtonDown()) reportValue(); };
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
}

Knob::~Knob()
{
    slider.removeMouseListener (this);
}

void Knob::reportValue()
{
    if (ctx.setLcd == nullptr) return;
    if (auto* p = ctx.proc.apvts.getParameter (Params::specs[paramIndex].id))
        ctx.setLcd (title + " " + label + "  " + p->getCurrentValueAsText(), Theme::lavender);
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        return;

    const int cc = ctx.proc.ccForParam (paramIndex);
    juce::PopupMenu m;
    m.addSectionHeader (Params::specs[paramIndex].name);
    m.addItem (1, "Learn MIDI CC...");
    m.addItem (2, cc >= 0 ? "Clear MIDI CC (CC " + juce::String (cc) + ")" : juce::String ("Clear MIDI CC"), cc >= 0);
    m.addItem (3, "Reset to default");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&slider),
                     [safe = juce::Component::SafePointer<Knob> (this)] (int r)
                     {
                         if (safe == nullptr) return;
                         if (r == 1 && safe->ctx.armKnobLearn) safe->ctx.armKnobLearn (safe->paramIndex);
                         if (r == 2) safe->ctx.proc.clearCcForParam (safe->paramIndex);
                         if (r == 3) safe->slider.setValue (Params::specs[safe->paramIndex].def, juce::sendNotificationSync);
                     });
}

namespace { int knobLabelHeight (int w, int h) { return h > 100 && w > 90 ? 20 : 14; } }

void Knob::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (knobLabelHeight (getWidth(), getHeight()));
    if (getHeight() > 100) r.reduce (0, 8);
    const int size = juce::jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (size, size));
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (text);
    const int lh = knobLabelHeight (getWidth(), getHeight());
    g.setFont (mono (lh > 14 ? 14.0f : 10.0f));
    g.drawFittedText (label, getLocalBounds().removeFromBottom (lh), juce::Justification::centred, 1, 0.55f);
}

//==============================================================================
PlaceholderKnob::PlaceholderKnob (juce::String labelText, float angleDegrees, bool large)
    : label (std::move (labelText)), angle (juce::degreesToRadians (angleDegrees)), isLarge (large)
{
    setInterceptsMouseClicks (false, false);
}

void PlaceholderKnob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    auto labelArea = r.removeFromBottom (14);
    const int size = juce::jmin (r.getWidth(), r.getHeight(), isLarge ? 84 : 44);
    drawKnob (g, r.withSizeKeepingCentre (size, size).toFloat(), angle, isLarge ? magenta : violet, false);
    g.setColour (dim.withAlpha (0.8f));
    g.setFont (mono (10.0f));
    g.drawText (label, labelArea, juce::Justification::centred, false);
}

//==============================================================================
PadControl::PadControl (UiContext& c, int padIndex, bool isImplemented)
    : ctx (c), pad (padIndex), implemented (isImplemented)
{
    setRepaintsOnMouseActivity (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void PadControl::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        m.addSectionHeader (juce::String (PadMap::names[static_cast<size_t> (pad)]).toUpperCase());
        m.addItem (1, "Clear MIDI notes for this pad");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                         [safe = juce::Component::SafePointer<PadControl> (this)] (int r)
                         {
                             if (safe != nullptr && r == 1)
                                 safe->ctx.proc.noteMap.clearPad (safe->pad);
                         });
        return;
    }
    if (ctx.padClicked) ctx.padClicked (pad);
}

void PadControl::setNoteText (const juce::String& t)
{
    if (t != noteText) { noteText = t; repaint(); }
}

void PadControl::decayFlash()
{
    if (flashLevel > 0.0f)
    {
        flashLevel = flashLevel < 0.03f ? 0.0f : flashLevel * 0.8f;
        repaint();
    }
}

//==============================================================================
StripPad::StripPad (UiContext& c, int p, bool impl, bool percStyle)
    : PadControl (c, p, impl), perc (percStyle) {}

void StripPad::paint (juce::Graphics& g)
{
    // a slate rubber pad with a purple LED strip along its top edge; it lights up when hit
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const auto accent = perc ? orchid : violet;

    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 4.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2d35).interpolatedWith (accent, 0.35f * flashLevel), 0.0f, r.getY(),
                                             juce::Colour (0xff16181d).interpolatedWith (accent.darker (0.6f), 0.35f * flashLevel), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (isMouseOver() ? accent.withAlpha (0.8f) : slateLine.brighter (0.2f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    auto led = r.reduced (10.0f, 0.0f).withHeight (3.0f).translated (0.0f, 5.0f);
    g.setColour (accent.withAlpha (0.25f + 0.6f * flashLevel));
    g.fillRoundedRectangle (led.expanded (2.0f, 2.0f), 2.5f);
    g.setColour (accent.brighter (0.2f + 0.6f * flashLevel));
    g.fillRoundedRectangle (led, 1.5f);

    g.setColour (text.withAlpha (0.85f));
    g.setFont (mono (13.0f));
    g.drawText (noteText, r.toNearestInt().withTrimmedTop (6), juce::Justification::centred, false);
}

//==============================================================================
PadTile::PadTile (UiContext& c, int p, bool impl, juce::Colour rowColour)
    : PadControl (c, p, impl), colour (rowColour) {}

void PadTile::updateMeter()
{
    const float peak = ctx.proc.getPadPeak (pad);
    const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
    const float next = juce::jmax (juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f), meter * 0.85f);
    if (std::abs (next - meter) > 0.004f)
    {
        meter = next < 0.01f ? 0.0f : next;
        repaint (getLocalBounds().removeFromBottom (14));
    }
}

void PadTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (5.0f);
    const float corner = 6.0f;

    auto fill = juce::Colour (0xff1d2026);
    if (isMouseOver()) fill = fill.brighter (0.06f);
    fill = fill.interpolatedWith (colour.darker (0.5f), 0.55f * flashLevel);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), corner);
    g.setGradientFill (juce::ColourGradient (fill.brighter (0.08f), 0.0f, r.getY(), fill.darker (0.35f), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    if (selected)   // spectral edge light
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (colour.withAlpha (0.09f * static_cast<float> (4 - i)));
            g.drawRoundedRectangle (r.expanded (static_cast<float> (i) * 1.8f), corner + 2.0f, 2.0f);
        }
    g.setColour (selected ? colour : slateLine.brighter (0.15f));
    g.drawRoundedRectangle (r, corner, selected ? 2.0f : 1.0f);
    g.setColour (colour.withAlpha (0.3f + 0.6f * flashLevel));   // LED
    g.fillRoundedRectangle (r.withHeight (3.0f).reduced (14.0f, 0.0f).translated (0.0f, 6.0f).expanded (2.0f, 2.0f), 2.5f);
    g.setColour (colour.brighter (0.4f * flashLevel));
    g.fillRoundedRectangle (r.withHeight (3.0f).reduced (14.0f, 0.0f).translated (0.0f, 6.0f), 1.5f);

    auto content = getLocalBounds().reduced (18, 16);
    g.setColour (dim);
    g.setFont (mono (13.0f));
    g.drawText (juce::String (pad + 1).paddedLeft ('0', 2), content.removeFromTop (18), juce::Justification::topLeft);
    const float vel = ctx.proc.getPadVelocity (pad);
    if (vel > 0.0f)
        g.drawText ("VEL " + juce::String (juce::roundToInt (vel * 127.0f)), getLocalBounds().reduced (18, 16).removeFromTop (18),
                    juce::Justification::topRight);

    g.setColour (text);
    g.setFont (display (16.0f));
    g.drawFittedText (juce::String (PadMap::names[static_cast<size_t> (pad)]).toUpperCase(),
                      content.removeFromTop (48), juce::Justification::centredLeft, 2);

    g.setFont (mono (14.0f));
    g.setColour (noteText == "--" ? dim : colour);
    g.drawText (noteText, content.withTrimmedBottom (8), juce::Justification::bottomLeft);

    // level meter
    auto m = getLocalBounds().toFloat().reduced (16.0f, 0.0f).removeFromBottom (14.0f).withHeight (3.0f).translated (0.0f, 2.0f);
    g.setColour (panelLo);
    g.fillRoundedRectangle (m, 1.5f);
    if (meter > 0.0f)
    {
        g.setColour (colour.withAlpha (0.9f));
        g.fillRoundedRectangle (m.withWidth (m.getWidth() * meter), 1.5f);
    }
}

//==============================================================================
void showVoicePresetMenu (UiContext& ctx, int pad, juce::Component* target, std::function<void()> afterLoad)
{
    const auto cats = VoicePresets::categoriesFor (pad);
    if (cats.empty())
        return;
    const auto& all = VoicePresets::all();
    juce::PopupMenu m;
    m.addSectionHeader (juce::String (PadMap::names[static_cast<size_t> (pad)]).toUpperCase() + "  //  VOICE PRESETS");
    for (auto c : cats)
    {
        m.addSectionHeader (VoicePresets::categoryName (c));
        for (int i = 0; i < static_cast<int> (all.size()); ++i)
            if (all[static_cast<size_t> (i)].category == c)
                m.addItem (i + 1, all[static_cast<size_t> (i)].name, true,
                           ctx.proc.voicePresetName[static_cast<size_t> (pad)] == all[static_cast<size_t> (i)].name);
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target),
                     [&ctx, pad, after = std::move (afterLoad)] (int r)
                     {
                         if (r <= 0) return;
                         ctx.proc.applyVoicePreset (pad, r - 1);
                         if (ctx.setLcd)
                             ctx.setLcd (juce::String (PadMap::names[static_cast<size_t> (pad)]).toUpperCase() + " <- "
                                             + VoicePresets::all()[static_cast<size_t> (r - 1)].name, lavender);
                         ctx.proc.auditionPad (pad);
                         if (after) after();
                     });
}

//==============================================================================
VoiceStrip::VoiceStrip (UiContext& c, juce::String t, const char* prefix, int pad, bool percStyle, int columns)
    : ctx (c), title (std::move (t)), padIndex (pad), perc (percStyle), cols (columns)
{
    const auto accent = perc ? orchid : violet;
    for (int i = 0; i < Params::numParams; ++i)
        if (juce::String (Params::specs[i].id).upToFirstOccurrenceOf ("_", false, false) == prefix)
        {
            knobs.push_back (std::make_unique<Knob> (ctx, i, accent));
            addAndMakeVisible (*knobs.back());
        }
    hasPresets = ! VoicePresets::categoriesFor (pad).empty();
    padButton = std::make_unique<StripPad> (ctx, pad, true, perc);
    addAndMakeVisible (*padButton);
}

juce::Rectangle<int> VoiceStrip::titleArea() const
{
    return getLocalBounds().withTrimmedTop (8).withHeight (titleHeight).reduced (4, 0);
}

void VoiceStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto accent = perc ? orchid : violet;
    g.setGradientFill (juce::ColourGradient (panel, 0.0f, 0.0f, panelLo, 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (accent.withAlpha (0.18f));
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
    g.setColour (accent);
    juce::Path topBar;
    topBar.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), 3.0f, 3.0f, 3.0f, true, true, false, false);
    g.fillPath (topBar);

    g.setColour (titleHover && hasPresets ? lavender : text);
    g.setFont (display (12.0f));
    auto ta = titleArea();
    if (hasPresets)
    {
        juce::Path arrow;   // preset menu hint
        const float ax = static_cast<float> (ta.getRight()) - 6.0f, ay = static_cast<float> (ta.getCentreY());
        arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour ((titleHover ? lavender : dim).withAlpha (0.9f));
        g.fillPath (arrow);
        g.setColour (titleHover ? lavender : text);
        ta = ta.withTrimmedRight (14).withTrimmedLeft (14);
    }
    g.drawFittedText (title, ta, juce::Justification::centred, 1);
    const auto& preset = ctx.proc.voicePresetName[static_cast<size_t> (padIndex)];
    if (preset.isNotEmpty())
    {
        g.setColour (dim);
        g.setFont (mono (9.5f));
        g.drawFittedText (preset, titleArea().translated (0, 15), juce::Justification::centred, 1);
    }
}

void VoiceStrip::mouseDown (const juce::MouseEvent& e)
{
    if (hasPresets && titleArea().contains (e.getPosition()))
        showVoicePresetMenu (ctx, padIndex, this, [safe = juce::Component::SafePointer<VoiceStrip> (this)]
                             { if (safe != nullptr) safe->repaint(); });
}

void VoiceStrip::mouseMove (const juce::MouseEvent& e)
{
    const bool h = hasPresets && titleArea().contains (e.getPosition());
    if (h != titleHover) { titleHover = h; setMouseCursor (h ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint (titleArea()); }
}

void VoiceStrip::mouseExit (const juce::MouseEvent&)
{
    if (titleHover) { titleHover = false; repaint (titleArea()); }
}

void VoiceStrip::resized()
{
    auto r = getLocalBounds().reduced (6, 0);
    r.removeFromTop (8);
    r.removeFromBottom (10);
    r.removeFromTop (titleHeight + 10);

    padButton->setBounds (r.removeFromBottom (padHeight));
    r.removeFromBottom (6);

    const int gap = 2;
    const int cellW = (r.getWidth() - gap * (cols - 1)) / cols;
    const int rows = (static_cast<int> (knobs.size()) + cols - 1) / cols;
    const int rowH = juce::jmin (rowHeight, (r.getHeight() - 4 * (rows - 1)) / juce::jmax (1, rows));
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int idx = static_cast<int> (i);
        knobs[i]->setBounds (r.getX() + (idx % cols) * (cellW + gap), r.getY() + (idx / cols) * (rowH + 4), cellW, rowH);
    }
}

void VoiceStrip::collectLearnTargets (std::vector<LearnTarget>& out)
{
    for (auto& k : knobs)
        out.push_back ({ k.get(), -1, k->getParamIndex() });
    out.push_back ({ padButton.get(), padButton->getPad(), -1 });
}

//==============================================================================
ParamToggle::ParamToggle (UiContext& c, const char* paramId, const juce::String& label, juce::Colour accent)
    : juce::TextButton (label), paramIndex (SynthProcessor::paramIndexForId (paramId))
{
    setClickingTogglesState (true);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setTooltip (Params::specs[juce::jmax (0, paramIndex)].name);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (c.proc.apvts, paramId, *this);
}

//==============================================================================
TubeDisplay::TubeDisplay (UiContext& c) : ctx (c)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip ("12AX7 tube saturation on the drum bus - click to switch it on or off");
}

void TubeDisplay::mouseDown (const juce::MouseEvent&)
{
    if (auto* p = ctx.proc.apvts.getParameter ("tube_on"))
    {
        const bool on = p->getValue() < 0.5f;
        p->beginChangeGesture();
        p->setValueNotifyingHost (on ? 1.0f : 0.0f);
        p->endChangeGesture();
        if (ctx.setLcd) ctx.setLcd (on ? "TUBE 12AX7  ON" : "TUBE 12AX7  BYPASSED", on ? amber : dim);
    }
}

void TubeDisplay::tick()
{
    const bool on = ctx.proc.apvts.getRawParameterValue ("tube_on")->load() > 0.5f;
    const float drive = ctx.proc.apvts.getRawParameterValue ("tube_drive")->load();
    const float signal = juce::jmin (1.0f, ctx.proc.getTubeGlow() * 1.4f);
    const float target = on ? 0.5f + 0.22f * drive + 0.28f * signal : 0.0f;
    glow += (target - glow) * (target > glow ? 0.10f : 0.05f);   // heater warms up / cools down
    float shownNow = glow;
    if (on && glow > 0.2f) shownNow *= 0.985f + 0.03f * flicker.nextFloat();   // filament flicker
    if (std::abs (shownNow - shown) > 0.004f)
    {
        shown = shownNow;
        repaint();
    }
}

void TubeDisplay::paint (juce::Graphics& g)
{
    const float gl = juce::jlimit (0.0f, 1.0f, shown);
    auto area = getLocalBounds().toFloat();
    const float w = juce::jmin (area.getWidth() * 0.5f, area.getHeight() * 0.3f);
    auto glass = juce::Rectangle<float> (w, area.getHeight() * 0.80f).withCentre ({ area.getCentreX(), area.getY() + area.getHeight() * 0.43f });
    auto base = juce::Rectangle<float> (w * 1.12f, area.getHeight() * 0.12f).withCentre ({ glass.getCentreX(), glass.getBottom() + area.getHeight() * 0.05f });

    // halo
    if (gl > 0.01f)
    {
        juce::ColourGradient halo (amber.withAlpha (0.30f * gl), glass.getCentreX(), glass.getY() + glass.getHeight() * 0.55f,
                                   amber.withAlpha (0.0f), glass.getCentreX() + w * 1.3f, glass.getY() + glass.getHeight() * 0.55f, true);
        g.setGradientFill (halo);
        g.fillEllipse (glass.expanded (w * 0.9f, w * 0.4f));
    }

    // socket and pins
    g.setColour (juce::Colour (0xff17121f));
    g.fillRoundedRectangle (base, 3.0f);
    g.setColour (lavender.withAlpha (0.25f));
    g.drawRoundedRectangle (base, 3.0f, 1.0f);
    g.setColour (dim.withAlpha (0.6f));
    g.setFont (mono (juce::jmax (8.0f, base.getHeight() * 0.55f)));
    g.drawText ("12AX7", base.toNearestInt(), juce::Justification::centred, false);

    // glass envelope
    juce::Path env;
    {
        const float x = glass.getX(), y = glass.getY(), h = glass.getHeight(), r1 = w * 0.5f, r2 = w * 0.12f;
        env.startNewSubPath (x, y + r1);
        env.cubicTo (x, y + r1 * 0.35f, x + w * 0.2f, y, x + w * 0.5f, y);
        env.cubicTo (x + w * 0.8f, y, x + w, y + r1 * 0.35f, x + w, y + r1);
        env.lineTo (x + w, y + h - r2);
        env.quadraticTo (x + w, y + h, x + w - r2, y + h);
        env.lineTo (x + r2, y + h);
        env.quadraticTo (x, y + h, x, y + h - r2);
        env.closeSubPath();
    }
    g.setColour (juce::Colour (0xff120e1c).withAlpha (0.9f));
    g.fillPath (env);

    // getter flash at the top
    auto getter = glass.withHeight (glass.getHeight() * 0.16f);
    juce::Path top;
    {
        auto gr = getter.reduced (2.5f, 1.5f);
        top.startNewSubPath (gr.getX(), gr.getBottom());
        top.cubicTo (gr.getX(), gr.getY(), gr.getX() + gr.getWidth() * 0.25f, gr.getY(), gr.getCentreX(), gr.getY());
        top.cubicTo (gr.getRight() - gr.getWidth() * 0.25f, gr.getY(), gr.getRight(), gr.getY(), gr.getRight(), gr.getBottom());
        top.closeSubPath();
    }
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8c8796), getter.getCentreX(), getter.getY(),
                                             juce::Colour (0xff2a2533), getter.getCentreX(), getter.getBottom(), false));
    g.fillPath (top);

    // mica spacers
    auto inner = glass.reduced (w * 0.12f, 0.0f);
    const float plateTop = glass.getY() + glass.getHeight() * 0.27f, plateBottom = glass.getY() + glass.getHeight() * 0.80f;
    g.setColour (juce::Colour (0xffb9b2c8).withAlpha (0.55f));
    g.fillRect (inner.getX(), plateTop - 4.0f, inner.getWidth(), 2.5f);
    g.fillRect (inner.getX(), plateBottom + 2.0f, inner.getWidth(), 2.5f);

    // two triode sections: heater glow behind, then the plates with a slit
    const float pw = inner.getWidth() * 0.42f;
    for (int t = 0; t < 2; ++t)
    {
        auto plate = juce::Rectangle<float> (pw, plateBottom - plateTop)
                         .withPosition (t == 0 ? inner.getX() : inner.getRight() - pw, plateTop);
        if (gl > 0.01f)
        {
            juce::ColourGradient heat (amber.withAlpha (0.9f * gl), plate.getCentreX(), plate.getCentreY(),
                                       amber.withAlpha (0.0f), plate.getCentreX() + pw * 0.9f, plate.getCentreY(), true);
            g.setGradientFill (heat);
            g.fillEllipse (plate.expanded (pw * 0.35f, pw * 0.1f));
        }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5d5868), plate.getX(), 0.0f,
                                                 juce::Colour (0xff2c2833), plate.getRight(), 0.0f, false));
        g.fillRoundedRectangle (plate, 2.0f);
        auto slit = plate.withSizeKeepingCentre (juce::jmax (2.0f, pw * 0.16f), plate.getHeight() * 0.78f);
        g.setColour (gl > 0.01f ? amber.brighter (0.4f).withAlpha (juce::jmin (1.0f, 0.25f + gl)) : juce::Colour (0xff1a0f10));
        g.fillRoundedRectangle (slit, 1.0f);
        if (gl > 0.01f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.45f * gl));
            g.fillRoundedRectangle (slit.reduced (slit.getWidth() * 0.3f, 2.0f), 1.0f);
        }
    }

    // glass reflections and rim
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.fillRoundedRectangle (glass.withWidth (w * 0.1f).translated (w * 0.12f, glass.getHeight() * 0.12f).withHeight (glass.getHeight() * 0.7f), w * 0.05f);
    g.setColour (lavender.withAlpha (0.35f + 0.25f * gl));
    g.strokePath (env, juce::PathStrokeType (1.2f));
}

//==============================================================================
void LevelMeter::setLevel (float peak)
{
    const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
    const float target = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    const float next = juce::jmax (target, level * 0.86f);
    if (std::abs (next - level) > 0.002f) { level = next; repaint(); }
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient grad (violet.darker (0.3f), 0.0f, r.getBottom(), magenta, 0.0f, r.getY(), false);
    grad.addColour (0.7, lavender);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 2.0f);
    g.setColour (panelLo);
    g.fillRect (r.withHeight (r.getHeight() * (1.0f - level)));
}

void GrMeter::setGr (float db)
{
    const float next = juce::jmax (db, gr * 0.9f);
    if (std::abs (next - gr) > 0.05f) { gr = next; repaint(); }
}

void GrMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (panelLo);
    g.fillRoundedRectangle (r, 2.0f);
    g.setColour (magenta.withAlpha (0.85f));
    g.fillRoundedRectangle (r.withHeight (r.getHeight() * juce::jlimit (0.0f, 1.0f, gr / 12.0f)), 2.0f);
}

//==============================================================================
BusPanel::BusPanel (UiContext& c, bool isCompact)
    : ctx (c), compact (isCompact), tube (c), tubeOn (c, "tube_on", "TUBE", amber)
{
    addAndMakeVisible (tube);
    addAndMakeVisible (tubeOn);
    for (const char* id : { "tube_drive", "room_level", "master_level" })
    {
        knobs.push_back (std::make_unique<Knob> (ctx, SynthProcessor::paramIndexForId (id), juce::String (id) == "tube_drive" ? amber : lavender));
        addAndMakeVisible (*knobs.back());
    }
    addAndMakeVisible (meterL);
    addAndMakeVisible (meterR);
}

void BusPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 10);
    r.removeFromTop (22);
    auto meters = r.removeFromRight (24);
    meterL.setBounds (meters.removeFromLeft (10));
    meterR.setBounds (meters.removeFromRight (10));
    r.removeFromRight (8);
    if (compact)
    {
        // pad view: tube on the left, knobs in a row
        auto left = r.removeFromLeft (r.getHeight() * 2 / 3 + 10);
        tubeOn.setBounds (left.removeFromBottom (22).reduced (4, 0));
        tube.setBounds (left);
        r.removeFromLeft (8);
        const int w = r.getWidth() / static_cast<int> (knobs.size());
        for (auto& k : knobs) k->setBounds (r.removeFromLeft (w));
    }
    else
    {
        // rack view: tube on top, knobs below
        auto knobRow = r.removeFromBottom (64);
        tubeOn.setBounds (r.removeFromBottom (24).withSizeKeepingCentre (90, 22));
        r.removeFromBottom (4);
        tube.setBounds (r);
        const int w = knobRow.getWidth() / static_cast<int> (knobs.size());
        for (auto& k : knobs) k->setBounds (knobRow.removeFromLeft (w));
    }
}

void BusPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (panel, 0.0f, 0.0f, panelLo, 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (magenta.withAlpha (0.2f));
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
    g.setColour (magenta);
    g.fillRoundedRectangle (r.withHeight (3.0f), 2.0f);
    g.setFont (display (12.0f));
    g.drawText ("DRUM BUS // 12AX7", getLocalBounds().reduced (12, 10).removeFromTop (16), juce::Justification::centredLeft);
}

void BusPanel::tick()
{
    tube.tick();
    meterL.setLevel (ctx.proc.getMeter (0));
    meterR.setLevel (ctx.proc.getMeter (1));
}

void BusPanel::collectLearnTargets (std::vector<LearnTarget>& out)
{
    for (auto& k : knobs)
        out.push_back ({ k.get(), -1, k->getParamIndex() });
}
