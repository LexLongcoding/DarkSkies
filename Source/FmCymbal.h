// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "DspUtils.h"
#include <array>

// FM CYMBAL - six-operator inharmonic FM. The technical centrepiece: one engine plays closed hats, open hats,
// rides and crashes with a coherent metallic identity.
//  - Six sine operators on inharmonic ratios. METAL morphs the ratio set from a classic analogue-hat cluster
//    (1, 1.48, 1.80, 2.55, 2.63, 3.90) toward a harder, wider inharmonic set, and raises cross-modulation.
//  - Six curated algorithms (ALGO): PAIRS, TWIN STACK, CROSS RING, BELL TREE, SWARM, GONG - each a fixed
//    modulation matrix with carriers and self-feedback chosen to stay musical at any setting.
//  - Every operator has its own envelope. Modulators fade faster than carriers, so the spectrum darkens as
//    the hit rings; carriers decay at a rate that depends on their frequency (DAMPING sets how much), and a
//    dynamic low-pass falls over the tail - upper partials die before the lower resonances, giving rides and
//    crashes depth instead of a flat noise wash.
//  - Noise excitation: a short high-passed burst at the hit (also fed into the carriers' phase), and a
//    sizzle that rides the main envelope.
//  - BODY adds a resonant low-mid peak and lengthens the low carriers (the bell of a ride, the thud of a hat).
//  - SHIMMER: slow, independent drift of each operator's frequency and pan, plus longer-lived modulation.
//  - WIDTH spreads the carriers across the stereo field; the side signal is high-passed at 350 Hz, so low
//    content never widens.
// The instrument (Kind) sets the base pitch and voicing; the parameters do the rest.
class FmCymbal
{
public:
    enum class Kind { ClosedHat, OpenHat, Ride, Crash };
    static constexpr int numAlgorithms = 6;
    static const char* algorithmName (int a)
    {
        static constexpr const char* names[numAlgorithms] = { "PAIRS", "TWIN STACK", "CROSS RING", "BELL TREE", "SWARM", "GONG" };
        return names[std::clamp (a, 0, numAlgorithms - 1)];
    }

    struct Params
    {
        Kind kind = Kind::ClosedHat;
        float tune       = 0.0f;   // semitones -12..+12
        float metal      = 0.5f;
        float shimmer    = 0.3f;
        float body       = 0.3f;
        float brightness = 0.6f;
        float decay      = 0.08f;  // seconds to -60 dB (instrument-specific range)
        float modulation = 0.5f;
        float width      = 0.4f;
        float damping    = 0.4f;
        int   algorithm  = 0;      // 0..5
        float level      = 0.6f;
    };

    void setSeed (uint32_t s) { noise = Dsp::Noise (s); lfoSeed = s; }
    void setParams (const Params& p) { params = p; }

    void prepare (double sr)
    {
        sampleRate = sr;
        sideHp.setCutoff (350.0f, sr);
        reset();
    }

    void reset()
    {
        active = false;
        for (auto& o : ops) o = Op {};
        mainEnv = burst = 0.0f;
        quiet = 0;
        sideHp.reset();
        for (auto* f : { &hpL, &hpR, &hpL2, &hpR2, &lpL, &lpR, &bodyBp }) f->reset();
        burstHp.reset();
    }

