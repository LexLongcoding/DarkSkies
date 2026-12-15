// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "PadMap.h"
#include <vector>

// Factory voice presets: one instrument at a time, by category. A preset sets every sound parameter of the
// voice (in that engine's knob order) but never its LEVEL or room SEND, so loading sounds keeps your mix.
// Values outside the target pad's range (e.g. a long open-hat decay loaded onto the closed hat) are clamped.
namespace VoicePresets
{
    enum class Category { DeepKicks, HardKicks, DarkSnares, MetallicHats, RidesCrashes, SynthToms };

    struct Preset
    {
        Category category;
        const char* name;
        std::vector<float> values;   // the engine's parameters in table order, LEVEL and SEND excluded
    };

    inline const char* categoryName (Category c)
    {
        switch (c)
        {
            case Category::DeepKicks:    return "DEEP KICKS";
            case Category::HardKicks:    return "HARD KICKS";
            case Category::DarkSnares:   return "DARK SNARES";
            case Category::MetallicHats: return "METALLIC HATS";
            case Category::RidesCrashes: return "RIDES & CRASHES";
            case Category::SynthToms:    return "SYNTH TOMS";
        }
        return "";
    }

    // Which categories a pad can load (kick presets on either kick, etc.). Empty for the perc / FX pads.
    inline std::vector<Category> categoriesFor (int pad)
    {
        using namespace PadMap;
        switch (pad)
        {
            case Kick1: case Kick2:         return { Category::DeepKicks, Category::HardKicks };
            case Snare1: case Snare2:       return { Category::DarkSnares };
            case ClosedHat: case OpenHat:   return { Category::MetallicHats };
            case Ride: case Crash:          return { Category::RidesCrashes };
            case LoTom: case HiTom:         return { Category::SynthToms };
            default:                        return {};
        }
    }

