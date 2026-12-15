// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PluginEditor.h"
#include "FactoryPatches.h"

// Standalone only: autosave (see timerCallback). The holder exists only in the Standalone app.
#if JucePlugin_Build_Standalone
 #include <juce_audio_utils/juce_audio_utils.h>   // AudioDeviceManager etc., needed by the holder's header
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

using namespace Theme;

namespace
{
    constexpr int viewTop = 97;   // below header + tri-colour bar
    constexpr int viewHeight = designHeight - viewTop - 18;

    juce::String padTitle (int pad) { return juce::String (PadMap::names[static_cast<size_t> (pad)]).toUpperCase(); }
    juce::String paramTitle (int param)
    {
        const auto& s = Params::specs[param];
        return groupTitleFor (s.id) + " " + s.knob;
    }
}

//==============================================================================
void LcdDisplay::setPatchText (const juce::String& t)
{
    if (t != patchText) { patchText = t; if (! showingMessage()) repaint(); }
}

void LcdDisplay::showMessage (const juce::String& t, juce::Colour c, int holdMs)
{
    message = t;
    messageColour = c;
    persistent = holdMs < 0;
    messageUntil = juce::Time::getMillisecondCounter() + static_cast<juce::uint32> (juce::jmax (0, holdMs));
    repaint();
}

void LcdDisplay::clearMessage()
{
    message.clear();
    persistent = false;
    repaint();
}

bool LcdDisplay::showingMessage() const
{
    return message.isNotEmpty() && (persistent || juce::Time::getMillisecondCounter() < messageUntil);
}

void LcdDisplay::tick()
{
    if (message.isNotEmpty() && ! showingMessage())
        clearMessage();
}

void LcdDisplay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (lcdBg);
    g.fillRoundedRectangle (r, 3.0f);
    for (int i = 1; i <= 3; ++i)   // inner glow
    {
        g.setColour (violet.withAlpha (0.08f));
        g.drawRoundedRectangle (r.reduced (static_cast<float> (i) * 1.5f), 3.0f, 2.0f);
    }
    g.setColour (lavender);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    const bool msg = showingMessage();
    g.setColour (msg ? messageColour : lavender);
    g.setFont (mono (13.0f));
    g.drawFittedText ((msg ? message : patchText).toUpperCase(), getLocalBounds().reduced (12, 0),
                      juce::Justification::centredLeft, 1, 0.8f);
    if (! msg)
    {
        juce::Path arrow;   // menu hint
        const float ax = static_cast<float> (getWidth()) - 14.0f, ay = static_cast<float> (getHeight()) * 0.5f;
        arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour (lavender.withAlpha (0.6f));
        g.fillPath (arrow);
    }
}

