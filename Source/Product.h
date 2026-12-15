// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

// The instrument's name lives here (and in CMakeLists.txt: PRODUCT_TARGET / PRODUCT_DISPLAY_NAME).
// To rename: change these strings and the two lines at the top of CMakeLists.txt, and rebuild. Nothing else
// in the code spells the name out.
namespace Product
{
    constexpr const char* name        = "DARK SKIES";                      // logo + host name
    constexpr const char* tagline     = "DIGITAL DRUM SYNTHESIZER";
    constexpr const char* folderName  = "DarkSkies";                       // user data folder (patches, patterns)
    constexpr const char* fileTag     = "DarkSkiesPatch";                   // root tag of a saved patch file
}
