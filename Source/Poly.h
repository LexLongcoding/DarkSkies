// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

// Voice allocation for one instrument. Eight instruments do not mean eight notes: each instrument owns N
// voices, so a new hit never cuts the tail of the last one (cymbals ring on, rolls overlap). When all N are
// busy the oldest voice is faded out over a few milliseconds (never a hard cut, so no click) and the new hit
// takes a free voice.
//
// selfChoke: a new hit fades the instrument's other voices (kicks: overlapping low ends fight each other, so
// the old kick steps aside in 6 ms instead of being cut). choke(): an outside instrument silences this one
// (the closed hat chokes the open hat).
//
// V must provide: Params, prepare(sr), reset(), setParams(const Params&), trigger(vel),
// process(float& l, float& r) (writes, not adds), isActive().
template <class V, int N>
class Poly
{
public:
    using Params = typename V::Params;

    explicit Poly (uint32_t seed = 1u)
    {
        for (int i = 0; i < N; ++i) voices[static_cast<size_t> (i)].setSeed (seed * 2654435761u + static_cast<uint32_t> (i) * 40503u + 1u);
    }

    void prepare (double sr)
    {
        sampleRate = sr;
        for (auto& v : voices) v.prepare (sr);
        reset();
    }

    void reset()
    {
        for (auto& v : voices) v.reset();
        gain.fill (1.0f);
        fadeStep.fill (0.0f);
        age.fill (0);
    }

    void setParams (const Params& p)
    {
        for (auto& v : voices) v.setParams (p);
    }

    void trigger (float velocity, bool selfChoke = false)
    {
        if (selfChoke)
            fadeAll (0.006f);

        int slot = -1;
        for (int i = 0; i < N && slot < 0; ++i)   // a silent voice
            if (! voices[static_cast<size_t> (i)].isActive())
                slot = i;
        if (slot < 0)                           // else a voice that is fading anyway, oldest first
            slot = oldest (true);
        if (slot < 0)                           // else the oldest: fade it, and take the next oldest
        {
            const int o = oldest (false);
            startFade (o, 0.004f);
            int second = -1;
            uint32_t best = 0;
            for (int i = 0; i < N; ++i)
                if (i != o && (second < 0 || age[static_cast<size_t> (i)] > best)) { second = i; best = age[static_cast<size_t> (i)]; }
            slot = second >= 0 ? second : o;
        }

        const auto s = static_cast<size_t> (slot);
        voices[s].trigger (velocity);
        gain[s] = 1.0f;
        fadeStep[s] = 0.0f;
        for (auto& a : age) ++a;
        age[s] = 0;
    }

    void choke (float seconds = 0.03f) { fadeAll (seconds); }

    void process (float& l, float& r) noexcept
    {
        l = r = 0.0f;
        for (size_t i = 0; i < static_cast<size_t> (N); ++i)
        {
            if (! voices[i].isActive())
                continue;
            float vl = 0.0f, vr = 0.0f;
            voices[i].process (vl, vr);
            if (fadeStep[i] > 0.0f)
            {
                gain[i] -= fadeStep[i];
                if (gain[i] <= 0.0f)
                {
                    voices[i].reset();
                    gain[i] = 1.0f;
                    fadeStep[i] = 0.0f;
                    continue;
                }
                const float g = gain[i] * gain[i];   // smooth (quadratic) fade
                vl *= g; vr *= g;
            }
            l += vl; r += vr;
        }
    }

    bool isActive() const noexcept
    {
        for (const auto& v : voices)
            if (v.isActive()) return true;
        return false;
    }

    int activeVoices() const noexcept
    {
        int n = 0;
        for (const auto& v : voices) n += v.isActive() ? 1 : 0;
        return n;
    }

private:
    void startFade (int i, float seconds)
    {
        const auto s = static_cast<size_t> (i);
        if (voices[s].isActive())
            fadeStep[s] = std::max (fadeStep[s], 1.0f / std::max (1.0f, seconds * static_cast<float> (sampleRate)));
    }

    void fadeAll (float seconds)
    {
        for (int i = 0; i < N; ++i) startFade (i, seconds);
    }

    int oldest (bool fadingOnly) const
    {
        int o = -1;
        uint32_t best = 0;
        for (int i = 0; i < N; ++i)
        {
            const auto s = static_cast<size_t> (i);
            if (fadingOnly && fadeStep[s] <= 0.0f) continue;
            if (o < 0 || age[s] > best) { o = i; best = age[s]; }
        }
        return o;
    }

    std::array<V, N> voices {};
    std::array<float, N> gain {}, fadeStep {};
    std::array<uint32_t, N> age {};
    double sampleRate = 48000.0;
};
