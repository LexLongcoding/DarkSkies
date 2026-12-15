// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Editor screenshots + paint cost + an offline demo render (no DAW needed).
//   cmake -B build -DSYNTH_BUILD_BENCH=ON && cmake --build build --target SynthPaintBench
//   ./SynthPaintBench <output folder>
// Writes view_rack.png, view_pad.png, view_seq.png, view_master.png, demo_loop.wav (a 4-bar pattern
// played by the internal sequencer through the whole bus) and prints the paint times.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    out.createDirectory();

    SynthProcessor p;
    p.setPlayConfigDetails (0, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);

    // MIDI notes and clicked pads must play whether the DAW is stopped or playing (SOURCE = BOTH, the default)
    {
        struct FakeHost : juce::AudioPlayHead
        {
            bool playing = false; double ppq = 0.0;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo i; i.setBpm (128.0); i.setIsPlaying (playing); i.setPpqPosition (ppq); i.setTimeInSamples ((juce::int64) (ppq * 22500));
                return i;
            }
        } host;
        p.setPlayHead (&host);
        auto silence = [&p] { for (int i = 0; i < 400; ++i) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); } };
        auto run = [&] (bool playing, bool midi, int pad)
        {
            silence();
            host.playing = playing;
            juce::MidiBuffer m;
            if (midi) m.addEvent (juce::MidiMessage::noteOn (10, PadMap::firstNote + pad, (juce::uint8) 110), 10);
            else p.auditionPad (pad);
            double peak = 0.0;
            for (int i = 0; i < 20; ++i)
            {
                juce::AudioBuffer<float> b (2, 512);
                p.processBlock (b, m); m.clear();
                if (playing) host.ppq += 512.0 / 22500.0;
                peak = juce::jmax (peak, (double) b.getMagnitude (0, 512));
            }
            host.playing = false;
            return peak;
        };
        for (bool playing : { false, true })
            for (bool midi : { true, false })
            {
                const double pk = run (playing, midi, PadMap::Snare1);
                std::printf ("%s %s %s -> peak %.3f\n", pk > 0.05 ? "PASS" : "FAIL", midi ? "MIDI note" : "clicked pad",
                             playing ? "(DAW playing)" : "(DAW stopped)", pk);
            }
        p.setPlayHead (nullptr);
        silence();
    }

    // a demo pattern in slot 1: polyrhythmic hats (length 7 / 5), 32-step kick + snare
    auto& pat = p.sequencer.patterns[0];
    using namespace PadMap;
    for (int s = 0; s < 32; s += 4) pat.velocity[Kick1][s] = 110;
    pat.velocity[Kick2][0] = 90; pat.velocity[Kick2][16] = 90;
    for (int s : { 4, 12, 20, 28 }) pat.velocity[Snare1][s] = 100;
    pat.velocity[Snare2][31] = 70; pat.roll[Snare2][31] = 2;
    for (int s = 2; s < 32; s += 4) pat.velocity[OpenHat][s] = 95;
    for (int s = 0; s < 7; ++s) pat.velocity[ClosedHat][s] = (s % 2 == 0) ? 100 : 60;
    pat.length[ClosedHat] = 7;
    pat.velocity[Ride][0] = 80; pat.velocity[Ride][3] = 70; pat.length[Ride] = 5;
    pat.velocity[Crash][0] = 100;
    pat.velocity[LoTom][26] = 100; pat.velocity[HiTom][29] = 100; pat.velocity[HiTom][30] = 90;
    pat.velocity[Rim][14] = 90; pat.velocity[Clap][12] = 100; pat.velocity[Clap][28] = 100;
    for (int s = 1; s < 32; s += 2) pat.velocity[Shaker][s] = 70;
    pat.velocity[Bell][10] = 80; pat.length[Bell] = 11;
    pat.velocity[Zap][23] = 90; pat.velocity[Phantom][0] = 90;
    pat.shuffle = 20;
    for (int t : { (int) Kick1, (int) Kick2, (int) Snare1, (int) Snare2, (int) OpenHat, (int) Crash, (int) LoTom, (int) HiTom,
                   (int) Rim, (int) Clap, (int) Shaker, (int) Zap, (int) Phantom })
        pat.length[t] = 32;
    pat.velocity[Crash][0] = 100;

    // render 4 bars at 128 BPM on the own clock (PLAY)
    {
        p.playRequested = true;
        auto* tempo = p.apvts.getParameter ("seq_tempo");
        tempo->setValueNotifyingHost (tempo->convertTo0to1 (128.0f));
        if (auto* sync = p.apvts.getParameter ("seq_sync")) sync->setValueNotifyingHost (0.0f);
        const int total = (int) (48000.0 * 60.0 / 128.0 * 16.0 + 48000.0 * 2.0);
        juce::AudioBuffer<float> all (2, total), block (2, 512);
        juce::MidiBuffer midi;
        double peak = 0.0;
        const auto t0 = juce::Time::getHighResolutionTicks();
        for (int pos = 0; pos < total; pos += 512)
        {
            const int n = juce::jmin (512, total - pos);
            juce::AudioBuffer<float> b (2, n);
            if (pos > (int) (48000.0 * 60.0 / 128.0 * 16.0)) p.playRequested = false;
            p.processBlock (b, midi);
            for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, b, c, 0, n);
            peak = juce::jmax (peak, (double) b.getMagnitude (0, n));
        }
        const double secs = (double) (juce::Time::getHighResolutionTicks() - t0) / (double) juce::Time::getHighResolutionTicksPerSecond();
        std::printf ("demo: %d samples, peak %.3f, rendered in %.2f s (%.1f%% of real time)\n", total, peak, secs, 100.0 * secs / (total / 48000.0));
        juce::WavAudioFormat wav;
        auto file = out.getChildFile ("demo_loop.wav");
        file.deleteFile();
        if (auto stream = std::unique_ptr<juce::OutputStream> (file.createOutputStream()))
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), 48000.0, 2, 24, {}, 0)))
            {
                stream.release();
                w->writeFromAudioSampleBuffer (all, 0, total);
            }
    }

    // every factory kit: play the demo pattern for 2 bars, check level and sanity
    {
        int problems = 0;
        for (int k = 0; k < (int) p.patches.getEntries().size(); ++k)
        {
            if (! p.patches.getEntries()[(size_t) k].factory) continue;
            p.patches.load (k);
            p.reset();
            const bool calibrate = juce::SystemStats::getEnvironmentVariable ("KIT_CALIBRATE", {}).isNotEmpty();
            float kitLevel = p.apvts.getRawParameterValue ("master_level")->load();
            if (calibrate)   // measure unprotected at unity, print the level that stages this kit
            {
                p.apvts.getParameter ("master_protect")->setValueNotifyingHost (0.0f);
                p.apvts.getParameter ("master_level")->setValueNotifyingHost (1.0f);
            }
            p.playRequested = true;
            double peak = 0.0, sum = 0.0; long n = 0; bool bad = false;
            const int total = (int) (48000.0 * 60.0 / 128.0 * 8.0);
            for (int pos = 0; pos < total; pos += 512)
            {
                juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
                p.processBlock (b, m);
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < 512; ++i)
                    {
                        const float v = b.getSample (c, i);
                        bad |= ! std::isfinite (v);
                        peak = juce::jmax (peak, (double) std::abs (v)); sum += v * v; ++n;
                    }
            }
            p.playRequested = false;
            for (int i = 0; i < 200; ++i) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); }
            const double rmsDb = 10.0 * std::log10 (sum / (double) n + 1e-12);
            if (calibrate)
            {
                const double lv = juce::jlimit (0.25, 1.0, juce::jmin (0.89 / peak, std::pow (10.0, (-14.0 - rmsDb) / 20.0)));
                std::printf ("CAL %s|%.2f\n", p.patches.getEntries()[(size_t) k].name.toRawUTF8(), lv);
                juce::ignoreUnused (kitLevel);
            }
            const bool flag = bad || peak > 0.985 || rmsDb < -30.0;
            problems += flag ? 1 : 0;
            std::printf ("%s kit %-22s peak %.3f  rms %6.1f dB\n", flag ? "!!" : "  ",
                         p.patches.getEntries()[(size_t) k].name.toRawUTF8(), peak, rmsDb);
        }
        std::printf ("kits checked, %d flagged\n", problems);
        p.patches.load (0);
    }

    // trigger some pads so meters / glow show something, then screenshot each view
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (Theme::designWidth, Theme::designHeight);
    auto* editor = dynamic_cast<SynthEditor*> (ed.get());
    p.voicePresetName[Kick1] = "WAREHOUSE BOOM";
    const char* names[] = { "view_rack.png", "view_pad.png", "view_seq.png", "view_master.png" };
    for (int v = 0; v < 4; ++v)
    {
        editor->showView (v);
        for (int i = 0; i < 20; ++i)   // a few frames: let the tube warm up
        {
            juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
            if (i == 0) { p.playRequested = true; }
            p.processBlock (b, m);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
            editor->tickView();
        }
        const auto t0 = juce::Time::getHighResolutionTicks();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const double ms = (double) (juce::Time::getHighResolutionTicks() - t0) * 1000.0 / (double) juce::Time::getHighResolutionTicksPerSecond();
        std::printf ("%-16s full paint %.1f ms\n", names[v], ms);
        juce::PNGImageFormat png;
        auto f = out.getChildFile (names[v]);
        f.deleteFile();
        if (auto s = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            png.writeImageToStream (img, *s);
    }
    p.playRequested = false;

    // a real mouse click on each rack strip's note bar and each pad tile must play its voice
    {
        std::vector<PadControl*> controls;
        std::function<void (juce::Component*)> collect = [&] (juce::Component* c)
        {
            if (auto* pc = dynamic_cast<PadControl*> (c)) controls.push_back (pc);
            for (auto* ch : c->getChildren()) collect (ch);
        };
        int ok = 0, total = 0;
        for (int v : { 0, 1 })   // rack view (note bars), pad view (tiles)
        {
            editor->showView (v);
            controls.clear();
            collect (ed.get());
            for (auto* pc : controls)
            {
                if (! pc->isShowing() && ! pc->isVisible()) continue;
                for (int i = 0; i < 300; ++i) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); }
                auto src = juce::Desktop::getInstance().getMainMouseSource();
                const auto pos = pc->getLocalBounds().getCentre().toFloat();
                juce::MouseEvent e (src, pos, juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                    pc, pc, juce::Time::getCurrentTime(), pos, juce::Time::getCurrentTime(), 1, false);
                pc->mouseDown (e);
                double peak = 0.0;
                for (int i = 0; i < 80; ++i) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); peak = juce::jmax (peak, (double) b.getMagnitude (0, 512)); }
                ++total; ok += peak > 0.01 ? 1 : 0;
                if (peak <= 0.01) std::printf ("FAIL click on %s (%s) silent\n", PadMap::names[(size_t) pc->getPad()], v == 0 ? "rack" : "pad view");
            }
        }
        std::printf ("%s mouse clicks: %d of %d pads / note bars played their voice\n", ok == total && total > 0 ? "PASS" : "FAIL", ok, total);
    }
    ed.reset();
    return 0;
}
