// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <array>

// Single source of truth for every sound parameter. The processor builds its APVTS layout from this table;
// the editor uses it for knob labels and grouping; patches and MIDI CC learn save by these IDs.
// Each voice's knobs appear in table order (rack strips, pad view).
namespace Params
{
    enum class Unit { Percent, Hz, Time, Semitones, Ratio, Integer, Toggle, Bipolar, Decibels, Milliseconds, Algorithm, Width };

    struct Spec
    {
        const char* id;      // APVTS parameter ID (also the CC-map key)
        const char* name;    // full name shown to the host
        const char* knob;    // short knob label
        float min, max;
        float centre;        // skew centre; <= 0 means linear
        float def;
        Unit unit;
    };

    // Groups (in display order) - the ID prefix before the first '_'.
    struct Group { const char* prefix; const char* title; };
    // The first 16 groups are the pads, in PadMap order.
    constexpr std::array<Group, 22> groups {{
        { "k1", "KICK 1" }, { "rim", "RIM" }, { "sn1", "SNARE 1" }, { "clap", "CLAP" },
        { "sn2", "SNARE 2" }, { "toml", "LO TOM" }, { "hhc", "CLOSED HAT" }, { "k2", "KICK 2" },
        { "shaker", "SHAKER" }, { "phantom", "PHANTOM" }, { "hho", "OPEN HAT" }, { "bell", "BELL" },
        { "tomh", "HI TOM" }, { "crash", "CRASH" }, { "zap", "ZAP" }, { "ride", "RIDE" },
        { "tube", "TUBE 12AX7" }, { "trans", "TRANSIENT" }, { "comp", "COMPRESSOR" }, { "room", "ROOM" },
        { "width", "STEREO" }, { "master", "OUTPUT" } }};