//==============================================================================
void SynthEditor::Canvas::paint (juce::Graphics& g)
{
    // The background is kept at the screen's own pixel scale (the window's size x the display's scaling), so a
    // repaint copies it 1:1. Drawn at the design size, every repaint resampled it through the canvas's scale,
    // which made each small repaint (a meter, a flashing pad) cost as much again as its own drawing.
    const float scale = juce::jlimit (0.25f, 8.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (background.isNull() || std::abs (scale - backgroundScale) > 0.001f)
    {
        backgroundScale = scale;
        background = juce::Image (juce::Image::RGB, static_cast<int> (std::ceil (designWidth * scale)),
                                  static_cast<int> (std::ceil (designHeight * scale)), true);
        juce::Graphics bgG (background);
        bgG.addTransform (juce::AffineTransform::scale (scale));   // exactly the screen's: drawn back 1:1
        // black, with a slate sheen toward the top and a deep purple aura low on the right
        bgG.setGradientFill (juce::ColourGradient (juce::Colour (0xff111318), 0.0f, 0.0f, bg, 0.0f, static_cast<float> (designHeight) * 0.6f, false));
        bgG.fillAll();
        for (auto [cx, cy, rad, alpha] : { std::tuple<float, float, float, float> { 1300.0f, 860.0f, 620.0f, 0.10f },
                                           { 120.0f, 40.0f, 380.0f, 0.07f } })
        {
            juce::ColourGradient haze (violet.withAlpha (alpha), cx, cy, violet.withAlpha (0.0f), cx + rad, cy, true);
            bgG.setGradientFill (haze);
            bgG.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
        }
        // fine brushed-metal grain
        juce::Random grain (7);
        for (int y = 0; y < designHeight; y += 2)
        {
            bgG.setColour (juce::Colours::white.withAlpha (0.006f + 0.008f * grain.nextFloat()));
            bgG.fillRect (0, y, designWidth, 1);
        }

        // logo
        auto logo = juce::Rectangle<int> (20, 16, 420, 40);
        bgG.setFont (display (32.0f, true));
        for (int i = 5; i >= 1; --i)   // deep purple glow
        {
            bgG.setColour (violet.withAlpha (0.06f * static_cast<float> (6 - i)));
            bgG.drawText (Product::name, logo.expanded (i, i), juce::Justification::centredLeft, false);
        }
        bgG.setColour (text);
        bgG.drawText (Product::name, logo, juce::Justification::centredLeft, false);
        bgG.setColour (lavender.withAlpha (0.8f));
        bgG.setFont (mono (11.0f));
        bgG.drawText (Product::tagline, 22, 60, 420, 14, juce::Justification::centredLeft, false);

        // header rule: slate line with a purple glow fading from the left
        const int barY = 84, x0 = 20, bw = designWidth - 40;
        bgG.setColour (slateLine);
        bgG.fillRect (x0, barY, bw, 1);
        juce::ColourGradient bar (violet, static_cast<float> (x0), 0.0f, violet.withAlpha (0.0f), static_cast<float> (x0 + bw * 0.7f), 0.0f, false);
        bgG.setGradientFill (bar);
        bgG.fillRect (x0, barY - 1, bw, 3);
    }
    g.drawImageTransformed (background, juce::AffineTransform::scale (1.0f / backgroundScale));
}

//==============================================================================
SynthEditor::SynthEditor (SynthProcessor& p)
    : AudioProcessorEditor (p), synth (p), ctx (p),
      machineView (ctx), padView (ctx), seqView (ctx), masterView (ctx),
      overlay (ctx, [this] { return currentView(); })
{
    setLookAndFeel (&lnf);
    setWantsKeyboardFocus (true);

    ctx.setLcd       = [this] (const juce::String& t, juce::Colour c) { setLcd (t, c); };
    ctx.padClicked   = [this] (int pad) { padClicked (pad); };
    ctx.armKnobLearn = [this] (int param) { armKnobLearn (param); };

    addAndMakeVisible (canvas);
    canvas.setBounds (0, 0, designWidth, designHeight);

    // header: view tabs
    for (auto* b : { &rackViewButton, &padViewButton, &seqViewButton, &masterViewButton })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (1);
        b->setColour (juce::TextButton::buttonOnColourId, violet);
        canvas.addAndMakeVisible (b);
    }
    masterViewButton.onClick = [this] { if (masterViewButton.getToggleState()) showView (3); };
    rackViewButton.onClick = [this] { if (rackViewButton.getToggleState()) showView (0); };
    padViewButton.onClick = [this] { if (padViewButton.getToggleState()) showView (1); };
    seqViewButton.onClick = [this] { if (seqViewButton.getToggleState()) showView (2); };
    seqView.onEditPad = [this] (int pad) { padView.selectPad (pad); showView (1); };

    // header: pad layout presets (acts as an action menu)
    layoutBox.setTextWhenNothingSelected ("PAD LAYOUT...");
    for (int i = 0; i < static_cast<int> (NoteMap::Layout::numLayouts); ++i)
        layoutBox.addItem (NoteMap::layoutName (static_cast<NoteMap::Layout> (i)), i + 1);
    layoutBox.onChange = [this]
    {
        const int id = layoutBox.getSelectedId();
        if (id <= 0) return;
        const auto layout = static_cast<NoteMap::Layout> (id - 1);
        synth.noteMap.applyLayout (layout);
        setLcd (juce::String ("LAYOUT: ") + NoteMap::layoutName (layout), violet);
        layoutBox.setSelectedId (0, juce::dontSendNotification);
    };
    canvas.addAndMakeVisible (layoutBox);

    learnButton.setClickingTogglesState (true);
    learnButton.setColour (juce::TextButton::buttonOnColourId, learn.darker (0.3f));
    learnButton.onClick = [this] { setLearnMode (learnButton.getToggleState()); };
    canvas.addAndMakeVisible (learnButton);
    canvas.addAndMakeVisible (lcd);
    lcd.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    lcd.onClick = [this] { showPatchMenu(); };
    prevPatch.onClick = [this] { synth.patches.loadNext (-1); updatePatchText(); lcd.clearMessage(); };
    nextPatch.onClick = [this] { synth.patches.loadNext (+1); updatePatchText(); lcd.clearMessage(); };
    canvas.addAndMakeVisible (prevPatch);
    canvas.addAndMakeVisible (nextPatch);
    updatePatchText();

    canvas.addChildComponent (machineView);
    canvas.addChildComponent (padView);
    canvas.addChildComponent (seqView);
    canvas.addChildComponent (masterView);
    canvas.addChildComponent (overlay);
    overlay.onArmed = [this] (const LearnTarget& t)
    {
        if (t.pad >= 0) setLcd ("LEARN: HIT A KEY OR PAD FOR " + padTitle (t.pad), learn);
        else            setLcd ("LEARN: MOVE A KNOB OR FADER FOR " + paramTitle (t.param), learn);
    };
    overlay.onCancelled = [this] { setLcd ("LEARN: CLICK A PAD OR KNOB  //  ESC TO EXIT", learn); };

    for (int i = 0; i < PadMap::numPads; ++i)
        seenHits[static_cast<size_t> (i)] = synth.getHitCount (i);
    seenLearnCount = synth.getLearnCount();
    seenCcLearnCount = synth.getCcLearnCount();

    showView (synth.uiView);
    sendLookAndFeelChange();

    const float savedScale = juce::jlimit (0.5f, 1.25f, synth.uiScale);   // read before any resized() call
    setResizable (true, true);
    setResizeLimits (designWidth / 2, designHeight / 2, designWidth * 5 / 4, designHeight * 5 / 4);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (static_cast<double> (designWidth) / designHeight);
    setSize (juce::roundToInt (designWidth * savedScale), juce::roundToInt (designHeight * savedScale));
    startTimerHz (30);
}