    void trigger (float vel)
    {
        const auto& p = params;
        const float sr = static_cast<float> (sampleRate);
        const float v = std::clamp (vel, 0.0f, 1.0f);
        velAmp = Dsp::velocityGain (vel);
        const float bright = 0.65f + 0.35f * v;
        const auto& k = voicing (p.kind);
        const auto& al = algorithms()[static_cast<size_t> (std::clamp (p.algorithm, 0, numAlgorithms - 1))];

        const float base = k.baseHz * std::pow (2.0f, std::clamp (p.tune, -12.0f, 12.0f) / 12.0f);
        static constexpr float mild[6]   = { 1.000f, 1.483f, 1.800f, 2.546f, 2.630f, 3.897f };
        static constexpr float strong[6] = { 1.000f, 1.619f, 2.414f, 3.469f, 4.593f, 6.135f };
        static constexpr float pans[6]   = { -0.9f, 0.65f, -0.35f, 0.95f, -0.7f, 0.2f };
        const float decay = std::clamp (p.decay, 0.01f, 12.0f);
        const float dampExp = 0.25f + 1.5f * p.damping;
        const float index = (0.15f + 1.35f * p.modulation) * (0.6f + 0.4f * v) * al.indexScale;

        Dsp::Noise rng (lfoSeed + static_cast<uint32_t> (++hitCount) * 977u);
        float carrierSum = 0.0f;
        for (size_t i = 0; i < 6; ++i)
        {
            auto& o = ops[i];
            const float ratio = mild[i] + (strong[i] - mild[i]) * p.metal;
            o.hz = base * ratio;
            o.phase = 0.5f * (rng.next() + 1.0f);     // free-running analogue-style phases: no two hits alike
            o.out = 0.0f;
            o.isCarrier = al.out[i] > 0.0f;
            // carriers: frequency-dependent decay (higher partials die sooner); low ones stretched by BODY
            const float rel = std::pow (mild[0] / ratio, dampExp);
            const float bodyStretch = 1.0f + p.body * (i < 2 ? 0.9f : 0.2f);
            const float tau = o.isCarrier ? decay * rel * bodyStretch
                                          : decay * (0.12f + 0.55f * p.shimmer) * k.modLife;
            o.env = 1.0f;
            o.coeff = Dsp::decayCoeff (std::max (tau, 0.004f), sampleRate);
            // modulation index, reduced on high operators to keep aliasing down
            o.index = index * std::min (1.0f, 5200.0f / o.hz) * (1.0f + p.metal * 0.6f);
            o.gain = al.out[i] * (i < 2 ? 1.0f + p.body * 0.8f : 1.0f);
            o.fb = al.fb[i] * (0.4f + 0.6f * p.metal);
            o.pan = pans[i] * p.width;
            o.lfoRate = (0.25f + 0.9f * (rng.next() + 1.0f)) * (0.5f + p.shimmer * 4.0f);
            o.lfoPhase = 0.5f * (rng.next() + 1.0f);
            carrierSum += al.out[i];
        }
        outNorm = 1.0f / std::sqrt (std::max (carrierSum, 0.5f));

        // main envelope (sizzle) and the attack: hats snap, crashes bloom
        mainEnv = 1.0f;
        mainCoeff = Dsp::decayCoeff (decay * 0.8f, sampleRate);
        attack = 0.0f;
        attackStep = 1.0f / (k.attackSec * sr);
        burst = 1.0f;
        burstCoeff = Dsp::decayCoeff (k.burstSec, sampleRate);
        burstHp.setCoefficients (6500.0f, 0.7f, sampleRate);

        // spectral shaping: high-pass by BRIGHTNESS, a low-pass that falls over the tail (DAMPING)
        const float hpHz = k.hpHz * std::pow (2.0f, (0.5f - p.brightness) * 2.2f) * (1.0f - 0.45f * p.body);
        for (auto* f : { &hpL, &hpR, &hpL2, &hpR2 }) f->setCoefficients (hpHz, 0.65f, sampleRate);   // 24 dB/oct
        lpStart = std::min (0.45f * sr, (7000.0f + 13000.0f * p.brightness) * bright);
        lpFloor = lpStart * (1.0f - 0.82f * p.damping);
        lpNow = lpStart;
        lpCoeff = Dsp::decayCoeff (decay * 0.9f, sampleRate);
        for (auto* f : { &lpL, &lpR }) f->setCoefficients (lpNow, 0.55f, sampleRate);
        bodyBp.setCoefficients (base * k.bodyMult, 2.2f, sampleRate);
        bodyAmt = p.body * k.bodyGain;
        sizzleAmt = k.sizzle * (0.4f + 0.6f * p.brightness);
        shimmerDepth = 0.0065f * p.shimmer;
        counter = 0;
        quiet = 0;
        active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        const float sr = static_cast<float> (sampleRate);
        const auto& al = algorithms()[static_cast<size_t> (std::clamp (p.algorithm, 0, numAlgorithms - 1))];

        // every 16 samples: shimmer drift, falling low-pass
        if ((counter++ & 15) == 0)
        {
            for (auto& o : ops)
            {
                o.lfoPhase += o.lfoRate * 16.0f / sr;
                if (o.lfoPhase >= 1.0f) o.lfoPhase -= 1.0f;
                o.lfo = Dsp::fastSin (o.lfoPhase);
                o.inc = o.hz * (1.0f + shimmerDepth * o.lfo) / sr;
            }
            lpNow = lpFloor + (lpNow - lpFloor) * std::pow (lpCoeff, 16.0f);
            for (auto* f : { &lpL, &lpR }) f->setCoefficients (lpNow, 0.55f, sampleRate);
        }

        if (attack < 1.0f) attack = std::min (1.0f, attack + attackStep);
        burst *= burstCoeff;
        const float n = noise.next();
        const float burstSig = burstHp.process (n).high * burst;

        // operators: one-sample-delayed modulation network (all links), so any matrix is stable
        std::array<float, 6> prev;
        for (size_t i = 0; i < 6; ++i) prev[i] = ops[i].out;
        float L = 0.0f, R = 0.0f, M = 0.0f;
        for (size_t i = 0; i < 6; ++i)
        {
            auto& o = ops[i];
            float pm = o.fb * prev[i];
            for (size_t j = 0; j < 6; ++j)
                pm += al.mod[i][j] * prev[j] * ops[j].index;
            if (o.isCarrier) pm += burstSig * 0.08f;
            o.phase += o.inc;
            if (o.phase >= 1.0f) o.phase -= 1.0f;
            o.out = Dsp::fastSin (o.phase + pm) * o.env;
            o.env *= o.coeff;
            if (o.isCarrier)
            {
                const float s = o.out * o.gain;
                const float pan = std::clamp (o.pan * (1.0f + 0.35f * o.lfo * shimmerDepth * 150.0f), -1.0f, 1.0f);
                L += s * (1.0f - pan);
                R += s * (1.0f + pan);
                M += s;
            }
        }

        mainEnv *= mainCoeff;
        const float sizzle = n * mainEnv * sizzleAmt + burstSig * 0.9f;
        const float body = bodyBp.process (M).band * bodyAmt;
        L = (L * 0.5f + body) * outNorm + sizzle;
        R = (R * 0.5f + body) * outNorm + sizzle;

        L = lpL.process (hpL2.process (hpL.process (L).high).high).low;
        R = lpR.process (hpR2.process (hpR.process (R).high).high).low;

        // keep the lows mono: high-pass the side signal
        const float mid = 0.5f * (L + R);
        const float side = sideHp.highpass (0.5f * (L - R));
        const float g = params.level * velAmp * attack * 1.6f;
        l = (mid + side) * g;
        r = (mid - side) * g;

        float maxEnv = mainEnv;
        for (const auto& o : ops) if (o.isCarrier) maxEnv = std::max (maxEnv, o.env);
        if (maxEnv < 3.0e-5f && std::abs (l) + std::abs (r) < 2.0e-5f) { if (++quiet > 512) active = false; }
        else quiet = 0;
    }

