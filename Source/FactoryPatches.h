// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <utility>
#include <vector>

// Built-in kits (whole-instrument patches). Each lists only what differs from the defaults (real units:
// Hz, seconds, 0..1 amounts, dB, ms); everything else loads at its default. Single-voice sounds live in
// VoicePresets.h.
namespace FactoryPatches
{
    struct Patch
    {
        const char* name;
        std::vector<std::pair<const char*, float>> values;
    };

    inline const std::vector<Patch>& all()
    {
        static const std::vector<Patch> patches {
            { "INIT", {} },

            { "WAREHOUSE 4AM", {
                { "k1_tune", 45.0f }, { "k1_weight", 0.75f }, { "k1_body", 0.8f }, { "k1_punch", 0.5f }, { "k1_click", 0.25f },
                { "k1_decay", 0.9f }, { "k1_drive", 0.25f }, { "k1_tone", 0.4f },
                { "sn1_tune", 170.0f }, { "sn1_body", 0.75f }, { "sn1_decay", 0.45f }, { "sn1_tone", 0.35f }, { "sn1_send", 0.25f },
                { "hhc_metal", 0.6f }, { "hhc_decay", 0.06f }, { "hho_decay", 0.7f }, { "hho_bright", 0.45f },
                { "ride_algo", 6.0f }, { "ride_decay", 5.0f }, { "ride_shimmer", 0.65f },
                { "room_size", 0.55f }, { "room_level", 0.7f }, { "tube_drive", 0.35f } } },

            { "INDUSTRIAL PRESSURE", {
                { "k1_tune", 49.0f }, { "k1_weight", 0.5f }, { "k1_punch", 0.9f }, { "k1_click", 0.7f }, { "k1_drop", 0.7f },
                { "k1_decay", 0.5f }, { "k1_drive", 0.7f }, { "k1_tone", 0.65f },
                { "sn1_drive", 0.85f }, { "sn1_snap", 0.8f }, { "sn1_noise", 0.75f },
                { "hhc_algo", 2.0f }, { "hhc_metal", 0.85f }, { "hho_algo", 2.0f }, { "hho_metal", 0.85f },
                { "crash_algo", 3.0f }, { "crash_metal", 0.95f },
                { "tube_drive", 0.6f }, { "tube_bias", 0.7f }, { "comp_thresh", -16.0f }, { "comp_ratio", 4.0f },
                { "trans_attack", 0.3f } } },

            { "HYPNOTIC DEPTH", {
                { "k1_tune", 43.0f }, { "k1_weight", 0.8f }, { "k1_body", 0.85f }, { "k1_decay", 1.1f }, { "k1_drop", 0.55f },
                { "toml_tune", 65.0f }, { "toml_decay", 1.1f }, { "tomh_tune", 98.0f }, { "tomh_harm", 0.0f },
                { "ride_algo", 6.0f }, { "ride_tune", -2.0f }, { "ride_shimmer", 0.65f }, { "ride_decay", 5.0f },
                { "hho_shimmer", 0.85f }, { "hho_algo", 4.0f },
                { "phantom_level", 0.7f }, { "phantom_send", 0.5f },
                { "room_size", 0.7f }, { "room_damp", 0.75f }, { "room_level", 0.8f }, { "width_amount", 1.3f } } },

            { "BERLIN MINIMAL", {
                { "k1_tune", 50.0f }, { "k1_weight", 0.6f }, { "k1_body", 0.7f }, { "k1_punch", 0.55f }, { "k1_click", 0.3f },
                { "k1_decay", 0.6f }, { "k1_tone", 0.45f },
                { "sn2_tune", 280.0f }, { "sn2_decay", 0.12f }, { "sn2_snap", 0.85f },
                { "hhc_decay", 0.035f }, { "hhc_metal", 0.3f }, { "hhc_bright", 0.8f },
                { "rim_wood", 0.75f }, { "rim_send", 0.25f }, { "clap_spread", 0.6f }, { "clap_send", 0.35f },
                { "tube_drive", 0.15f }, { "comp_thresh", -8.0f } } },

            { "SUB CATHEDRAL", {
                { "k1_tune", 41.0f }, { "k1_weight", 0.9f }, { "k1_body", 0.9f }, { "k1_punch", 0.3f }, { "k1_click", 0.12f },
                { "k1_drop", 0.35f }, { "k1_decay", 1.4f }, { "k1_tone", 0.3f },
                { "crash_algo", 6.0f }, { "crash_tune", -5.0f }, { "crash_decay", 6.0f },
                { "phantom_tune", 70.0f }, { "phantom_swell", 0.8f }, { "phantom_decay", 3.0f },
                { "room_size", 0.85f }, { "room_level", 0.75f }, { "tube_drive", 0.3f } } },
        };
        return patches;
    }
}
