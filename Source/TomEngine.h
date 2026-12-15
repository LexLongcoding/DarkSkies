// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "DspUtils.h"

// TOM - tuned digital resonator synthesis. Three interacting oscillator modes with a pitch-drop envelope:
//   mode 1 the fundamental (TUNE), mode 2 and mode 3 above it. HARM moves the upper modes from a round,
//   harmonic, distinctly synthetic set (2x, 3x) to membrane-like inharmonic ratios (1.59x, 2.14x).
//   The modes interact: mode 1 frequency-modulates modes 2 and 3 (FM colouration), and the summed motion
//   feeds back gently into mode 1 - so the tom has one voice rather than three sines.
//   BODY shapes the resonance: more BODY = more weight in the fundamental plus a resonant low-mid peak.
//   DAMPING makes upper modes die faster than the fundamental (and shortens everything a little).
// With a clean fundamental and a stable pitch at the end of the drop, toms can be played melodically.
class TomEngine
{
public:
    struct Params
    {
        float tuneHz = 110.0f;   // 45..400
        float drop   = 0.35f;    // pitch drop 0..1 (up to +1 octave at the hit)
        float body   = 0.6f;
        float fm     = 0.25f;
        float harm   = 0.3f;     // 0 harmonic .. 1 membrane-like
        float decay  = 0.6f;     // seconds, 0.08..3
        float damp   = 0.4f;
        float drive  = 0.15f;
        float level  = 0.8f;
    };

    void setSeed (uint32_t s) { noise = Dsp::Noise (s); }
    void setParams (const Params& p) { params = p; }

    void prepare (double sr)
    {
        sampleRate = sr;
        dc.setCutoff (25.0f, sr);
        reset();
    }

    void reset()
    {
        active = false;
        e1 = e2 = e3 = eN = 0.0f;
        quiet = 0;
        dc.reset(); bodyBp.reset(); outLp.reset(); hitHp.reset();
    }

    void trigger (float vel)
    {
        const auto& p = params;
        const float sr = static_cast<float> (sampleRate);
        const float v = std::clamp (vel, 0.0f, 1.0f);
        velAmp = Dsp::velocityGain (vel);
        bright = 0.6f + 0.4f * v;

        ph1 = ph2 = ph3 = 0.0f;
        pitchEnv = 1.0f;
        dropAmt = p.drop * (0.75f + 0.25f * v);
        cPitch = coeff (0.03f + 0.09f * (1.0f - p.drop * 0.5f));
        const float d = std::clamp (p.decay, 0.04f, 4.0f) * (1.0f - 0.3f * p.damp);
        r2 = 2.0f + (1.593f - 2.0f) * p.harm;
        r3 = 3.0f + (2.136f - 3.0f) * p.harm;
        c1 = Dsp::decayCoeff (d, sampleRate);
        c2 = Dsp::decayCoeff (d * std::pow (1.0f / r2, 0.4f + 1.6f * p.damp), sampleRate);
        c3 = Dsp::decayCoeff (d * std::pow (1.0f / r3, 0.4f + 1.6f * p.damp), sampleRate);
        e1 = e2 = e3 = 1.0f;
        eN = 1.0f;
        cN = coeff (0.004f);
        attack = 0.0f;
        attackStep = 1.0f / (0.0006f * sr);
        g1 = 0.7f + 0.3f * p.body;
        g2 = (0.45f - 0.25f * p.body) * (0.7f + 0.3f * bright);
        g3 = (0.3f - 0.18f * p.body) * bright;
        fmIdx = p.fm * 0.9f * (0.6f + 0.4f * v);
        bodyBp.setCoefficients (p.tuneHz * 1.5f, 1.4f, sampleRate);
        bodyAmt = p.body * 0.6f;
        outLp.setCoefficients (std::min (0.45f * sr, 1800.0f + 9000.0f * bright * (1.0f - 0.5f * p.damp)), 0.6f, sampleRate);
        hitHp.setCutoff (1500.0f, sampleRate);
        satGain = 1.0f + p.drive * 5.0f;
        satNorm = 1.0f / Dsp::asymSat (satGain * 0.75f, 0.1f) * 0.75f;
        fbState = 0.0f;
        quiet = 0;
        active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        const float sr = static_cast<float> (sampleRate);

        const float f = p.tuneHz * (1.0f + dropAmt * pitchEnv);
        pitchEnv *= cPitch;
        ph1 = wrap (ph1 + f / sr + fbState * 0.0008f);
        const float m1 = Dsp::fastSin (ph1) * e1;
        ph2 = wrap (ph2 + f * r2 / sr);
        ph3 = wrap (ph3 + f * r3 / sr);
        const float m2 = Dsp::fastSin (ph2 + m1 * fmIdx) * e2;
        const float m3 = Dsp::fastSin (ph3 + m1 * fmIdx * 0.7f + m2 * fmIdx * 0.3f) * e3;
        fbState = m2 + m3;
        e1 *= c1; e2 *= c2; e3 *= c3;

        if (attack < 1.0f) attack = std::min (1.0f, attack + attackStep);
        eN *= cN;
        const float hit = hitHp.highpass (noise.next()) * eN * 0.25f * bright;

        float y = m1 * g1 + m2 * g2 + m3 * g3;
        y += bodyBp.process (y).band * bodyAmt;
        y = (y + hit) * attack;
        y = Dsp::asymSat (y * satGain * 0.75f, 0.1f) * satNorm;
        y = outLp.process (y).low;
        y = dc.highpass (y) * p.level * velAmp;
        l = r = y;

        if (e1 < 2.0e-5f && std::abs (y) < 1.0e-5f) { if (++quiet > 512) active = false; }
        else quiet = 0;
    }

    bool isActive() const noexcept { return active; }

private:
    static float wrap (float x) noexcept { return x - std::floor (x); }
    float coeff (float tauSec) const { return std::exp (-1.0f / (std::max (tauSec, 1.0e-4f) * static_cast<float> (sampleRate))); }

    Params params;
    double sampleRate = 48000.0;
    Dsp::Noise noise;
    Dsp::OnePole dc, hitHp;
    Dsp::Svf bodyBp, outLp;
    float velAmp = 1.0f, bright = 1.0f;
    float ph1 = 0.0f, ph2 = 0.0f, ph3 = 0.0f, pitchEnv = 0.0f, dropAmt = 0.0f, cPitch = 0.0f;
    float r2 = 2.0f, r3 = 3.0f, e1 = 0.0f, e2 = 0.0f, e3 = 0.0f, c1 = 0.0f, c2 = 0.0f, c3 = 0.0f, eN = 0.0f, cN = 0.0f;
    float g1 = 1.0f, g2 = 0.0f, g3 = 0.0f, fmIdx = 0.0f, bodyAmt = 0.0f, satGain = 1.0f, satNorm = 1.0f;
    float attack = 0.0f, attackStep = 1.0f, fbState = 0.0f;
    int quiet = 0;
    bool active = false;
};
