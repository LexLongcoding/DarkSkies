// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "DspUtils.h"

// KICK - hybrid oscillator + transient synthesis. Three components, all synthesized (no fixed EQ bands):
//   BODY   the sine fundamental (40-80 Hz region): a two-stage exponential pitch drop settles on TUNE; the
//          amplitude envelope holds, then decays. BODY sets how round and sustained that curve is.
//   PUNCH  a secondary harmonic oscillator (2x the swept fundamental, so 80-180 Hz) with its own short
//          envelope, plus transient-driven saturation of the body: impact and harmonic density.
//   CLICK  an independently shaped attack (1-5 kHz): a few cycles of a high sine and a band-passed noise
//          tick, centred by TONE.
// WEIGHT is the macro: it raises the fundamental and a phase-locked sub-octave (only when the octave below
// is still above ~28 Hz, so no useless infrasonic energy), lengthens the body, adds the low harmonics that
// let a kick translate on small speakers, and pulls the click back - one knob instead of four layers.
// Saturation sits AFTER the amplitude envelope: the head of the kick is dense, the tail stays a clean,
// controlled sine (no smeared, distorted sub).
class KickEngine
{
public:
    struct Params
    {
        float tuneHz = 46.0f;   // 30..90
        float weight = 0.5f;    // macro 0..1
        float body   = 0.6f;    // 0..1
        float punch  = 0.5f;    // 0..1
        float click  = 0.3f;    // 0..1
        float drop   = 0.45f;   // pitch drop amount 0..1 (start up to 16x tune)
        float decay  = 0.6f;    // seconds to -60 dB, 0.1..3
        float drive  = 0.2f;    // 0..1
        float tone   = 0.5f;    // 0..1 dark..bright
        float level  = 0.85f;
    };

    void setSeed (uint32_t s) { noise = Dsp::Noise (s); }
    void setParams (const Params& p) { params = p; }

    void prepare (double sr)
    {
        sampleRate = sr;
        dc.setCutoff (14.0f, sr);
        reset();
    }

    void reset()
    {
        active = false;
        phase = 0.0;
        env = punchEnv = clickEnv = noiseEnv = 0.0f;
        pFast = pSlow = 0.0f;
        holdLeft = 0;
        quiet = 0;
        dc.reset();
        toneLp.reset();
        clickBp.reset();
    }