    bool isActive() const noexcept { return active; }

private:
    struct Op
    {
        float hz = 1000.0f, inc = 0.0f, phase = 0.0f, out = 0.0f, env = 0.0f, coeff = 0.0f;
        float index = 0.0f, gain = 0.0f, fb = 0.0f, pan = 0.0f, lfo = 0.0f, lfoRate = 1.0f, lfoPhase = 0.0f;
        bool isCarrier = false;
    };

    struct Algorithm
    {
        float mod[6][6];   // mod[i][j]: operator j modulates operator i (cycles per unit index)
        float out[6];      // carrier gains
        float fb[6];       // self-feedback
        float indexScale;
    };

    static const std::array<Algorithm, numAlgorithms>& algorithms()
    {
        static const std::array<Algorithm, numAlgorithms> a = [] {
            std::array<Algorithm, numAlgorithms> x {};
            // PAIRS: three modulator->carrier pairs (classic metallic cluster)
            x[0].mod[0][1] = 1.0f; x[0].mod[2][3] = 1.0f; x[0].mod[4][5] = 1.0f;
            x[0].out[0] = 1.0f; x[0].out[2] = 0.9f; x[0].out[4] = 0.8f;
            x[0].fb[5] = 0.06f; x[0].indexScale = 1.0f;
            // TWIN STACK: two 3-operator chains, denser and brighter
            x[1].mod[0][1] = 0.8f; x[1].mod[1][2] = 0.8f; x[1].mod[3][4] = 0.8f; x[1].mod[4][5] = 0.8f;
            x[1].out[0] = 1.0f; x[1].out[3] = 0.9f;
            x[1].fb[2] = 0.08f; x[1].fb[5] = 0.08f; x[1].indexScale = 0.85f;
            // CROSS RING: pairs modulating each other - clangy, ring-modulator-like
            x[2].mod[0][1] = 0.7f; x[2].mod[1][0] = 0.7f; x[2].mod[2][3] = 0.7f; x[2].mod[3][2] = 0.7f;
            x[2].mod[4][5] = 0.7f; x[2].mod[5][4] = 0.7f;
            for (int i = 0; i < 6; ++i) x[2].out[i] = 0.55f;
            x[2].indexScale = 0.8f;
            // BELL TREE: one modulator over three carriers, plus a pair - bell-like, good rides
            x[3].mod[0][5] = 0.9f; x[3].mod[1][5] = 0.7f; x[3].mod[2][5] = 0.5f; x[3].mod[3][4] = 0.8f;
            x[3].out[0] = 1.0f; x[3].out[1] = 0.8f; x[3].out[2] = 0.7f; x[3].out[3] = 0.6f;
            x[3].fb[5] = 0.1f; x[3].indexScale = 0.9f;
            // SWARM: a six-operator chain, every operator heard - dense, noisy, good open hats / crashes
            for (int i = 0; i < 5; ++i) x[4].mod[i][i + 1] = 0.75f;
            for (int i = 0; i < 6; ++i) x[4].out[i] = 0.9f - 0.12f * static_cast<float> (i);
            x[4].fb[5] = 0.18f; x[4].indexScale = 0.75f;
            // GONG: 6 -> (4, 5), (4, 5) -> (1, 2, 3) - deep, complex, slowly evolving
            x[5].mod[3][5] = 0.8f; x[5].mod[4][5] = 0.6f;
            x[5].mod[0][3] = 0.7f; x[5].mod[1][3] = 0.5f; x[5].mod[1][4] = 0.5f; x[5].mod[2][4] = 0.7f;
            x[5].out[0] = 1.0f; x[5].out[1] = 0.85f; x[5].out[2] = 0.7f;
            x[5].fb[5] = 0.12f; x[5].indexScale = 0.9f;
            return x;
        }();
        return a;
    }