SynthEditor::~SynthEditor()
{
    synth.cancelAllLearning();
    setLookAndFeel (nullptr);
}

SynthView* SynthEditor::currentView()
{
    if (synth.uiView == 3) return &masterView;
    if (synth.uiView == 2) return &seqView;
    return synth.uiView == 1 ? static_cast<SynthView*> (&padView) : static_cast<SynthView*> (&machineView);
}

void SynthEditor::showView (int view)
{
    synth.uiView = juce::jlimit (0, 3, view);
    masterView.setVisible (synth.uiView == 3);
    masterViewButton.setToggleState (synth.uiView == 3, juce::dontSendNotification);
    machineView.setVisible (synth.uiView == 0);
    padView.setVisible (synth.uiView == 1);
    seqView.setVisible (synth.uiView == 2);
    rackViewButton.setToggleState (synth.uiView == 0, juce::dontSendNotification);
    padViewButton.setToggleState (synth.uiView == 1, juce::dontSendNotification);
    seqViewButton.setToggleState (synth.uiView == 2, juce::dontSendNotification);
    currentView()->refreshNotes();
    overlay.repaint();
}

void SynthEditor::setLearnMode (bool on)
{
    ctx.learnMode = on;
    learnButton.setToggleState (on, juce::dontSendNotification);
    synth.cancelAllLearning();
    overlay.setVisible (on);
    overlay.toFront (false);
    if (on) setLcd ("LEARN: CLICK A PAD OR KNOB  //  ESC TO EXIT", learn);
    else    lcd.clearMessage();
}

void SynthEditor::padClicked (int pad)
{
    synth.auditionPad (pad);
    padView.selectPad (pad);
    setLcd (padTitle (pad) + "  //  " + padNoteText (synth.noteMap, pad, true), violet);
}

void SynthEditor::armKnobLearn (int param)
{
    synth.armCcLearn (param);
    setLcd ("LEARN: MOVE A KNOB OR FADER FOR " + paramTitle (param) + "  //  ESC CANCELS", learn);
}