    void trigger (float vel)
    {
        const auto& p = params;
        const float sr = static_cast<float> (sampleRate);
        velAmp = Dsp::velocityGain (vel);
        velBright = 0.55f + 0.45f * std::clamp (vel, 0.0f, 1.0f);

        phase = 0.0;
        pFast = pSlow = 1.0f;
        dropMult = 1.0f + std::clamp (p.drop, 0.0f, 1.0f) * 15.0f * (0.8f + 0.2f * velBright);
        cFast = coeff (0.0025f);
        cSlow = coeff (0.010f + 0.045f * (1.0f - 0.55f * p.punch));

        // amplitude: hold, then a blend of a quick drop (low BODY) and the main decay
        holdLeft = static_cast<int> ((0.003f + 0.045f * p.body + 0.02f * p.weight) * sr);
        const float decaySec = std::clamp (p.decay, 0.05f, 4.0f) * (0.8f + 0.45f * p.weight);
        cDecay = Dsp::decayCoeff (decaySec, sampleRate);
        cDrop  = coeff (0.022f + 0.02f * p.body);
        sustainMix = 0.3f + 0.7f * p.body;
        env = 1.0f; dropEnv = 1.0f;
        attack = 0.0f;
        attackStep = 1.0f / (0.0004f * sr);   // 0.4 ms: no digital edge, the CLICK supplies the edge

        punchEnv = 1.0f;
        cPunch = coeff (0.035f + 0.035f * p.weight);
        clickEnv = 1.0f;
        clickPhase = 0.0f;
        cClick = coeff (0.0011f);
        noiseEnv = 1.0f;
        cNoise = coeff (0.0024f);

        clickHz = 1300.0f + 3200.0f * p.tone;
        clickBp.setCoefficients (clickHz * 1.25f, 0.9f, sampleRate);
        clickBp.reset();
        toneLp.setCoefficients (220.0f * std::pow (2.0f, p.tone * 5.6f) * velBright, 0.62f, sampleRate);

        // the sub-octave only where it is still audible (octave below >= ~28 Hz)
        subAmt = p.weight * std::clamp ((p.tuneHz - 52.0f) / 16.0f, 0.0f, 1.0f) * 0.38f;
        fundAmt = 0.82f + 0.18f * p.weight;
        harmAmt = p.punch * 0.5f + p.weight * 0.08f;
        clickAmt = p.click * (1.0f - 0.4f * p.weight) * velBright;
        satGain = 1.0f + p.drive * 5.5f + p.weight * 0.7f;
        satNorm = 1.0f / Dsp::asymSat (satGain, 0.12f);
        quiet = 0;
        active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        const float sr = static_cast<float> (sampleRate);

        // pitch: fast stage (the snap of the sweep) + slow stage (the audible "drop")
        const float ratio = 1.0f + (dropMult - 1.0f) * (0.35f * pFast + 0.65f * pSlow);
        pFast *= cFast; pSlow *= cSlow;
        const float f = p.tuneHz * ratio;
        phase += static_cast<double> (f / sr);
        if (phase >= 2.0) phase -= 2.0;                       // 2 cycles: the sub-octave stays phase-locked
        const float ph = static_cast<float> (phase);

        const float fund = Dsp::fastSin (ph);
        const float sub  = Dsp::fastSin (ph * 0.5f);
        const float harm = Dsp::fastSin (ph * 2.0f + 0.08f); // secondary harmonic oscillator

        // amplitude envelope
        if (attack < 1.0f) attack = std::min (1.0f, attack + attackStep);
        if (holdLeft > 0) --holdLeft;
        else { env *= cDecay; dropEnv *= cDrop; }
        const float amp = attack * env * (sustainMix + (1.0f - sustainMix) * dropEnv);

        // body + punch, saturated after the envelope: dense head, clean tail
        punchEnv *= cPunch;
        const float transientDrive = 1.0f + p.punch * 1.6f * punchEnv;
        float bodySig = (fund * fundAmt + sub * subAmt) * amp;
        bodySig = Dsp::asymSat (bodySig * satGain * transientDrive, 0.12f) * satNorm / transientDrive;
        const float punchSig = harm * harmAmt * punchEnv * attack;
        float low = toneLp.process (bodySig + punchSig).low;

        // click: high sine cycles + band-passed noise tick
        clickEnv *= cClick; noiseEnv *= cNoise;
        clickPhase += clickHz / sr;
        if (clickPhase >= 1.0f) clickPhase -= 1.0f;
        const float tick = Dsp::fastSin (clickPhase) * clickEnv * 0.55f
                         + clickBp.process (noise.next()).band * noiseEnv * 1.6f;
        float y = low + tick * clickAmt;

        y = dc.highpass (y) * p.level * velAmp;
        l = r = y;

        if (env < 2.0e-5f && std::abs (y) < 1.0e-5f) { if (++quiet > 512) active = false; }
        else quiet = 0;
    }

    bool isActive() const noexcept { return active; }

private:
    float coeff (float tauSec) const { return std::exp (-1.0f / (std::max (tauSec, 1.0e-4f) * static_cast<float> (sampleRate))); }

    Params params;
    double sampleRate = 48000.0, phase = 0.0;
    Dsp::Noise noise;
    Dsp::OnePole dc;
    Dsp::Svf toneLp, clickBp;
    float velAmp = 1.0f, velBright = 1.0f;
    float pFast = 0.0f, pSlow = 0.0f, cFast = 0.0f, cSlow = 0.0f, dropMult = 1.0f;
    float env = 0.0f, dropEnv = 0.0f, cDecay = 0.0f, cDrop = 0.0f, sustainMix = 1.0f, attack = 0.0f, attackStep = 1.0f;
    float punchEnv = 0.0f, cPunch = 0.0f, clickEnv = 0.0f, cClick = 0.0f, noiseEnv = 0.0f, cNoise = 0.0f;
    float clickHz = 2000.0f, clickPhase = 0.0f;
    float subAmt = 0.0f, fundAmt = 1.0f, harmAmt = 0.0f, clickAmt = 0.0f, satGain = 1.0f, satNorm = 1.0f;
    int holdLeft = 0, quiet = 0;
    bool active = false;
};
