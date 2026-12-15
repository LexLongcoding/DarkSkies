// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Parameters.h"
#include "VoicePresets.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

// Built-in kits (whole-instrument patches). Each kit picks a voice preset (VoicePresets.h) for every pad and a
// drum-bus character; a patch is then just a list of parameter values in real units (Hz, seconds, 0..1, dB,
// ms). Anything a kit doesn't set loads at its default, so INIT is an empty list. Voice LEVELs and SENDs stay
// at their defaults (presets never set them), which keeps every kit balanced the same way.
namespace FactoryPatches
{
    struct Patch
    {
        std::string name;
        std::vector<std::pair<std::string, float>> values;
    };

    // Drum-bus characters shared by the kits.
    enum class Bus { Clean, Warm, Hot, Crush, Hall, Tight, Wide };

    inline std::vector<std::pair<std::string, float>> busValues (Bus b)
    {
        switch (b)
        {
            case Bus::Clean: return { { "tube_drive", 0.15f }, { "comp_thresh", -8.0f }, { "room_level", 0.5f } };
            case Bus::Warm:  return { { "tube_drive", 0.35f }, { "tube_bias", 0.5f }, { "comp_thresh", -12.0f }, { "room_level", 0.6f } };
            case Bus::Hot:   return { { "tube_drive", 0.6f }, { "tube_bias", 0.65f }, { "comp_thresh", -16.0f }, { "comp_ratio", 3.0f },
                                      { "trans_attack", 0.2f }, { "master_level", 0.62f } };
            case Bus::Crush: return { { "tube_drive", 0.85f }, { "tube_bias", 0.8f }, { "comp_thresh", -20.0f }, { "comp_ratio", 4.0f },
                                      { "comp_mix", 0.7f }, { "master_level", 0.58f } };
            case Bus::Hall:  return { { "tube_drive", 0.3f }, { "room_size", 0.75f }, { "room_damp", 0.7f }, { "room_level", 0.85f },
                                      { "width_amount", 1.25f } };
            case Bus::Tight: return { { "tube_drive", 0.25f }, { "room_size", 0.2f }, { "room_level", 0.35f }, { "trans_attack", 0.3f },
                                      { "trans_sustain", -0.3f } };
            case Bus::Wide:  return { { "tube_drive", 0.3f }, { "room_size", 0.55f }, { "room_level", 0.7f }, { "width_amount", 1.5f } };
        }
        return {};
    }

    struct Kit
    {
        const char* name;
        Bus bus;
        const char* presets[16];   // per slot in kitSlots order below; "" = the voice's default
        float level = 0.0f;        // OUTPUT LEVEL for this kit (gain-staged so kits match in loudness); 0 = bus default
    };

    // Pad order of Kit::presets (not the pad-grid order, the order engines are listed in).
    inline constexpr const char* kitSlots[16] = { "k1", "k2", "sn1", "sn2", "hhc", "hho", "ride", "crash",
                                                  "toml", "tomh", "rim", "clap", "shaker", "bell", "zap", "phantom" };