    struct Voicing { float baseHz, hpHz, attackSec, burstSec, sizzle, modLife, bodyMult, bodyGain; };
    static const Voicing& voicing (Kind k)
    {
        static constexpr Voicing v[4] = {
            { 410.0f, 5200.0f, 0.0004f, 0.003f, 0.22f, 0.6f, 2.0f, 0.8f },   // closed hat
            { 400.0f, 4300.0f, 0.0006f, 0.006f, 0.30f, 0.8f, 2.0f, 0.8f },   // open hat
            { 300.0f, 1700.0f, 0.0008f, 0.004f, 0.14f, 1.0f, 2.6f, 1.4f },   // ride (body = bell)
            { 255.0f, 1900.0f, 0.0060f, 0.010f, 0.34f, 1.0f, 1.8f, 1.0f } }; // crash (blooms)
        return v[static_cast<int> (k)];
    }

    Params params;
    double sampleRate = 48000.0;
    Dsp::Noise noise;
    uint32_t lfoSeed = 1u, hitCount = 0;
    std::array<Op, 6> ops {};
    Dsp::Svf hpL, hpR, hpL2, hpR2, lpL, lpR, bodyBp, burstHp;
    Dsp::OnePole sideHp;
    float velAmp = 1.0f, outNorm = 1.0f, mainEnv = 0.0f, mainCoeff = 0.0f, attack = 0.0f, attackStep = 1.0f;
    float burst = 0.0f, burstCoeff = 0.0f, lpStart = 18000.0f, lpFloor = 8000.0f, lpNow = 18000.0f, lpCoeff = 0.0f;
    float bodyAmt = 0.0f, sizzleAmt = 0.0f, shimmerDepth = 0.0f;
    uint32_t counter = 0;
    int quiet = 0;
    bool active = false;
};