bool SynthEditor::keyPressed (const juce::KeyPress& key)
{
    if (key != juce::KeyPress::escapeKey)
        return false;

    if (synth.getArmedPad() >= 0 || synth.getArmedCcParam() >= 0 || synth.getArmedSlot() >= 0)
    {
        synth.cancelAllLearning();
        setLcd (ctx.learnMode ? "LEARN: CANCELLED  //  CLICK A PAD OR KNOB" : "LEARN: CANCELLED", learn);
        overlay.repaint();
        return true;
    }
    if (ctx.learnMode)
    {
        setLearnMode (false);
        return true;
    }
    return false;
}

void SynthEditor::timerCallback()
{
    // Nothing to draw while the window is hidden or minimised (the Standalone's autosave below still runs).
    const bool showing = isShowing();
    bool learnChanged = false;
    if (showing)
    {
        auto* view = currentView();
        updatePatchText();
        lcd.tick();

        for (int i = 0; i < PadMap::numPads; ++i)
        {
            const int hits = synth.getHitCount (i);
            if (hits != seenHits[static_cast<size_t> (i)])
            {
                seenHits[static_cast<size_t> (i)] = hits;
                view->flashPad (i);
            }
        }
        view->tick();
        view->refreshNotes();

        if (const int n = synth.getLearnCount(); n != seenLearnCount)
        {
            seenLearnCount = n;
            learnChanged = true;
            const int note = synth.getLastLearnedNote();
            const int pad = synth.noteMap.padForNote (note);
            if (const int slot = synth.slotForNote (note); slot >= 0)
                setLcd ("PATTERN " + juce::String (slot + 1) + " <- KEY " + noteName (note), learn);
            else if (pad >= 0)
                setLcd (padTitle (pad) + " <- NOTE " + noteName (note), learn);
        }
        if (const int n = synth.getCcLearnCount(); n != seenCcLearnCount)
        {
            seenCcLearnCount = n;
            learnChanged = true;
            const int cc = synth.getLastLearnedCc();
            for (int i = 0; i < Params::numParams; ++i)
                if (synth.ccForParam (i) == cc)
                    setLcd (paramTitle (i) + " <- CC " + juce::String (cc), learn);
        }
    }
    ++tickCount;
    if (showing && overlay.isVisible() && (learnChanged || tickCount % 3 == 0))
        overlay.repaint();
    adaptFrameRate();

   #if JucePlugin_Build_Standalone
    // The Standalone only saves its state when the window is closed normally, so a crash or a forced quit
    // would lose new patterns and tweaks. Every 2 s, if anything changed, hand the state to the app's
    // settings file (which writes it to disk a few seconds later).
    if (tickCount % 60 == 0 && juce::JUCEApplicationBase::isStandaloneApp())
        if (auto* holder = juce::StandalonePluginHolder::getInstance())
        {
            juce::MemoryBlock state;
            synth.getStateInformation (state);
            if (state != lastAutosave)
            {
                holder->savePluginState();
                lastAutosave = state;
            }
        }
   #endif
}

// The safety valve: paint() runs first and paintOverChildren() last in every frame the host draws, so between
// them is what a frame costs its UI thread. If frames get slow (a big window on a slow machine, Direct2D
// falling back to software, another plugin's window busy too), the editor lowers its own rate (30, 20 or
// 12 frames a second) so the host keeps time to do its own work, and raises it again when they're quick.
void SynthEditor::paint (juce::Graphics&)
{
    frameStart = juce::Time::getMillisecondCounterHiRes();
}

void SynthEditor::paintOverChildren (juce::Graphics&)
{
    if (frameStart > 0.0)
    {
        const double ms = juce::Time::getMillisecondCounterHiRes() - frameStart;
        frameMs = frameMs <= 0.0 ? ms : frameMs * 0.8 + ms * 0.2;
        paintedMs += ms;
        ++paintedFrames;
        static const bool report = juce::SystemStats::getEnvironmentVariable ("SYNTH_PAINT_REPORT", {}).isNotEmpty();
        if (report)   // tests: each frame's paint time on stderr
            std::fprintf (stderr, "frame %.2f ms\n", ms);
        frameStart = 0.0;
    }
}