    inline const std::vector<Kit>& kits()
    {
        //  K1 / K2 / SN1 / SN2 / CLOSED HAT / OPEN HAT / RIDE / CRASH / LO TOM / HI TOM / RIM / CLAP / SHAKER / BELL / ZAP / PHANTOM
        static const std::vector<Kit> k {
            { "WAREHOUSE 4AM", Bus::Warm,
              { "WAREHOUSE BOOM", "SUB PRESSURE", "WAREHOUSE SNARE", "TIGHT CLICK", "TIGHT CHROME", "WIDE OPEN", "HYPNO RIDE", "DEEP CRASH", "DEEP FLOOR", "ROUND SYNTH", "SIDE STICK", "CLASSIC CLAP", "SHAKER", "COWBELL", "LASER", "GHOST" }, 0.51f },
            { "INDUSTRIAL PRESSURE", Bus::Crush,
              { "INDUSTRIAL", "WAR DRUM", "CRUSHED", "TRASH LID", "HEAVY METAL HAT", "TRASHY OPEN", "IRON RIDE", "CHINA SMASH", "TRIBAL", "METAL TOM", "METAL RIM", "GRIT CLAP", "SAND", "METAL TINK", "BUZZ SAW", "METAL WIND" }, 0.65f },
            { "HYPNOTIC DEPTH", Bus::Hall,
              { "DEEP STATE", "ABYSSAL SUB", "TUNNEL SNARE", "GHOST SNARE", "GHOST TICK", "SHIMMER OPEN", "HYPNO RIDE", "DARK SKY CRASH", "SUB TOM", "MELODIC", "CLAVE", "DARK CLAP", "DARK SHAKER", "DARK BELL", "SUB ZAP", "REVERSE SWELL" }, 0.43f },
            { "BERLIN MINIMAL", Bus::Clean,
              { "BERLIN ROUND", "SOFT ROLLER", "DENSE CRACK", "DRY RIM SHOT", "DUST TICK", "SOFT OPEN", "DRY RIDE", "SHORT CRASH", "DRY TOM", "ROUND SYNTH", "SIDE STICK", "TIGHT CLAP", "MARACA", "AGOGO", "BLIP", "SPECTRE HIT" }, 0.62f },
            { "SUB CATHEDRAL", Bus::Hall,
              { "LONG HALL", "OCEAN FLOOR", "BUNKER", "GHOST SNARE", "GHOST TICK", "LONG HISS", "WASH RIDE", "GONG CRASH", "SUB TOM", "SPACE TOM", "DEEP KNOCK", "DARK CLAP", "DARK SHAKER", "DARK BELL", "SUB ZAP", "DARK HUM" }, 0.42f },
            { "STEEL FACTORY", Bus::Hot,
              { "STEEL TOE", "CONCRETE", "METAL TOP", "TIGHT CLICK", "IRON CHICK", "CLANG OPEN", "IRON RIDE", "CHINA SMASH", "METAL TOM", "FM TOM", "METAL RIM", "GRIT CLAP", "SAND", "METAL TINK", "LASER", "METAL WIND" }, 0.48f },
            { "NIGHT DRIVE", Bus::Wide,
              { "FOG ROOM", "DUB PULSE", "COLD CRACK", "SPLIT TONE", "TIGHT CHROME", "WIDE OPEN", "PING RIDE", "BRIGHT CRASH", "ROUND SYNTH", "MELODIC", "CLAVE", "CLASSIC CLAP", "SWUNG SHAKE", "TRIANGLE", "BLIP", "GHOST" }, 0.47f },
            { "BUNKER RAVE", Bus::Hot,
              { "IRON PUNCH", "RUMBLE HEAD", "DENSE CRACK", "STATIC", "HEAVY METAL HAT", "TRASHY OPEN", "IRON RIDE", "DEEP CRASH", "DEEP FLOOR", "FM TOM", "METAL RIM", "GRIT CLAP", "SHAKER", "COWBELL", "LASER", "SIREN" }, 0.44f },
            { "HARD GROOVE MACHINE", Bus::Tight,
              { "HARD GROOVE", "TIGHT RAVE", "COLD CRACK", "DRY RIM SHOT", "NEEDLE", "WIDE OPEN", "DRY RIDE", "SHORT CRASH", "TRIBAL", "DRY TOM", "WOOD BLOCK", "TIGHT CLAP", "TAMBOURINE", "COWBELL", "BLIP", "SPECTRE HIT" }, 0.36f },
            { "SCHRANZ ENGINE", Bus::Crush,
              { "SCHRANZ", "RAVE GUN", "CRUSHED", "TRASH LID", "IRON CHICK", "TRASHY OPEN", "IRON RIDE", "CHINA SMASH", "METAL TOM", "LASER TOM", "METAL RIM", "GRIT CLAP", "SAND", "METAL TINK", "BUZZ SAW", "SIREN" }, 0.73f },
            { "DUB TECHNO SPACE", Bus::Hall,
              { "DUB PULSE", "SUB PRESSURE", "TUNNEL SNARE", "GHOST SNARE", "GHOST TICK", "SOFT OPEN", "WASH RIDE", "DARK SKY CRASH", "SPACE TOM", "MELODIC", "DEEP KNOCK", "DARK CLAP", "DARK SHAKER", "GLASS", "SUB ZAP", "REVERSE SWELL" }, 0.48f },
            { "COLD WAVE", Bus::Clean,
              { "COLD SINE", "SOFT ROLLER", "COLD CRACK", "TIGHT CLICK", "DUST TICK", "SOFT OPEN", "PING RIDE", "SPLASH", "ROUND SYNTH", "MELODIC", "CLAVE", "SNAP", "MARACA", "GLASS", "BEEP", "SPECTRE HIT" }, 0.52f },
            { "VOID RITUAL", Bus::Hall,
              { "DEEP STATE", "LONG HALL", "BUNKER", "DEEP TOM SNARE", "GHOST TICK", "CYMBAL HAT", "HYPNO RIDE", "GONG CRASH", "SUB TOM", "TRIBAL", "DEEP KNOCK", "DARK CLAP", "DARK SHAKER", "DARK BELL", "SUB ZAP", "DARK HUM" }, 0.44f },
            { "RUST AND IRON", Bus::Hot,
              { "DISTORTED FLOOR", "WAR DRUM", "THICK BODY", "TRASH LID", "HEAVY METAL HAT", "TRASHY OPEN", "IRON RIDE", "CHINA SMASH", "DEEP FLOOR", "METAL TOM", "METAL RIM", "GRIT CLAP", "SAND", "METAL TINK", "BUZZ SAW", "METAL WIND" }, 0.46f },
            { "MIDNIGHT TUNNEL", Bus::Warm,
              { "MIDNIGHT THUD", "DEEP STATE", "TUNNEL SNARE", "GHOST SNARE", "TIGHT CHROME", "DARK OPEN", "DARK RIDE", "DEEP CRASH", "DEEP FLOOR", "ROUND SYNTH", "SIDE STICK", "DARK CLAP", "SHAKER", "DARK BELL", "LASER", "GHOST" }, 0.52f },
            { "PEAK TIME", Bus::Hot,
              { "IRON PUNCH", "WAREHOUSE BOOM", "DENSE CRACK", "METAL TOP", "TIGHT CHROME", "SIZZLE WASH", "DARK RIDE", "BRIGHT CRASH", "DEEP FLOOR", "FM TOM", "SIDE STICK", "CLASSIC CLAP", "TAMBOURINE", "COWBELL", "DROP ZAP", "SIREN" }, 0.44f },
            { "FOG MACHINE", Bus::Wide,
              { "FOG ROOM", "VELVET FLOOR", "WAREHOUSE SNARE", "GHOST SNARE", "GHOST TICK", "SHIMMER OPEN", "HYPNO RIDE", "DEEP CRASH", "SPACE TOM", "ROUND SYNTH", "CLAVE", "LOOSE CLAP", "SWUNG SHAKE", "GLASS", "BLIP", "REVERSE SWELL" }, 0.54f },
            { "CONCRETE JUNGLE", Bus::Tight,
              { "CONCRETE", "PISTON", "DRY RIM SHOT", "TIGHT CLICK", "NEEDLE", "SOFT OPEN", "DRY RIDE", "SHORT CRASH", "DRY TOM", "TRIBAL", "WOOD BLOCK", "SNAP", "MARACA", "AGOGO", "BLIP", "SPECTRE HIT" }, 0.44f },
            { "BLACK SUN", Bus::Crush,
              { "BLACK METAL", "ABYSSAL SUB", "CRUSHED", "STATIC", "IRON CHICK", "CLANG OPEN", "IRON RIDE", "DARK SKY CRASH", "DEEP FLOOR", "METAL TOM", "METAL RIM", "GRIT CLAP", "DARK SHAKER", "DARK BELL", "SUB ZAP", "DARK HUM" }, 0.73f },
            { "ACID BASEMENT", Bus::Warm,
              { "HARD GROOVE", "SOFT ROLLER", "COLD CRACK", "SPLIT TONE", "TIGHT CHROME", "WIDE OPEN", "PING RIDE", "SHORT CRASH", "FM TOM", "LASER TOM", "CLAVE", "TIGHT CLAP", "SHAKER", "COWBELL", "LASER", "SIREN" }, 0.49f },
            { "POLAR NIGHT", Bus::Hall,
              { "OCEAN FLOOR", "COLD SINE", "GHOST SNARE", "TIGHT CLICK", "NEEDLE", "LONG HISS", "WASH RIDE", "DARK SKY CRASH", "SUB TOM", "SPACE TOM", "TICK", "DARK CLAP", "SAND", "TRIANGLE", "BEEP", "GHOST" }, 0.38f },
            { "MACHINE HEART", Bus::Tight,
              { "PISTON", "TIGHT RAVE", "METAL TOP", "DRY RIM SHOT", "DUST TICK", "SOFT OPEN", "DRY RIDE", "SPLASH", "DRY TOM", "FM TOM", "TICK", "SNAP", "MARACA", "METAL TINK", "BLIP", "SPECTRE HIT" }, 0.46f },
            { "NEBULA", Bus::Wide,
              { "VELVET FLOOR", "DUB PULSE", "SLOW SMACK", "GHOST SNARE", "GHOST TICK", "SHIMMER OPEN", "HYPNO RIDE", "DARK SKY CRASH", "SPACE TOM", "MELODIC", "CLAVE", "LOOSE CLAP", "SWUNG SHAKE", "GLASS", "DROP ZAP", "REVERSE SWELL" }, 0.50f },
            { "DISTORTED CHURCH", Bus::Crush,
              { "DISTORTED FLOOR", "LONG HALL", "CRUSHED", "TRASH LID", "HEAVY METAL HAT", "CYMBAL HAT", "HYPNO RIDE", "GONG CRASH", "DEEP FLOOR", "TRIBAL", "DEEP KNOCK", "GRIT CLAP", "DARK SHAKER", "DARK BELL", "BUZZ SAW", "DARK HUM" }, 0.66f },
            { "CLUB SYSTEM", Bus::Warm,
              { "BERLIN ROUND", "SUB PRESSURE", "DENSE CRACK", "TIGHT CLICK", "TIGHT CHROME", "WIDE OPEN", "DARK RIDE", "BRIGHT CRASH", "ROUND SYNTH", "FM TOM", "SIDE STICK", "CLASSIC CLAP", "SHAKER", "COWBELL", "LASER", "GHOST" }, 0.56f },
            { "ROLLING THUNDER", Bus::Hot,
              { "RUMBLE HEAD", "WAR DRUM", "THICK BODY", "BUNKER", "IRON CHICK", "DARK OPEN", "IRON RIDE", "DEEP CRASH", "DEEP FLOOR", "TRIBAL", "DEEP KNOCK", "DARK CLAP", "DARK SHAKER", "DARK BELL", "SUB ZAP", "DARK HUM" }, 0.43f },
            { "GLASS HOUSE", Bus::Clean,
              { "SOFT ROLLER", "COLD SINE", "SPLIT TONE", "TIGHT CLICK", "NEEDLE", "SOFT OPEN", "PING RIDE", "SPLASH", "MELODIC", "ROUND SYNTH", "CLAVE", "SNAP", "SAND", "GLASS", "BEEP", "SPECTRE HIT" }, 0.59f },
            { "TRIBAL MACHINES", Bus::Warm,
              { "WAR DRUM", "DEEP STATE", "THICK BODY", "DEEP TOM SNARE", "DRY SHAKE", "SOFT OPEN", "DARK RIDE", "SHORT CRASH", "TRIBAL", "DRY TOM", "WOOD BLOCK", "LOOSE CLAP", "TAMBOURINE", "AGOGO", "BLIP", "GHOST" }, 0.50f },
            { "SIGNAL LOSS", Bus::Crush,
              { "STEEL TOE", "RAVE GUN", "STATIC", "TRASH LID", "SWARM TICK", "SIZZLE WASH", "IRON RIDE", "CHINA SMASH", "LASER TOM", "METAL TOM", "METAL RIM", "GRIT CLAP", "SAND", "METAL TINK", "BUZZ SAW", "SIREN" }, 0.65f },
            { "DEEP LISTENING", Bus::Hall,
              { "COLD SINE", "ABYSSAL SUB", "GHOST SNARE", "DEEP TOM SNARE", "GHOST TICK", "SOFT OPEN", "DARK RIDE", "DARK SKY CRASH", "SUB TOM", "MELODIC", "DEEP KNOCK", "DARK CLAP", "DARK SHAKER", "DARK BELL", "SUB ZAP", "REVERSE SWELL" }, 0.55f },
            { "OVERDRIVE", Bus::Hot,
              { "INDUSTRIAL", "CONCRETE", "CRUSHED", "METAL TOP", "HEAVY METAL HAT", "TRASHY OPEN", "IRON RIDE", "CHINA SMASH", "METAL TOM", "FM TOM", "METAL RIM", "GRIT CLAP", "SHAKER", "COWBELL", "LASER", "METAL WIND" }, 0.42f },
            { "AFTERHOURS", Bus::Warm,
              { "MIDNIGHT THUD", "DUB PULSE", "WAREHOUSE SNARE", "GHOST SNARE", "DUST TICK", "DARK OPEN", "HYPNO RIDE", "DEEP CRASH", "DEEP FLOOR", "ROUND SYNTH", "SIDE STICK", "DARK CLAP", "SWUNG SHAKE", "DARK BELL", "BLIP", "GHOST" }, 0.56f },
            { "CHROME HORIZON", Bus::Wide,
              { "BERLIN ROUND", "SOFT ROLLER", "COLD CRACK", "METAL TOP", "TIGHT CHROME", "SHIMMER OPEN", "PING RIDE", "BRIGHT CRASH", "FM TOM", "LASER TOM", "CLAVE", "CLASSIC CLAP", "TAMBOURINE", "TRIANGLE", "DROP ZAP", "SIREN" }, 0.48f },
            { "GRAVEYARD SHIFT", Bus::Hall,
              { "DEEP STATE", "OCEAN FLOOR", "BUNKER", "GHOST SNARE", "IRON CHICK", "CYMBAL HAT", "WASH RIDE", "GONG CRASH", "SUB TOM", "SPACE TOM", "DEEP KNOCK", "DARK CLAP", "DARK SHAKER", "DARK BELL", "SUB ZAP", "DARK HUM" }, 0.43f },
            { "PULSE WIDTH", Bus::Tight,
              { "TIGHT RAVE", "PISTON", "TIGHT CLICK", "DRY RIM SHOT", "NEEDLE", "SOFT OPEN", "DRY RIDE", "SHORT CRASH", "DRY TOM", "FM TOM", "TICK", "TIGHT CLAP", "MARACA", "METAL TINK", "BLIP", "SPECTRE HIT" }, 0.46f },
            { "ECLIPSE", Bus::Warm,
              { "WAREHOUSE BOOM", "ABYSSAL SUB", "DENSE CRACK", "SPLIT TONE", "GHOST TICK", "WIDE OPEN", "HYPNO RIDE", "DARK SKY CRASH", "DEEP FLOOR", "MELODIC", "SIDE STICK", "CLASSIC CLAP", "SHAKER", "DARK BELL", "LASER", "REVERSE SWELL" }, 0.51f },
            { "TOXIC RAIN", Bus::Crush,
              { "BLACK METAL", "WAR DRUM", "STATIC", "CRUSHED", "SWARM TICK", "SIZZLE WASH", "IRON RIDE", "CHINA SMASH", "METAL TOM", "LASER TOM", "METAL RIM", "GRIT CLAP", "SAND", "METAL TINK", "DROP ZAP", "SIREN" }, 0.64f },
            { "UNDERGROUND RADIO", Bus::Clean,
              { "HARD GROOVE", "SOFT ROLLER", "WAREHOUSE SNARE", "TIGHT CLICK", "DUST TICK", "SOFT OPEN", "DRY RIDE", "SHORT CRASH", "DRY TOM", "ROUND SYNTH", "SIDE STICK", "TIGHT CLAP", "MARACA", "COWBELL", "BEEP", "SPECTRE HIT" }, 0.63f },
            { "ORBITAL", Bus::Wide,
              { "FOG ROOM", "DUB PULSE", "SLOW SMACK", "SPLIT TONE", "GHOST TICK", "SHIMMER OPEN", "PING RIDE", "DARK SKY CRASH", "SPACE TOM", "LASER TOM", "CLAVE", "LOOSE CLAP", "SWUNG SHAKE", "GLASS", "DROP ZAP", "GHOST" }, 0.45f },
            { "IRON LUNG", Bus::Hot,
              { "DISTORTED FLOOR", "RUMBLE HEAD", "THICK BODY", "STATIC", "IRON CHICK", "CLANG OPEN", "IRON RIDE", "DEEP CRASH", "DEEP FLOOR", "METAL TOM", "METAL RIM", "GRIT CLAP", "DARK SHAKER", "METAL TINK", "SUB ZAP", "METAL WIND" }, 0.43f },
            { "SILENT ALARM", Bus::Tight,
              { "STEEL TOE", "TIGHT RAVE", "TIGHT CLICK", "METAL TOP", "NEEDLE", "SOFT OPEN", "PING RIDE", "SPLASH", "FM TOM", "LASER TOM", "TICK", "SNAP", "SAND", "TRIANGLE", "LASER", "SIREN" }, 0.36f },
            { "THE DEEP END", Bus::Hall,
              { "SUB PRESSURE", "OCEAN FLOOR", "TUNNEL SNARE", "DEEP TOM SNARE", "GHOST TICK", "LONG HISS", "WASH RIDE", "GONG CRASH", "SUB TOM", "DEEP FLOOR", "DEEP KNOCK", "DARK CLAP", "DARK SHAKER", "DARK BELL", "SUB ZAP", "DARK HUM" }, 0.36f },
            { "RED LIGHT", Bus::Hot,
              { "IRON PUNCH", "WAREHOUSE BOOM", "COLD CRACK", "CRUSHED", "TIGHT CHROME", "TRASHY OPEN", "DARK RIDE", "BRIGHT CRASH", "DEEP FLOOR", "FM TOM", "METAL RIM", "GRIT CLAP", "TAMBOURINE", "COWBELL", "LASER", "SIREN" }, 0.46f },
            { "STATIC CHAPEL", Bus::Hall,
              { "LONG HALL", "DEEP STATE", "STATIC", "GHOST SNARE", "SWARM TICK", "CYMBAL HAT", "HYPNO RIDE", "GONG CRASH", "SPACE TOM", "MELODIC", "CLAVE", "DARK CLAP", "SAND", "GLASS", "BEEP", "REVERSE SWELL" }, 0.40f },
            { "MODULAR DREAMS", Bus::Wide,
              { "BERLIN ROUND", "COLD SINE", "SPLIT TONE", "TIGHT CLICK", "RING CLOSED", "SHIMMER OPEN", "BELL RIDE", "SPLASH", "MELODIC", "FM TOM", "CLAVE", "SNAP", "SWUNG SHAKE", "TRIANGLE", "BLIP", "SPECTRE HIT" }, 0.53f },
            { "BRUTALIST", Bus::Crush,
              { "SCHRANZ", "CONCRETE", "THICK BODY", "TRASH LID", "HEAVY METAL HAT", "CLANG OPEN", "IRON RIDE", "CHINA SMASH", "METAL TOM", "TRIBAL", "DEEP KNOCK", "GRIT CLAP", "SAND", "METAL TINK", "BUZZ SAW", "METAL WIND" }, 0.65f },
            { "LOW ORBIT", Bus::Warm,
              { "VELVET FLOOR", "SUB PRESSURE", "WAREHOUSE SNARE", "GHOST SNARE", "GHOST TICK", "WIDE OPEN", "DARK RIDE", "DEEP CRASH", "SUB TOM", "ROUND SYNTH", "SIDE STICK", "DARK CLAP", "SHAKER", "DARK BELL", "SUB ZAP", "GHOST" }, 0.50f },
            { "NEON GRAVE", Bus::Hot,
              { "RAVE GUN", "IRON PUNCH", "METAL TOP", "DRY RIM SHOT", "TIGHT CHROME", "SIZZLE WASH", "PING RIDE", "BRIGHT CRASH", "LASER TOM", "FM TOM", "METAL RIM", "CLASSIC CLAP", "TAMBOURINE", "COWBELL", "LASER", "SIREN" }, 0.43f },
            { "WHITE NOISE CULT", Bus::Crush,
              { "INDUSTRIAL", "BLACK METAL", "STATIC", "TRASH LID", "SWARM TICK", "LONG HISS", "WASH RIDE", "CHINA SMASH", "METAL TOM", "LASER TOM", "METAL RIM", "GRIT CLAP", "SAND", "METAL TINK", "DROP ZAP", "METAL WIND" }, 0.65f },
            { "SLOW BURN", Bus::Warm,
              { "DUB PULSE", "LONG HALL", "SLOW SMACK", "DEEP TOM SNARE", "DUST TICK", "DARK OPEN", "DARK RIDE", "DEEP CRASH", "DEEP FLOOR", "SPACE TOM", "DEEP KNOCK", "LOOSE CLAP", "SWUNG SHAKE", "DARK BELL", "SUB ZAP", "REVERSE SWELL" }, 0.49f },
            { "DARK SKIES", Bus::Warm,
              { "WAREHOUSE BOOM", "ABYSSAL SUB", "DENSE CRACK", "COLD CRACK", "TIGHT CHROME", "SHIMMER OPEN", "HYPNO RIDE", "DARK SKY CRASH", "DEEP FLOOR", "MELODIC", "SIDE STICK", "DARK CLAP", "DARK SHAKER", "DARK BELL", "LASER", "GHOST" }, 0.49f },
            { "ZERO GRAVITY", Bus::Wide,
              { "COLD SINE", "FOG ROOM", "GHOST SNARE", "SPLIT TONE", "NEEDLE", "SHIMMER OPEN", "BELL RIDE", "SPLASH", "SPACE TOM", "MELODIC", "TICK", "SNAP", "SAND", "GLASS", "DROP ZAP", "REVERSE SWELL" }, 0.49f },
        };
        return k;
    }

