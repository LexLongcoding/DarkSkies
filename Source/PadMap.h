// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <array>

// 16 pads, laid out like Cubase's drum pads: pad 1 is note 36 (C1) at the bottom-left, counting up
// chromatically to pad 16 = note 51 (D#2) at the top-right. Every sound sits on the note whose General MIDI
// role matches it (36 kick, 37 side stick, 38 snare, 39 clap, 40 electric snare, 41 low floor tom, 42 closed
// hat, 46 open hat, 48 hi-mid tom, 49 crash, 51 ride). The five sounds GM has no slot for in 36-51 take the
// remaining notes (43, 44, 45, 47, 50). More GM notes (35, 52-82) also reach the right pads - see NoteMap.
//
//   top      | 48 Hi Tom   | 49 Crash   | 50 Zap        | 51 Ride     |
//            | 44 Shaker   | 45 Phantom | 46 Open Hat   | 47 Bell     |
//            | 40 Snare 2  | 41 Lo Tom  | 42 Closed Hat | 43 Kick 2   |
//   bottom   | 36 Kick 1   | 37 Rim     | 38 Snare 1    | 39 Clap     |
namespace PadMap
{
    constexpr int numPads = 16;
    constexpr int firstNote = 36;   // pad p = note firstNote + p

    enum PadIndex : int
    {
        Kick1 = 0, Rim, Snare1, Clap,
        Snare2, LoTom, ClosedHat, Kick2,
        Shaker, Phantom, OpenHat, Bell,
        HiTom, Crash, Zap, Ride
    };

    constexpr std::array<const char*, numPads> names {{
        "Kick 1", "Rim", "Snare 1", "Clap",
        "Snare 2", "Lo Tom", "Closed Hat", "Kick 2",
        "Shaker", "Phantom", "Open Hat", "Bell",
        "Hi Tom", "Crash", "Zap", "Ride" }};

    // Core instruments (the four specialised engines) vs the added percussion / FX pads - drawn in
    // different colours.
    constexpr bool isCore (int pad)
    {
        return pad == Kick1 || pad == Kick2 || pad == Snare1 || pad == Snare2 || pad == ClosedHat || pad == OpenHat
            || pad == Ride || pad == Crash || pad == LoTom || pad == HiTom;
    }
}