void SynthEditor::adaptFrameRate()
{
    const int hz = getTimerInterval() > 0 ? juce::roundToInt (1000.0 / getTimerInterval()) : 30;
    int want = hz;
    if (frameMs > 22.0)      want = 12;
    else if (frameMs > 14.0) want = juce::jmin (hz, 20);
    else if (frameMs < 8.0)  want = hz >= 20 ? 30 : 20;
    if (want != hz)
        startTimerHz (want);
}

void SynthEditor::resized()
{
    if (getWidth() <= 0)
        return;
    const float scale = static_cast<float> (getWidth()) / static_cast<float> (designWidth);
    canvas.setTransform (juce::AffineTransform::scale (scale));
    synth.uiScale = scale;

    // header controls, right-aligned, in design coordinates
    auto header = juce::Rectangle<int> (20, 28, designWidth - 40, 34);
    learnButton.setBounds (header.removeFromRight (120));
    header.removeFromRight (10);
    layoutBox.setBounds (header.removeFromRight (190));
    header.removeFromRight (10);
    nextPatch.setBounds (header.removeFromRight (26).reduced (4, 8));
    header.removeFromRight (2);
    lcd.setBounds (header.removeFromRight (300));
    header.removeFromRight (2);
    prevPatch.setBounds (header.removeFromRight (26).reduced (4, 8));
    header.removeFromRight (16);
    masterViewButton.setBounds (header.removeFromRight (90));
    header.removeFromRight (6);
    seqViewButton.setBounds (header.removeFromRight (100));
    header.removeFromRight (6);
    padViewButton.setBounds (header.removeFromRight (100));
    header.removeFromRight (6);
    rackViewButton.setBounds (header.removeFromRight (100));

    const juce::Rectangle<int> viewArea (0, viewTop, designWidth, viewHeight);
    machineView.setBounds (viewArea);
    padView.setBounds (viewArea);
    seqView.setBounds (viewArea);
    masterView.setBounds (viewArea);
    overlay.setBounds (viewArea);
}

//==============================================================================
// Patches
void SynthEditor::updatePatchText()
{
    auto& pm = synth.patches;
    const int n = pm.getDisplayNumber();
    if (pm.getCurrentName() != shownPatch)   // a kit was loaded: show its voice presets' names on the strips
    {
        shownPatch = pm.getCurrentName();
        for (auto& name : synth.voicePresetName) name.clear();
        const int i = pm.getCurrentIndex();
        const auto& entries = pm.getEntries();
        if (i >= 0 && i < static_cast<int> (entries.size()) && entries[static_cast<size_t> (i)].factory
            && entries[static_cast<size_t> (i)].factoryIndex >= 1)
        {
            const auto& kit = FactoryPatches::kits()[static_cast<size_t> (entries[static_cast<size_t> (i)].factoryIndex - 1)];
            for (int slot = 0; slot < 16; ++slot)
                for (int pad = 0; pad < PadMap::numPads; ++pad)
                    if (juce::String (Params::voicePrefixes[pad]) == FactoryPatches::kitSlots[slot])
                        synth.voicePresetName[static_cast<size_t> (pad)] = kit.presets[slot];
        }
        machineView.repaint();
        padView.repaint();
    }
    lcd.setPatchText ("PATCH " + (n > 0 ? juce::String (n).paddedLeft ('0', 2) : juce::String ("--"))
                      + " // " + pm.getCurrentName() + (pm.isModified() ? " *" : ""));
}