    // A voice preset written out as parameter values for one voice (by prefix), LEVEL and SEND left out.
    inline void addPreset (std::vector<std::pair<std::string, float>>& out, const char* prefix, const char* presetName)
    {
        const int idx = VoicePresets::find (presetName);
        if (idx < 0) return;
        const auto& values = VoicePresets::all()[static_cast<size_t> (idx)].values;
        size_t k = 0;
        const size_t plen = std::strlen (prefix);
        for (const auto& s : Params::specs)
        {
            if (std::strncmp (s.id, prefix, plen) != 0 || s.id[plen] != '_') continue;
            if (k >= values.size()) break;
            const std::string id (s.id);
            const bool skip = id.size() > 6 && (id.compare (id.size() - 6, 6, "_level") == 0 || id.compare (id.size() - 5, 5, "_send") == 0);
            if (! skip) out.emplace_back (id, values[k]);
            ++k;
        }
    }

    inline const std::vector<Patch>& all()
    {
        static const std::vector<Patch> patches = []
        {
            std::vector<Patch> p;
            p.push_back ({ "INIT", {} });
            for (const auto& kit : kits())
            {
                Patch patch { kit.name, busValues (kit.bus) };
                if (kit.level > 0.0f)
                {
                    for (auto& v : patch.values) if (v.first == "master_level") v.second = kit.level;
                    if (std::none_of (patch.values.begin(), patch.values.end(), [] (const auto& v) { return v.first == "master_level"; }))
                        patch.values.emplace_back ("master_level", kit.level);
                }
                for (int i = 0; i < 16; ++i)
                    if (kit.presets[i] != nullptr && kit.presets[i][0] != 0)
                        addPreset (patch.values, kitSlots[i], kit.presets[i]);
                p.push_back (std::move (patch));
            }
            return p;
        }();
        return patches;
    }
}
