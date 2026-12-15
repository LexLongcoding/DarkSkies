// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "DspUtils.h"

// SNARE - dual resonator + noise synthesis. Built to sound thick and tonal, not like a thin noise burst:
//   resonator A  the head's fundamental, a sine with a short pitch kick at the hit;
//   resonator B  an FM-capable upper resonator (membrane mode ~1.59x, modulated at ~2.33x) - TONE opens
//                its FM index, BALANCE moves weight from A to B;
//   noise        white noise through a tunable "snare wire" band (follows TUNE and TONE) plus a low band
//                for density; the wires' level rides the head's motion, so the noise is coupled to the body
//                instead of floating on top of it;
//   snap         an independent transient: a high-passed tick and a few cycles of a high sine.
// BODY sets the resonators' level and length, NOISE the wires, DECAY the overall length, DRIVE saturates
// the sum (normalised), TONE brightens wires, FM and the final low-pass. Harder hits are brighter.
class SnareEngine
{
public:
    struct Params
    {
        float tuneHz  = 185.0f;  // 120..400
        float body    = 0.6f;
        float noise   = 0.55f;
        float snap    = 0.5f;
        float decay   = 0.28f;   // seconds, 0.05..1.2
        float tone    = 0.5f;
        float drive   = 0.25f;
        float balance = 0.4f;    // 0 = low resonator, 1 = upper FM resonator
        float level   = 0.8f;
    };

    void setSeed (uint32_t s) { noise = Dsp::Noise (s); }
    void setParams (const Params& p) { params = p; }

    void prepare (double sr)
    {
        sampleRate = sr;
        dc.setCutoff (40.0f, sr);
        reset();
    }

    void reset()
    {
        active = false;
        envA = envB = envBm = envN = envS = 0.0f;
        quiet = 0;
        wireBp.reset(); wireHp.reset(); lowNoise.reset(); snapHp.reset(); outLp.reset(); dc.reset();
    }

    void trigger (float vel)
    {
        const auto& p = params;
        const float sr = static_cast<float> (sampleRate);
        const float v = std::clamp (vel, 0.0f, 1.0f);
        velAmp = Dsp::velocityGain (vel);
        bright = 0.6f + 0.4f * v;

        phA = phB = phM = phC = phS = 0.0f;
        rising = true;
        pitchEnv = 1.0f;
        cPitch = coeff (0.005f + 0.006f * (1.0f - p.snap));
        const float d = std::clamp (p.decay, 0.03f, 2.0f);
        cA  = Dsp::decayCoeff (d * (0.35f + 0.55f * p.body), sampleRate);
        cB  = Dsp::decayCoeff (d * (0.22f + 0.35f * p.body), sampleRate);
        cBm = Dsp::decayCoeff (d * 0.12f, sampleRate);
        cN  = Dsp::decayCoeff (d, sampleRate);
        cS  = coeff (0.0016f);
        envA = envB = envBm = 1.0f;
        envN = 0.0f;                 // wires answer a fraction of a ms after the head
        nAttack = 1.0f / (0.0012f * sr);
        nDelay = static_cast<int> (0.0004f * sr);
        envS = 1.0f;

        const float wireHz = std::clamp (p.tuneHz * 14.0f * (0.55f + 0.9f * p.tone) * bright, 1200.0f, 11000.0f);
        wireBp.setCoefficients (wireHz, 0.75f, sampleRate);
        wireHp.setCutoff (500.0f, sampleRate);
        lowNoise.setCoefficients (std::clamp (p.tuneHz * 5.0f, 600.0f, 1800.0f), 0.8f, sampleRate);
        snapHp.setCutoff (2800.0f, sampleRate);
        outLp.setCoefficients (2600.0f * std::pow (2.0f, p.tone * 2.6f) * bright, 0.6f, sampleRate);

        gainA = (1.0f - 0.75f * p.balance) * p.body;
        gainB = (0.25f + 0.85f * p.balance) * p.body * 0.75f;
        fmIndex = (0.3f + 2.4f * p.tone) * bright;
        satGain = 1.0f + p.drive * 6.0f;
        satNorm = 1.0f / Dsp::asymSat (satGain * 0.8f, 0.15f) * 0.8f;
        snapHz = 2400.0f + 2600.0f * p.tone;
        quiet = 0;
        active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        const float sr = static_cast<float> (sampleRate);

        // resonators
        const float fA = p.tuneHz * (1.0f + (0.35f + 0.5f * p.snap) * pitchEnv);
        pitchEnv *= cPitch;
        phA = wrap (phA + fA / sr);
        const float a = Dsp::fastSin (phA) * envA;
        envA *= cA;

        const float fB = fA * 1.593f;
        phM = wrap (phM + fA * 2.331f / sr);
        const float mod = Dsp::fastSin (phM) * fmIndex * envBm * 0.159f;   // index in cycles
        envBm *= cBm;
        phB = wrap (phB + fB / sr);
        const float b = Dsp::fastSin (phB + mod) * envB;
        phC = wrap (phC + fA * 2.135f / sr);
        const float c = Dsp::fastSin (phC) * envB * 0.25f;
        envB *= cB;

        // wires: delayed onset, quick rise, ride on the head's motion
        if (nDelay > 0) --nDelay;
        else if (rising) { envN += nAttack; if (envN >= 1.0f) { envN = 1.0f; rising = false; } }
        else envN *= cN;
        const float w = noise.next();
        const float wires = wireBp.process (wireHp.highpass (w)).band * 1.7f + lowNoise.process (w).band * 0.55f;
        const float coupling = 0.6f + 0.9f * std::abs (a + b);
        const float n = wires * envN * coupling * p.noise;

        // snap
        envS *= cS;
        phS = wrap (phS + snapHz / sr);
        const float s = (snapHp.highpass (w) * 1.4f + Dsp::fastSin (phS) * 0.5f) * envS * p.snap * bright;

        float y = a * gainA + (b + c) * gainB + n + s;
        y = Dsp::asymSat (y * satGain * 0.8f, 0.15f) * satNorm;
        y = outLp.process (y).low;
        y = dc.highpass (y) * p.level * velAmp;
        l = r = y;

        if (! rising && nDelay <= 0 && envN < 2.0e-5f && envA < 2.0e-5f && std::abs (y) < 1.0e-5f)
        { if (++quiet > 512) active = false; }
        else quiet = 0;
    }

    bool isActive() const noexcept { return active; }

private:
    static float wrap (float x) noexcept { return x >= 1.0f ? x - 1.0f : x; }
    float coeff (float tauSec) const { return std::exp (-1.0f / (std::max (tauSec, 1.0e-4f) * static_cast<float> (sampleRate))); }

    Params params;
    double sampleRate = 48000.0;
    Dsp::Noise noise;
    Dsp::Svf wireBp, lowNoise, outLp;
    Dsp::OnePole wireHp, snapHp, dc;
    float velAmp = 1.0f, bright = 1.0f;
    float phA = 0.0f, phB = 0.0f, phM = 0.0f, phC = 0.0f, phS = 0.0f, pitchEnv = 0.0f, cPitch = 0.0f;
    float envA = 0.0f, envB = 0.0f, envBm = 0.0f, envN = 0.0f, envS = 0.0f;
    float cA = 0.0f, cB = 0.0f, cBm = 0.0f, cN = 0.0f, cS = 0.0f, nAttack = 1.0f;
    float gainA = 0.0f, gainB = 0.0f, fmIndex = 0.0f, satGain = 1.0f, satNorm = 1.0f, snapHz = 3000.0f;
    int nDelay = 0, quiet = 0;
    bool rising = true, active = false;
};