void SynthEditor::showPatchMenu()
{
    auto& pm = synth.patches;
    pm.refresh();   // pick up patches saved from other instances
    const auto& entries = pm.getEntries();

    enum { saveId = 1, saveAsId, deleteId, folderId, loadBase = 1000 };
    juce::PopupMenu m;
    m.addSectionHeader ("FACTORY");
    for (int i = 0; i < static_cast<int> (entries.size()); ++i)
        if (entries[static_cast<size_t> (i)].factory)
            m.addItem (loadBase + i, entries[static_cast<size_t> (i)].name, true, i == pm.getCurrentIndex());
    m.addSectionHeader ("USER");
    if (static_cast<int> (entries.size()) == pm.getNumFactory())
        m.addItem (-1, "(no user patches yet - use Save As)", false);
    for (int i = 0; i < static_cast<int> (entries.size()); ++i)
        if (! entries[static_cast<size_t> (i)].factory)
            m.addItem (loadBase + i, entries[static_cast<size_t> (i)].name, true, i == pm.getCurrentIndex());
    m.addSeparator();
    m.addItem (saveId, "Save \"" + pm.getCurrentName() + "\"", pm.isCurrentUserPatch());
    m.addItem (saveAsId, "Save As...");
    m.addItem (deleteId, "Delete \"" + pm.getCurrentName() + "\"...", pm.isCurrentUserPatch());
    m.addSeparator();
    m.addItem (folderId, "Open patch folder");

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&lcd),
                     [safe = juce::Component::SafePointer<SynthEditor> (this)] (int r)
                     {
                         if (safe == nullptr || r == 0) return;
                         auto& p = safe->synth.patches;
                         if (r >= loadBase)
                         {
                             if (! p.load (r - loadBase))
                                 safe->setLcd ("COULDN'T READ THAT PATCH FILE", magenta);
                             else
                                 safe->lcd.clearMessage();
                         }
                         else if (r == saveId)   safe->saveTo (p.getCurrentName());
                         else if (r == saveAsId) safe->saveAsDialog();
                         else if (r == deleteId) safe->confirmDelete();
                         else if (r == folderId)
                         {
                             const auto folder = PatchManager::getUserFolder();
                             folder.createDirectory();
                             folder.startAsProcess();
                         }
                         safe->updatePatchText();
                     });
}

void SynthEditor::saveAsDialog()
{
    auto* w = new juce::AlertWindow ("SAVE PATCH", "Name for this patch:", juce::MessageBoxIconType::NoIcon, this);
    const auto& pm = synth.patches;
    w->addTextEditor ("name", pm.isCurrentUserPatch() || pm.getCurrentName() != "INIT" ? pm.getCurrentName() : "MY PATCH");
    w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    w->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<SynthEditor> (this), w] (int result)
        {
            if (safe == nullptr || result != 1) return;
            const auto name = PatchManager::sanitiseName (w->getTextEditorContents ("name"));
            if (name.isEmpty()) { safe->setLcd ("PATCH NAME CAN'T BE EMPTY", magenta); return; }

            if (safe->synth.patches.userPatchExists (name) && name != safe->synth.patches.getCurrentName())
            {
                juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                                  .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                                  .withTitle ("REPLACE PATCH?")
                                                  .withMessage ("A patch called \"" + name + "\" already exists. Replace it?")
                                                  .withButton ("REPLACE").withButton ("CANCEL")
                                                  .withAssociatedComponent (safe.getComponent()),
                                              [safe, name] (int r) { if (safe != nullptr && r == 1) safe->saveTo (name); });
                return;
            }
            safe->saveTo (name);
        }), true);
}

void SynthEditor::saveTo (const juce::String& name)
{
    if (synth.patches.saveUser (name))
        setLcd ("SAVED: " + PatchManager::sanitiseName (name), violet);
    else
        setLcd ("COULDN'T SAVE - CHECK THE PATCH FOLDER", magenta);
    updatePatchText();
}

void SynthEditor::confirmDelete()
{
    const auto name = synth.patches.getCurrentName();
    juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                      .withIconType (juce::MessageBoxIconType::WarningIcon)
                                      .withTitle ("DELETE PATCH?")
                                      .withMessage ("Delete the patch \"" + name + "\"? The current sound stays loaded.")
                                      .withButton ("DELETE").withButton ("CANCEL")
                                      .withAssociatedComponent (this),
                                  [safe = juce::Component::SafePointer<SynthEditor> (this), name] (int r)
                                  {
                                      if (safe == nullptr || r != 1) return;
                                      auto& pm = safe->synth.patches;
                                      if (pm.deleteUser (pm.getCurrentIndex()))
                                          safe->setLcd ("DELETED: " + name, violet);
                                      safe->updatePatchText();
                                  });
}