    using U = Unit;
    constexpr Spec specs[] = {
        //--- KICK 1: main foundation
        { "k1_tune",   "Kick 1 Tune",    "TUNE",   30.0f, 90.0f, 50.0f, 47.0f, U::Hz },
        { "k1_weight", "Kick 1 Weight",  "WEIGHT", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "k1_body",   "Kick 1 Body",    "BODY",   0.0f, 1.0f, 0.0f, 0.65f, U::Percent },
        { "k1_punch",  "Kick 1 Punch",   "PUNCH",  0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "k1_click",  "Kick 1 Click",   "CLICK",  0.0f, 1.0f, 0.0f, 0.35f, U::Percent },
        { "k1_drop",   "Kick 1 Pitch Drop","DROP", 0.0f, 1.0f, 0.0f, 0.45f, U::Percent },
        { "k1_decay",  "Kick 1 Decay",   "DECAY",  0.1f, 3.0f, 0.6f, 0.65f, U::Time },
        { "k1_drive",  "Kick 1 Drive",   "DRIVE",  0.0f, 1.0f, 0.0f, 0.2f, U::Percent },
        { "k1_tone",   "Kick 1 Tone",    "TONE",   0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "k1_level",  "Kick 1 Level",   "LEVEL",  0.0f, 1.0f, 0.0f, 0.85f, U::Percent },
        { "k1_send",   "Kick 1 Room Send","SEND",  0.0f, 1.0f, 0.0f, 0.0f, U::Percent },

        //--- KICK 2: secondary / sub kick
        { "k2_tune",   "Kick 2 Tune",    "TUNE",   30.0f, 90.0f, 50.0f, 42.0f, U::Hz },
        { "k2_weight", "Kick 2 Weight",  "WEIGHT", 0.0f, 1.0f, 0.0f, 0.85f, U::Percent },
        { "k2_body",   "Kick 2 Body",    "BODY",   0.0f, 1.0f, 0.0f, 0.85f, U::Percent },
        { "k2_punch",  "Kick 2 Punch",   "PUNCH",  0.0f, 1.0f, 0.0f, 0.25f, U::Percent },
        { "k2_click",  "Kick 2 Click",   "CLICK",  0.0f, 1.0f, 0.0f, 0.12f, U::Percent },
        { "k2_drop",   "Kick 2 Pitch Drop","DROP", 0.0f, 1.0f, 0.0f, 0.3f, U::Percent },
        { "k2_decay",  "Kick 2 Decay",   "DECAY",  0.1f, 3.0f, 0.6f, 1.1f, U::Time },
        { "k2_drive",  "Kick 2 Drive",   "DRIVE",  0.0f, 1.0f, 0.0f, 0.1f, U::Percent },
        { "k2_tone",   "Kick 2 Tone",    "TONE",   0.0f, 1.0f, 0.0f, 0.35f, U::Percent },
        { "k2_level",  "Kick 2 Level",   "LEVEL",  0.0f, 1.0f, 0.0f, 0.75f, U::Percent },
        { "k2_send",   "Kick 2 Room Send","SEND",  0.0f, 1.0f, 0.0f, 0.0f, U::Percent },

        //--- SNARE 1: main snare
        { "sn1_tune",    "Snare 1 Tune",    "TUNE",    120.0f, 400.0f, 200.0f, 185.0f, U::Hz },
        { "sn1_body",    "Snare 1 Body",    "BODY",    0.0f, 1.0f, 0.0f, 0.6f, U::Percent },
        { "sn1_noise",   "Snare 1 Noise",   "NOISE",   0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "sn1_snap",    "Snare 1 Snap",    "SNAP",    0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "sn1_decay",   "Snare 1 Decay",   "DECAY",   0.05f, 1.2f, 0.3f, 0.28f, U::Time },
        { "sn1_tone",    "Snare 1 Tone",    "TONE",    0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "sn1_drive",   "Snare 1 Drive",   "DRIVE",   0.0f, 1.0f, 0.0f, 0.25f, U::Percent },
        { "sn1_balance", "Snare 1 Balance", "BALANCE", 0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "sn1_level",   "Snare 1 Level",   "LEVEL",   0.0f, 1.0f, 0.0f, 0.8f, U::Percent },
        { "sn1_send",    "Snare 1 Room Send","SEND",   0.0f, 1.0f, 0.0f, 0.12f, U::Percent },

        //--- SNARE 2: alternate snare (tight, bright)
        { "sn2_tune",    "Snare 2 Tune",    "TUNE",    120.0f, 400.0f, 200.0f, 245.0f, U::Hz },
        { "sn2_body",    "Snare 2 Body",    "BODY",    0.0f, 1.0f, 0.0f, 0.45f, U::Percent },
        { "sn2_noise",   "Snare 2 Noise",   "NOISE",   0.0f, 1.0f, 0.0f, 0.7f, U::Percent },
        { "sn2_snap",    "Snare 2 Snap",    "SNAP",    0.0f, 1.0f, 0.0f, 0.7f, U::Percent },
        { "sn2_decay",   "Snare 2 Decay",   "DECAY",   0.05f, 1.2f, 0.3f, 0.18f, U::Time },
        { "sn2_tone",    "Snare 2 Tone",    "TONE",    0.0f, 1.0f, 0.0f, 0.7f, U::Percent },
        { "sn2_drive",   "Snare 2 Drive",   "DRIVE",   0.0f, 1.0f, 0.0f, 0.35f, U::Percent },
        { "sn2_balance", "Snare 2 Balance", "BALANCE", 0.0f, 1.0f, 0.0f, 0.7f, U::Percent },
        { "sn2_level",   "Snare 2 Level",   "LEVEL",   0.0f, 1.0f, 0.0f, 0.7f, U::Percent },
        { "sn2_send",    "Snare 2 Room Send","SEND",   0.0f, 1.0f, 0.0f, 0.1f, U::Percent },

        //--- FM cymbals
        { "hhc_tune",    "Closed Hat Tune",       "TUNE",    -12.0f, 12.0f, 0.0f, 0.0f, U::Semitones },
        { "hhc_metal",   "Closed Hat Metal",      "METAL",   0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "hhc_shimmer", "Closed Hat Shimmer",    "SHIMMER", 0.0f, 1.0f, 0.0f, 0.2f, U::Percent },
        { "hhc_body",    "Closed Hat Body",       "BODY",    0.0f, 1.0f, 0.0f, 0.25f, U::Percent },
        { "hhc_bright",  "Closed Hat Brightness", "BRIGHT",  0.0f, 1.0f, 0.0f, 0.65f, U::Percent },
        { "hhc_decay",   "Closed Hat Decay",      "DECAY",   0.02f, 0.6f, 0.1f, 0.075f, U::Time },
        { "hhc_mod",     "Closed Hat Modulation", "MOD",     0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "hhc_width",   "Closed Hat Width",      "WIDTH",   0.0f, 1.0f, 0.0f, 0.3f, U::Percent },
        { "hhc_damp",    "Closed Hat Damping",    "DAMP",    0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "hhc_algo",    "Closed Hat Algorithm",  "ALGO",    1.0f, 6.0f, 0.0f, 1.0f, U::Algorithm },
        { "hhc_level",   "Closed Hat Level",      "LEVEL",   0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "hhc_send",    "Closed Hat Room Send",  "SEND",    0.0f, 1.0f, 0.0f, 0.05f, U::Percent },

        { "hho_tune",    "Open Hat Tune",         "TUNE",    -12.0f, 12.0f, 0.0f, 0.0f, U::Semitones },
        { "hho_metal",   "Open Hat Metal",        "METAL",   0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "hho_shimmer", "Open Hat Shimmer",      "SHIMMER", 0.0f, 1.0f, 0.0f, 0.3f, U::Percent },
        { "hho_body",    "Open Hat Body",         "BODY",    0.0f, 1.0f, 0.0f, 0.25f, U::Percent },
        { "hho_bright",  "Open Hat Brightness",   "BRIGHT",  0.0f, 1.0f, 0.0f, 0.6f, U::Percent },
        { "hho_decay",   "Open Hat Decay",        "DECAY",   0.1f, 2.5f, 0.6f, 0.55f, U::Time },
        { "hho_mod",     "Open Hat Modulation",   "MOD",     0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "hho_width",   "Open Hat Width",        "WIDTH",   0.0f, 1.0f, 0.0f, 0.45f, U::Percent },
        { "hho_damp",    "Open Hat Damping",      "DAMP",    0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "hho_algo",    "Open Hat Algorithm",    "ALGO",    1.0f, 6.0f, 0.0f, 1.0f, U::Algorithm },
        { "hho_level",   "Open Hat Level",        "LEVEL",   0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "hho_send",    "Open Hat Room Send",    "SEND",    0.0f, 1.0f, 0.0f, 0.08f, U::Percent },

        { "ride_tune",    "Ride Tune",            "TUNE",    -12.0f, 12.0f, 0.0f, 0.0f, U::Semitones },
        { "ride_metal",   "Ride Metal",           "METAL",   0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "ride_shimmer", "Ride Shimmer",         "SHIMMER", 0.0f, 1.0f, 0.0f, 0.35f, U::Percent },
        { "ride_body",    "Ride Body",            "BODY",    0.0f, 1.0f, 0.0f, 0.45f, U::Percent },
        { "ride_bright",  "Ride Brightness",      "BRIGHT",  0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "ride_decay",   "Ride Decay",           "DECAY",   0.8f, 10.0f, 3.0f, 3.2f, U::Time },
        { "ride_mod",     "Ride Modulation",      "MOD",     0.0f, 1.0f, 0.0f, 0.45f, U::Percent },
        { "ride_width",   "Ride Width",           "WIDTH",   0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "ride_damp",    "Ride Damping",         "DAMP",    0.0f, 1.0f, 0.0f, 0.45f, U::Percent },
        { "ride_algo",    "Ride Algorithm",       "ALGO",    1.0f, 6.0f, 0.0f, 4.0f, U::Algorithm },
        { "ride_level",   "Ride Level",           "LEVEL",   0.0f, 1.0f, 0.0f, 0.45f, U::Percent },
        { "ride_send",    "Ride Room Send",       "SEND",    0.0f, 1.0f, 0.0f, 0.12f, U::Percent },

        { "crash_tune",    "Crash Tune",          "TUNE",    -12.0f, 12.0f, 0.0f, 0.0f, U::Semitones },
        { "crash_metal",   "Crash Metal",         "METAL",   0.0f, 1.0f, 0.0f, 0.6f, U::Percent },
        { "crash_shimmer", "Crash Shimmer",       "SHIMMER", 0.0f, 1.0f, 0.0f, 0.6f, U::Percent },
        { "crash_body",    "Crash Body",          "BODY",    0.0f, 1.0f, 0.0f, 0.3f, U::Percent },
        { "crash_bright",  "Crash Brightness",    "BRIGHT",  0.0f, 1.0f, 0.0f, 0.6f, U::Percent },
        { "crash_decay",   "Crash Decay",         "DECAY",   0.8f, 10.0f, 3.0f, 2.6f, U::Time },
        { "crash_mod",     "Crash Modulation",    "MOD",     0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "crash_width",   "Crash Width",         "WIDTH",   0.0f, 1.0f, 0.0f, 0.8f, U::Percent },
        { "crash_damp",    "Crash Damping",       "DAMP",    0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "crash_algo",    "Crash Algorithm",     "ALGO",    1.0f, 6.0f, 0.0f, 5.0f, U::Algorithm },
        { "crash_level",   "Crash Level",         "LEVEL",   0.0f, 1.0f, 0.0f, 0.45f, U::Percent },
        { "crash_send",    "Crash Room Send",     "SEND",    0.0f, 1.0f, 0.0f, 0.15f, U::Percent },

        //--- Toms
        { "toml_tune",  "Lo Tom Tune",     "TUNE",  45.0f, 400.0f, 120.0f, 82.0f, U::Hz },
        { "toml_drop",  "Lo Tom Pitch Drop","DROP", 0.0f, 1.0f, 0.0f, 0.35f, U::Percent },
        { "toml_body",  "Lo Tom Body",     "BODY",  0.0f, 1.0f, 0.0f, 0.65f, U::Percent },
        { "toml_fm",    "Lo Tom FM",       "FM",    0.0f, 1.0f, 0.0f, 0.2f, U::Percent },
        { "toml_harm",  "Lo Tom Harmonicity","HARM",0.0f, 1.0f, 0.0f, 0.25f, U::Percent },
        { "toml_decay", "Lo Tom Decay",    "DECAY", 0.08f, 3.0f, 0.6f, 0.7f, U::Time },
        { "toml_damp",  "Lo Tom Damping",  "DAMP",  0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "toml_drive", "Lo Tom Drive",    "DRIVE", 0.0f, 1.0f, 0.0f, 0.15f, U::Percent },
        { "toml_level", "Lo Tom Level",    "LEVEL", 0.0f, 1.0f, 0.0f, 0.8f, U::Percent },
        { "toml_send",  "Lo Tom Room Send","SEND",  0.0f, 1.0f, 0.0f, 0.1f, U::Percent },

        { "tomh_tune",  "Hi Tom Tune",     "TUNE",  45.0f, 400.0f, 120.0f, 150.0f, U::Hz },
        { "tomh_drop",  "Hi Tom Pitch Drop","DROP", 0.0f, 1.0f, 0.0f, 0.35f, U::Percent },
        { "tomh_body",  "Hi Tom Body",     "BODY",  0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "tomh_fm",    "Hi Tom FM",       "FM",    0.0f, 1.0f, 0.0f, 0.25f, U::Percent },
        { "tomh_harm",  "Hi Tom Harmonicity","HARM",0.0f, 1.0f, 0.0f, 0.3f, U::Percent },
        { "tomh_decay", "Hi Tom Decay",    "DECAY", 0.08f, 3.0f, 0.6f, 0.55f, U::Time },
        { "tomh_damp",  "Hi Tom Damping",  "DAMP",  0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "tomh_drive", "Hi Tom Drive",    "DRIVE", 0.0f, 1.0f, 0.0f, 0.15f, U::Percent },
        { "tomh_level", "Hi Tom Level",    "LEVEL", 0.0f, 1.0f, 0.0f, 0.75f, U::Percent },
        { "tomh_send",  "Hi Tom Room Send","SEND",  0.0f, 1.0f, 0.0f, 0.1f, U::Percent },

        //--- Percussion and FX
        { "rim_tune",  "Rim Tune",   "TUNE",  200.0f, 1500.0f, 600.0f, 520.0f, U::Hz },
        { "rim_decay", "Rim Decay",  "DECAY", 0.01f, 0.3f, 0.06f, 0.05f, U::Time },
        { "rim_level", "Rim Level",  "LEVEL", 0.0f, 1.0f, 0.0f, 0.65f, U::Percent },
        { "rim_click", "Rim Click",  "CLICK", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "rim_wood",  "Rim Wood",   "WOOD",  0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "rim_send",  "Rim Room Send","SEND",0.0f, 1.0f, 0.0f, 0.1f, U::Percent },

        { "clap_tune",   "Clap Tune",   "TUNE",   600.0f, 3000.0f, 1200.0f, 1150.0f, U::Hz },
        { "clap_decay",  "Clap Decay",  "DECAY",  0.05f, 1.5f, 0.3f, 0.32f, U::Time },
        { "clap_level",  "Clap Level",  "LEVEL",  0.0f, 1.0f, 0.0f, 0.7f, U::Percent },
        { "clap_spread", "Clap Spread", "SPREAD", 0.0f, 1.0f, 0.0f, 0.45f, U::Percent },
        { "clap_grit",   "Clap Grit",   "GRIT",   0.0f, 1.0f, 0.0f, 0.3f, U::Percent },
        { "clap_send",   "Clap Room Send","SEND", 0.0f, 1.0f, 0.0f, 0.2f, U::Percent },

        { "shaker_tune",  "Shaker Tune",  "TUNE",  2000.0f, 12000.0f, 5000.0f, 6200.0f, U::Hz },
        { "shaker_decay", "Shaker Decay", "DECAY", 0.03f, 0.5f, 0.12f, 0.11f, U::Time },
        { "shaker_level", "Shaker Level", "LEVEL", 0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "shaker_grain", "Shaker Grain", "GRAIN", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "shaker_shape", "Shaker Shape", "SHAPE", 0.0f, 1.0f, 0.0f, 0.35f, U::Percent },
        { "shaker_send",  "Shaker Room Send","SEND",0.0f, 1.0f, 0.0f, 0.08f, U::Percent },

        { "bell_tune",  "Bell Tune",   "TUNE",  200.0f, 2000.0f, 600.0f, 560.0f, U::Hz },
        { "bell_decay", "Bell Decay",  "DECAY", 0.05f, 2.0f, 0.4f, 0.35f, U::Time },
        { "bell_level", "Bell Level",  "LEVEL", 0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "bell_ratio", "Bell Ratio",  "RATIO", 0.5f, 8.0f, 2.0f, 1.41f, U::Ratio },
        { "bell_index", "Bell Index",  "INDEX", 0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "bell_send",  "Bell Room Send","SEND",0.0f, 1.0f, 0.0f, 0.12f, U::Percent },

        { "zap_tune",  "Zap Tune",   "TUNE",  200.0f, 8000.0f, 1500.0f, 2400.0f, U::Hz },
        { "zap_decay", "Zap Decay",  "DECAY", 0.05f, 1.5f, 0.3f, 0.22f, U::Time },
        { "zap_level", "Zap Level",  "LEVEL", 0.0f, 1.0f, 0.0f, 0.55f, U::Percent },
        { "zap_sweep", "Zap Sweep",  "SWEEP", 0.0f, 1.0f, 0.0f, 0.6f, U::Percent },
        { "zap_bite",  "Zap Bite",   "BITE",  0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "zap_send",  "Zap Room Send","SEND",0.0f, 1.0f, 0.0f, 0.15f, U::Percent },

        { "phantom_tune",  "Phantom Tune",  "TUNE",  40.0f, 800.0f, 150.0f, 110.0f, U::Hz },
        { "phantom_decay", "Phantom Decay", "DECAY", 0.2f, 6.0f, 1.5f, 1.6f, U::Time },
        { "phantom_level", "Phantom Level", "LEVEL", 0.0f, 1.0f, 0.0f, 0.6f, U::Percent },
        { "phantom_swell", "Phantom Swell", "SWELL", 0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "phantom_drift", "Phantom Drift", "DRIFT", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent },
        { "phantom_send",  "Phantom Room Send","SEND",0.0f, 1.0f, 0.0f, 0.3f, U::Percent },

        //--- Drum bus: tube -> transient -> compressor; room; stereo; output
        { "tube_on",     "Tube On",          "TUBE",    0.0f, 1.0f, 0.0f, 1.0f, U::Toggle },
        { "tube_drive",  "Tube Drive",       "DRIVE",   0.0f, 1.0f, 0.0f, 0.25f, U::Percent },
        { "tube_bias",   "Tube Bias",        "BIAS",    0.0f, 1.0f, 0.0f, 0.4f, U::Percent },
        { "tube_mix",    "Tube Mix",         "MIX",     0.0f, 1.0f, 0.0f, 1.0f, U::Percent },
        { "tube_out",    "Tube Output",      "OUTPUT",  -12.0f, 12.0f, 0.0f, 0.0f, U::Decibels },

        { "trans_attack",  "Transient Attack",  "ATTACK",  -1.0f, 1.0f, 0.0f, 0.0f, U::Bipolar },
        { "trans_sustain", "Transient Sustain", "SUSTAIN", -1.0f, 1.0f, 0.0f, 0.0f, U::Bipolar },

        { "comp_on",      "Compressor On",       "COMP",    0.0f, 1.0f, 0.0f, 1.0f, U::Toggle },
        { "comp_thresh",  "Compressor Threshold","THRESH",  -40.0f, 0.0f, 0.0f, -10.0f, U::Decibels },
        { "comp_ratio",   "Compressor Ratio",    "RATIO",   1.0f, 10.0f, 3.0f, 2.0f, U::Ratio },
        { "comp_attack",  "Compressor Attack",   "ATTACK",  0.1f, 100.0f, 10.0f, 10.0f, U::Milliseconds },
        { "comp_release", "Compressor Release",  "RELEASE", 20.0f, 1000.0f, 150.0f, 140.0f, U::Milliseconds },
        { "comp_mix",     "Compressor Mix",      "MIX",     0.0f, 1.0f, 0.0f, 1.0f, U::Percent },

        { "room_size",  "Room Size",   "SIZE",  0.0f, 1.0f, 0.0f, 0.35f, U::Percent },
        { "room_damp",  "Room Damping","DAMP",  0.0f, 1.0f, 0.0f, 0.6f, U::Percent },
        { "room_level", "Room Return", "ROOM",  0.0f, 1.0f, 0.0f, 0.6f, U::Percent },

        { "width_amount", "Stereo Width",     "WIDTH",  0.0f, 2.0f, 0.0f, 1.0f, U::Width },
        { "width_mono",   "Mono Below",       "MONO <", 40.0f, 400.0f, 120.0f, 140.0f, U::Hz },

        { "master_level",   "Master Level",       "LEVEL",   0.0f, 1.0f, 0.0f, 0.6f, U::Percent },
        { "master_protect", "Output Protection",  "PROTECT", 0.0f, 1.0f, 0.0f, 1.0f, U::Toggle },
    };

    constexpr int numParams = static_cast<int> (sizeof (specs) / sizeof (specs[0]));

    // Which parameter groups are drum voices (in PadMap order), and the shared voice prefix lookup.
    constexpr const char* voicePrefixes[16] = {
        "k1", "rim", "sn1", "clap", "sn2", "toml", "hhc", "k2",
        "shaker", "phantom", "hho", "bell", "tomh", "crash", "zap", "ride" };
}
