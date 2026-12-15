// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "PadMap.h"
#include <string_view>
#include <vector>

// Factory voice presets: one instrument at a time, by category. A preset sets every sound parameter of the
// voice (in that engine's knob order) but never its LEVEL or room SEND (percussion presets hold a 0 in the
// LEVEL position, which is skipped), so loading sounds keeps your mix.
// Values outside the target pad's range (e.g. a long open-hat decay loaded onto the closed hat) are clamped.
namespace VoicePresets
{
    enum class Category { DeepKicks, HardKicks, DarkSnares, MetallicHats, RidesCrashes, SynthToms,
                          Rims, Claps, Shakers, Bells, Zaps, Phantoms };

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
            case Category::Rims:         return "RIMS + WOOD";
            case Category::Claps:        return "CLAPS";
            case Category::Shakers:      return "SHAKERS";
            case Category::Bells:        return "BELLS";
            case Category::Zaps:         return "ZAPS";
            case Category::Phantoms:     return "PHANTOMS";
        }
        return "";
    }

    // Which categories a pad can load (kick presets on either kick, etc.).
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
            case Rim:                       return { Category::Rims };
            case Clap:                      return { Category::Claps };
            case Shaker:                    return { Category::Shakers };
            case Bell:                      return { Category::Bells };
            case Zap:                       return { Category::Zaps };
            case Phantom:                   return { Category::Phantoms };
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
            { C::DeepKicks, "MIDNIGHT THUD",    { 44, 0.70f, 0.85f, 0.40f, 0.15f, 0.40f, 0.85f, 0.15f, 0.30f } },
            { C::DeepKicks, "OCEAN FLOOR",      { 39, 0.95f, 0.95f, 0.25f, 0.08f, 0.28f, 2.00f, 0.10f, 0.20f } },
            { C::DeepKicks, "FOG ROOM",         { 47, 0.70f, 0.70f, 0.40f, 0.20f, 0.42f, 0.75f, 0.20f, 0.35f } },
            { C::DeepKicks, "DUB PULSE",        { 50, 0.80f, 0.80f, 0.30f, 0.10f, 0.30f, 1.20f, 0.10f, 0.25f } },
            { C::DeepKicks, "COLD SINE",        { 45, 0.60f, 0.90f, 0.20f, 0.05f, 0.20f, 1.00f, 0.00f, 0.20f } },

            { C::HardKicks, "IRON PUNCH",       { 52, 0.45f, 0.55f, 0.85f, 0.55f, 0.60f, 0.45f, 0.45f, 0.60f } },
            { C::HardKicks, "INDUSTRIAL",       { 49, 0.50f, 0.50f, 0.90f, 0.70f, 0.70f, 0.50f, 0.70f, 0.65f } },
            { C::HardKicks, "HARD GROOVE",      { 55, 0.40f, 0.45f, 0.80f, 0.60f, 0.55f, 0.35f, 0.50f, 0.70f } },
            { C::HardKicks, "RUMBLE HEAD",      { 46, 0.65f, 0.60f, 0.75f, 0.45f, 0.65f, 0.80f, 0.60f, 0.50f } },
            { C::HardKicks, "STEEL TOE",        { 58, 0.35f, 0.40f, 0.70f, 0.80f, 0.75f, 0.30f, 0.40f, 0.80f } },
            { C::HardKicks, "DISTORTED FLOOR",  { 47, 0.60f, 0.60f, 0.70f, 0.40f, 0.55f, 0.70f, 0.85f, 0.45f } },
            { C::HardKicks, "TIGHT RAVE",       { 60, 0.30f, 0.35f, 0.75f, 0.65f, 0.50f, 0.25f, 0.35f, 0.70f } },
            { C::HardKicks, "SCHRANZ",          { 54, 0.40f, 0.40f, 0.95f, 0.75f, 0.80f, 0.40f, 0.90f, 0.75f } },
            { C::HardKicks, "CONCRETE",         { 51, 0.45f, 0.50f, 0.85f, 0.60f, 0.65f, 0.45f, 0.55f, 0.60f } },
            { C::HardKicks, "BLACK METAL",      { 48, 0.55f, 0.50f, 0.90f, 0.50f, 0.75f, 0.55f, 0.95f, 0.55f } },
            { C::HardKicks, "PISTON",           { 57, 0.35f, 0.40f, 0.80f, 0.70f, 0.60f, 0.30f, 0.45f, 0.75f } },
            { C::HardKicks, "WAR DRUM",         { 44, 0.60f, 0.65f, 0.80f, 0.45f, 0.70f, 0.75f, 0.65f, 0.50f } },
            { C::HardKicks, "RAVE GUN",         { 62, 0.30f, 0.30f, 0.85f, 0.85f, 0.85f, 0.25f, 0.50f, 0.85f } },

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
            { C::DarkSnares, "COLD CRACK",      { 210, 0.60f, 0.65f, 0.80f, 0.22f, 0.65f, 0.30f, 0.50f } },
            { C::DarkSnares, "BUNKER",          { 165, 0.85f, 0.50f, 0.40f, 0.50f, 0.30f, 0.35f, 0.30f } },
            { C::DarkSnares, "STATIC",          { 220, 0.40f, 0.85f, 0.60f, 0.30f, 0.70f, 0.50f, 0.60f } },
            { C::DarkSnares, "TIGHT CLICK",     { 300, 0.45f, 0.50f, 0.90f, 0.10f, 0.80f, 0.30f, 0.75f } },
            { C::DarkSnares, "WAREHOUSE SNARE", { 180, 0.70f, 0.60f, 0.55f, 0.40f, 0.45f, 0.30f, 0.40f } },
            { C::DarkSnares, "TRASH LID",       { 240, 0.50f, 0.80f, 0.70f, 0.35f, 0.75f, 0.75f, 0.85f } },
            { C::DarkSnares, "DEEP TOM SNARE",  { 140, 0.90f, 0.35f, 0.40f, 0.45f, 0.30f, 0.30f, 0.15f } },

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
            { C::MetallicHats, "NEEDLE",        { 4, 0.40f, 0.10f, 0.10f, 0.90f, 0.030f, 0.40f, 0.25f, 0.50f, 1 } },
            { C::MetallicHats, "IRON CHICK",    { -1, 0.75f, 0.25f, 0.30f, 0.50f, 0.070f, 0.65f, 0.30f, 0.40f, 2 } },
            { C::MetallicHats, "GHOST TICK",    { 1, 0.55f, 0.50f, 0.15f, 0.60f, 0.045f, 0.45f, 0.45f, 0.50f, 4 } },
            { C::MetallicHats, "DRY SHAKE",     { 3, 0.45f, 0.20f, 0.10f, 0.85f, 0.050f, 0.30f, 0.60f, 0.55f, 5 } },
            { C::MetallicHats, "LONG HISS",     { 0, 0.50f, 0.40f, 0.15f, 0.75f, 1.20f, 0.55f, 0.60f, 0.30f, 5 } },
            { C::MetallicHats, "TRASHY OPEN",   { -2, 0.85f, 0.45f, 0.30f, 0.60f, 0.60f, 0.85f, 0.55f, 0.35f, 2 } },
            { C::MetallicHats, "SOFT OPEN",     { 1, 0.40f, 0.30f, 0.30f, 0.40f, 0.45f, 0.35f, 0.40f, 0.55f, 1 } },
            { C::MetallicHats, "CYMBAL HAT",    { -4, 0.65f, 0.60f, 0.45f, 0.50f, 1.40f, 0.55f, 0.65f, 0.30f, 6 } },

            { C::RidesCrashes, "DARK RIDE",     { 0, 0.40f, 0.35f, 0.50f, 0.45f, 3.5f, 0.45f, 0.55f, 0.50f, 4 } },
            { C::RidesCrashes, "BELL RIDE",     { 2, 0.35f, 0.25f, 0.80f, 0.55f, 4.0f, 0.40f, 0.50f, 0.45f, 4 } },
            { C::RidesCrashes, "HYPNO RIDE",    { -2, 0.55f, 0.65f, 0.40f, 0.50f, 5.0f, 0.55f, 0.65f, 0.40f, 6 } },
            { C::RidesCrashes, "DRY RIDE",      { 1, 0.45f, 0.20f, 0.35f, 0.60f, 2.0f, 0.50f, 0.45f, 0.65f, 1 } },
            { C::RidesCrashes, "DEEP CRASH",    { -3, 0.60f, 0.60f, 0.35f, 0.45f, 3.5f, 0.50f, 0.80f, 0.55f, 5 } },
            { C::RidesCrashes, "GONG CRASH",    { -5, 0.70f, 0.70f, 0.50f, 0.40f, 6.0f, 0.60f, 0.85f, 0.45f, 6 } },
            { C::RidesCrashes, "BRIGHT CRASH",  { 2, 0.55f, 0.55f, 0.25f, 0.75f, 2.6f, 0.55f, 0.85f, 0.40f, 5 } },
            { C::RidesCrashes, "CHINA SMASH",   { 0, 0.95f, 0.50f, 0.30f, 0.60f, 2.0f, 0.85f, 0.70f, 0.50f, 3 } },
            { C::RidesCrashes, "PING RIDE",     { 3, 0.30f, 0.20f, 0.60f, 0.65f, 2.5f, 0.35f, 0.40f, 0.55f, 4 } },
            { C::RidesCrashes, "WASH RIDE",     { 0, 0.60f, 0.60f, 0.30f, 0.55f, 6.0f, 0.60f, 0.70f, 0.35f, 5 } },
            { C::RidesCrashes, "IRON RIDE",     { -1, 0.80f, 0.30f, 0.40f, 0.50f, 3.0f, 0.70f, 0.50f, 0.50f, 2 } },
            { C::RidesCrashes, "SPLASH",        { 4, 0.50f, 0.50f, 0.20f, 0.80f, 1.2f, 0.50f, 0.80f, 0.45f, 5 } },
            { C::RidesCrashes, "DARK SKY CRASH",{ -4, 0.65f, 0.80f, 0.40f, 0.40f, 8.0f, 0.55f, 1.00f, 0.35f, 6 } },
            { C::RidesCrashes, "SHORT CRASH",   { 1, 0.60f, 0.40f, 0.30f, 0.65f, 1.4f, 0.60f, 0.75f, 0.60f, 5 } },

            //                                    TUNE DROP BODY FM HARM DECAY DAMP DRIVE
            { C::SynthToms, "ROUND SYNTH",      { 90, 0.30f, 0.70f, 0.10f, 0.00f, 0.70f, 0.35f, 0.10f } },
            { C::SynthToms, "DEEP FLOOR",       { 65, 0.45f, 0.80f, 0.15f, 0.30f, 1.10f, 0.45f, 0.20f } },
            { C::SynthToms, "FM TOM",           { 120, 0.35f, 0.50f, 0.60f, 0.50f, 0.60f, 0.40f, 0.20f } },
            { C::SynthToms, "MELODIC",          { 130, 0.12f, 0.60f, 0.15f, 0.00f, 0.90f, 0.30f, 0.05f } },
            { C::SynthToms, "TRIBAL",           { 100, 0.60f, 0.65f, 0.25f, 0.80f, 0.50f, 0.55f, 0.35f } },
            { C::SynthToms, "LASER TOM",        { 160, 0.90f, 0.40f, 0.45f, 0.30f, 0.40f, 0.50f, 0.25f } },
            { C::SynthToms, "SUB TOM",          { 55, 0.25f, 0.90f, 0.05f, 0.00f, 1.40f, 0.30f, 0.15f } },
            { C::SynthToms, "METAL TOM",        { 140, 0.40f, 0.45f, 0.70f, 0.90f, 0.55f, 0.45f, 0.30f } },
            { C::SynthToms, "DRY TOM",          { 110, 0.30f, 0.60f, 0.15f, 0.20f, 0.30f, 0.60f, 0.20f } },
            { C::SynthToms, "SPACE TOM",        { 120, 0.80f, 0.50f, 0.35f, 0.10f, 1.20f, 0.25f, 0.10f } },

            //                                    TUNE DECAY (LEVEL) A B
            { C::Rims, "SIDE STICK",            { 520, 0.05f, 0, 0.50f, 0.55f } },
            { C::Rims, "CLAVE",                 { 1100, 0.08f, 0, 0.30f, 0.85f } },
            { C::Rims, "WOOD BLOCK",            { 750, 0.10f, 0, 0.40f, 0.75f } },
            { C::Rims, "METAL RIM",             { 900, 0.04f, 0, 0.80f, 0.30f } },
            { C::Rims, "DEEP KNOCK",            { 300, 0.12f, 0, 0.30f, 0.70f } },
            { C::Rims, "TICK",                  { 1400, 0.02f, 0, 0.90f, 0.20f } },

            { C::Claps, "CLASSIC CLAP",         { 1150, 0.32f, 0, 0.45f, 0.30f } },
            { C::Claps, "TIGHT CLAP",           { 1400, 0.15f, 0, 0.25f, 0.20f } },
            { C::Claps, "LOOSE CLAP",           { 1000, 0.45f, 0, 0.80f, 0.30f } },
            { C::Claps, "GRIT CLAP",            { 1300, 0.30f, 0, 0.50f, 0.80f } },
            { C::Claps, "DARK CLAP",            { 800, 0.40f, 0, 0.50f, 0.40f } },
            { C::Claps, "SNAP",                 { 2200, 0.08f, 0, 0.15f, 0.50f } },

            { C::Shakers, "SHAKER",             { 6200, 0.11f, 0, 0.50f, 0.35f } },
            { C::Shakers, "TAMBOURINE",         { 9000, 0.18f, 0, 0.70f, 0.15f } },
            { C::Shakers, "DARK SHAKER",        { 3500, 0.14f, 0, 0.50f, 0.40f } },
            { C::Shakers, "SWUNG SHAKE",        { 6000, 0.20f, 0, 0.45f, 0.80f } },
            { C::Shakers, "SAND",               { 8000, 0.08f, 0, 0.90f, 0.20f } },
            { C::Shakers, "MARACA",             { 5000, 0.06f, 0, 0.30f, 0.10f } },

            { C::Bells, "COWBELL",              { 560, 0.35f, 0, 1.41f, 0.40f } },
            { C::Bells, "TRIANGLE",             { 1800, 1.50f, 0, 2.00f, 0.15f } },
            { C::Bells, "AGOGO",                { 900, 0.40f, 0, 2.00f, 0.30f } },
            { C::Bells, "METAL TINK",           { 1300, 0.25f, 0, 3.50f, 0.60f } },
            { C::Bells, "DARK BELL",            { 320, 0.80f, 0, 2.76f, 0.50f } },
            { C::Bells, "GLASS",                { 1500, 1.20f, 0, 1.00f, 0.20f } },

            { C::Zaps, "LASER",                 { 2400, 0.22f, 0, 0.60f, 0.40f } },
            { C::Zaps, "DROP ZAP",              { 6000, 0.50f, 0, 0.95f, 0.30f } },
            { C::Zaps, "BLIP",                  { 1500, 0.06f, 0, 0.20f, 0.10f } },
            { C::Zaps, "SUB ZAP",               { 400, 0.40f, 0, 0.70f, 0.20f } },
            { C::Zaps, "BUZZ SAW",              { 1200, 0.30f, 0, 0.50f, 1.00f } },
            { C::Zaps, "BEEP",                  { 1000, 0.12f, 0, 0.00f, 0.30f } },

            { C::Phantoms, "GHOST",             { 110, 1.60f, 0, 0.40f, 0.50f } },
            { C::Phantoms, "REVERSE SWELL",     { 90, 2.50f, 0, 1.00f, 0.40f } },
            { C::Phantoms, "METAL WIND",        { 400, 2.00f, 0, 0.60f, 0.80f } },
            { C::Phantoms, "DARK HUM",          { 55, 3.00f, 0, 0.20f, 0.30f } },
            { C::Phantoms, "SPECTRE HIT",       { 220, 0.80f, 0, 0.00f, 0.30f } },
            { C::Phantoms, "SIREN",             { 300, 2.50f, 0, 0.70f, 1.00f } },
        };
        return p;
    }

    // Index of a preset by name, or -1.
    inline int find (const char* name)
    {
        const auto& p = all();
        for (size_t i = 0; i < p.size(); ++i)
            if (std::string_view (p[i].name) == name) return static_cast<int> (i);
        return -1;
    }
}