    inline const std::vector<Preset>& all()
    {
        using C = Category;
        static const std::vector<Preset> p {
            //                                    TUNE WEIGHT BODY PUNCH CLICK DROP DECAY DRIVE TONE
            { C::DeepKicks, "ABYSSAL SUB",      { 41, 0.90f, 0.90f, 0.30f, 0.12f, 0.35f, 1.40f, 0.12f, 0.30f } },
            { C::DeepKicks, "WAREHOUSE BOOM",   { 45, 0.75f, 0.80f, 0.50f, 0.25f, 0.45f, 0.90f, 0.25f, 0.40f } },
            { C::DeepKicks, "VELVET FLOOR",     { 48, 0.65f, 0.75f, 0.40f, 0.18f, 0.40f, 0.70f, 0.10f, 0.35f } },
            { C::DeepKicks, "BERLIN ROUND",     { 50, 0.60f, 0.70f, 0.55f, 0.30f, 0.50f, 0.60f, 0.20f, 0.45f } },
            { C::DeepKicks, "DEEP STATE",       { 43, 0.80f, 0.85f, 0.45f, 0.20f, 0.55f, 1.10f, 0.30f, 0.30f } },
            { C::DeepKicks, "LONG HALL",        { 40, 0.85f, 0.95f, 0.35f, 0.15f, 0.30f, 1.80f, 0.15f, 0.25f } },
            { C::DeepKicks, "SOFT ROLLER",      { 52, 0.55f, 0.60f, 0.35f, 0.15f, 0.35f, 0.50f, 0.10f, 0.30f } },
            { C::DeepKicks, "SUB PRESSURE",     { 38, 1.00f, 0.90f, 0.25f, 0.10f, 0.25f, 1.50f, 0.20f, 0.20f } },

            { C::HardKicks, "IRON PUNCH",       { 52, 0.45f, 0.55f, 0.85f, 0.55f, 0.60f, 0.45f, 0.45f, 0.60f } },
            { C::HardKicks, "INDUSTRIAL",       { 49, 0.50f, 0.50f, 0.90f, 0.70f, 0.70f, 0.50f, 0.70f, 0.65f } },
            { C::HardKicks, "HARD GROOVE",      { 55, 0.40f, 0.45f, 0.80f, 0.60f, 0.55f, 0.35f, 0.50f, 0.70f } },
            { C::HardKicks, "RUMBLE HEAD",      { 46, 0.65f, 0.60f, 0.75f, 0.45f, 0.65f, 0.80f, 0.60f, 0.50f } },
            { C::HardKicks, "STEEL TOE",        { 58, 0.35f, 0.40f, 0.70f, 0.80f, 0.75f, 0.30f, 0.40f, 0.80f } },
            { C::HardKicks, "DISTORTED FLOOR",  { 47, 0.60f, 0.60f, 0.70f, 0.40f, 0.55f, 0.70f, 0.85f, 0.45f } },
            { C::HardKicks, "TIGHT RAVE",       { 60, 0.30f, 0.35f, 0.75f, 0.65f, 0.50f, 0.25f, 0.35f, 0.70f } },
            { C::HardKicks, "SCHRANZ",          { 54, 0.40f, 0.40f, 0.95f, 0.75f, 0.80f, 0.40f, 0.90f, 0.75f } },

            //                                    TUNE BODY NOISE SNAP DECAY TONE DRIVE BALANCE
            { C::DarkSnares, "DENSE CRACK",     { 195, 0.70f, 0.60f, 0.70f, 0.30f, 0.55f, 0.35f, 0.45f } },
            { C::DarkSnares, "TUNNEL SNARE",    { 170, 0.75f, 0.50f, 0.45f, 0.45f, 0.35f, 0.20f, 0.30f } },
            { C::DarkSnares, "METAL TOP",       { 230, 0.55f, 0.65f, 0.75f, 0.25f, 0.70f, 0.40f, 0.80f } },
            { C::DarkSnares, "THICK BODY",      { 160, 0.90f, 0.45f, 0.50f, 0.35f, 0.40f, 0.30f, 0.25f } },
            { C::DarkSnares, "DRY RIM SHOT",    { 280, 0.50f, 0.40f, 0.85f, 0.12f, 0.75f, 0.45f, 0.70f } },
            { C::DarkSnares, "GHOST SNARE",     { 210, 0.40f, 0.70f, 0.30f, 0.22f, 0.45f, 0.10f, 0.50f } },
            { C::DarkSnares, "CRUSHED",         { 185, 0.65f, 0.75f, 0.80f, 0.30f, 0.60f, 0.85f, 0.55f } },
            { C::DarkSnares, "SLOW SMACK",      { 150, 0.80f, 0.60f, 0.40f, 0.70f, 0.30f, 0.25f, 0.35f } },
            { C::DarkSnares, "SPLIT TONE",      { 250, 0.60f, 0.55f, 0.60f, 0.28f, 0.60f, 0.30f, 0.95f } },

            //                                    TUNE METAL SHIM BODY BRIGHT DECAY MOD WIDTH DAMP ALGO
            { C::MetallicHats, "TIGHT CHROME",  { 0, 0.50f, 0.15f, 0.20f, 0.70f, 0.060f, 0.50f, 0.30f, 0.40f, 1 } },
            { C::MetallicHats, "DUST TICK",     { 2, 0.30f, 0.10f, 0.10f, 0.80f, 0.035f, 0.35f, 0.20f, 0.50f, 1 } },
            { C::MetallicHats, "HEAVY METAL HAT",{ -2, 0.85f, 0.20f, 0.35f, 0.55f, 0.090f, 0.70f, 0.35f, 0.35f, 2 } },
            { C::MetallicHats, "RING CLOSED",   { 3, 0.60f, 0.30f, 0.20f, 0.65f, 0.080f, 0.60f, 0.40f, 0.30f, 3 } },
            { C::MetallicHats, "SWARM TICK",    { 0, 0.70f, 0.40f, 0.15f, 0.75f, 0.050f, 0.55f, 0.50f, 0.45f, 5 } },
            { C::MetallicHats, "WIDE OPEN",     { 0, 0.50f, 0.35f, 0.25f, 0.60f, 0.60f, 0.50f, 0.55f, 0.35f, 1 } },
            { C::MetallicHats, "SIZZLE WASH",   { 1, 0.75f, 0.50f, 0.20f, 0.70f, 0.90f, 0.60f, 0.60f, 0.30f, 5 } },
            { C::MetallicHats, "DARK OPEN",     { -3, 0.60f, 0.30f, 0.40f, 0.35f, 0.70f, 0.45f, 0.45f, 0.55f, 2 } },
            { C::MetallicHats, "SHIMMER OPEN",  { 2, 0.55f, 0.85f, 0.25f, 0.65f, 0.80f, 0.50f, 0.70f, 0.30f, 4 } },
            { C::MetallicHats, "CLANG OPEN",    { -1, 0.90f, 0.40f, 0.35f, 0.55f, 0.50f, 0.80f, 0.50f, 0.40f, 3 } },

            { C::RidesCrashes, "DARK RIDE",     { 0, 0.40f, 0.35f, 0.50f, 0.45f, 3.5f, 0.45f, 0.55f, 0.50f, 4 } },
            { C::RidesCrashes, "BELL RIDE",     { 2, 0.35f, 0.25f, 0.80f, 0.55f, 4.0f, 0.40f, 0.50f, 0.45f, 4 } },
            { C::RidesCrashes, "HYPNO RIDE",    { -2, 0.55f, 0.65f, 0.40f, 0.50f, 5.0f, 0.55f, 0.65f, 0.40f, 6 } },
            { C::RidesCrashes, "DRY RIDE",      { 1, 0.45f, 0.20f, 0.35f, 0.60f, 2.0f, 0.50f, 0.45f, 0.65f, 1 } },
            { C::RidesCrashes, "DEEP CRASH",    { -3, 0.60f, 0.60f, 0.35f, 0.45f, 3.5f, 0.50f, 0.80f, 0.55f, 5 } },
            { C::RidesCrashes, "GONG CRASH",    { -5, 0.70f, 0.70f, 0.50f, 0.40f, 6.0f, 0.60f, 0.85f, 0.45f, 6 } },
            { C::RidesCrashes, "BRIGHT CRASH",  { 2, 0.55f, 0.55f, 0.25f, 0.75f, 2.6f, 0.55f, 0.85f, 0.40f, 5 } },
            { C::RidesCrashes, "CHINA SMASH",   { 0, 0.95f, 0.50f, 0.30f, 0.60f, 2.0f, 0.85f, 0.70f, 0.50f, 3 } },

            //                                    TUNE DROP BODY FM HARM DECAY DAMP DRIVE
            { C::SynthToms, "ROUND SYNTH",      { 90, 0.30f, 0.70f, 0.10f, 0.00f, 0.70f, 0.35f, 0.10f } },
            { C::SynthToms, "DEEP FLOOR",       { 65, 0.45f, 0.80f, 0.15f, 0.30f, 1.10f, 0.45f, 0.20f } },
            { C::SynthToms, "FM TOM",           { 120, 0.35f, 0.50f, 0.60f, 0.50f, 0.60f, 0.40f, 0.20f } },
            { C::SynthToms, "MELODIC",          { 130, 0.12f, 0.60f, 0.15f, 0.00f, 0.90f, 0.30f, 0.05f } },
            { C::SynthToms, "TRIBAL",           { 100, 0.60f, 0.65f, 0.25f, 0.80f, 0.50f, 0.55f, 0.35f } },
            { C::SynthToms, "LASER TOM",        { 160, 0.90f, 0.40f, 0.45f, 0.30f, 0.40f, 0.50f, 0.25f } },
        };
        return p;
    }
}
