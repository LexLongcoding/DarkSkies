**Dark Skies - Digital Drum Synthesizer**: a synthesized (sample-free) drum instrument for modern dark techno.
VST3 + Standalone, Windows + Linux. Free and open source (AGPL-3.0-or-later).

## 0.2.3 - fix: patterns stop with the trigger key
- **Fixed: a pattern now stops when its trigger key's note ends.** Before, releasing a slot's trigger key
  (or the DAW's note ending) handed playback back to the selected pattern whenever SOURCE was INT or BOTH,
  so the sequence carried on with the DAW; with PLAY on it carried on too. Now a trigger key takes over: from
  the first key until the DAW stops, patterns play only while a key is held, and the note-off stops the pattern
  right there, including swung, rolled or shifted hits still to come. A key also switches PLAY off. With no
  trigger keys used, SOURCE INT / BOTH play the selected pattern with the DAW as before.

## 0.2.2 - fix: clicking pads didn't play them
- **Fixed:** clicking a pad tile (PAD VIEW) or a voice's note bar (RACK VIEW) didn't play the voice - only the
  sequencer and MIDI notes did. The click was queued and then cleared before the block was played.
- Tests now click every pad tile and note bar in the real editor and check each voice sounds, and play MIDI
  notes and clicks with the DAW stopped and playing.

## 0.2.1 - fix: Cubase couldn't close
- **Fixed:** with Dark Skies in a project, Cubase (and other hosts on Windows) could hang when closing. The knob
  artwork (the abalone images) was kept in static storage and released while Windows unloaded the plug-in,
  after JUCE's Direct2D graphics had shut down. It now belongs to the editor and is freed when the last
  editor closes. Sound and presets are unchanged.
- New VST3 host test (`Tests/host_test.cpp`): loads, plays, deletes and unloads the plug-in three times and checks
  the host exits.

## 0.2.0 - kits and presets
- **53 kits** (was 6): 52 factory kits built from the voice presets, each with its own drum-bus character
  (CLEAN, WARM, HOT, CRUSH, HALL, TIGHT, WIDE) and gain-staged so every kit plays at a similar loudness with
  peaks below the output protection. Loading a kit shows each voice's preset name under its title.
- **120 voice presets** (was 49) in 12 categories - new: Rims + Wood, Claps, Shakers, Bells, Zaps, Phantoms,
  plus more kicks, snares, hats, rides / crashes and toms.
- OUTPUT LEVEL now defaults to 60% for more headroom.
- Manual: kit list with bus characters, every voice preset by category.

## 0.1.0 - first build
- 16 voices on 16 pads, General MIDI layout (pad 1 = note 36 / C1, like Cubase's drum pads).
- Four engines: hybrid kick (BODY / PUNCH / CLICK + WEIGHT macro), dual-resonator snare, six-operator
  FM cymbal (6 algorithms), three-mode tom resonator; plus rim, clap, shaker, bell, zap and phantom.
- Polyphonic voices: overlapping hits and natural cymbal tails; closed hat chokes open hat.
- Drum bus: 12AX7 tube (glows when engaged) -> transient shaper -> bus compressor; dark room with per-voice
  sends; stereo width with mono lows; output protection.
- Step sequencer (from DECU6000): 16 patterns, per-voice length 1-32 steps (polyrhythm), velocity, accent,
  probability, roll, shift, swing, live roll, song mode, trigger keys, pattern files.
- Multi-out: one stereo output per pad besides the main output.
- 49 voice presets in six categories; 6 kits.
