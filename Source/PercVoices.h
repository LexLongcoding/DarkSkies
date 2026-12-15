// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "DspUtils.h"
#include <array>

// The extra pads: percussion and percussive FX that fill the kit out to 16 voices (General MIDI roles in
// brackets). Each has TUNE, DECAY, LEVEL and two character controls (A, B).
//   RIM      (side stick, claves, wood block)  modal pair + click          A = CLICK   B = WOOD
//   CLAP     (hand clap)                        burst train + tail          A = SPREAD  B = GRIT
//   SHAKER   (tambourine, cabasa, maracas)      particle model              A = GRAIN   B = SHAPE
//   BELL     (cowbell, triangle)                3-operator FM bell          A = RATIO   B = INDEX
//   ZAP      (high Q, scratch)                  falling feedback-FM sweep   A = SWEEP   B = BITE
//   PHANTOM  (vibraslap, cuica, guiro, whistle) noise-excited comb ghost    A = SWELL   B = DRIFT
struct PercParams
{
    float tune = 500.0f, decay = 0.2f, level = 0.7f, a = 0.5f, b = 0.5f;
};

// Common plumbing: seed, params, sample rate, active flag, quiet detection.
class PercBase
{
public:
    using Params = PercParams;
    void setSeed (uint32_t s) { noise = Dsp::Noise (s); }
    void setParams (const Params& p) { params = p; }
    bool isActive() const noexcept { return active; }

protected:
    float coeff (float tauSec) const { return std::exp (-1.0f / (std::max (tauSec, 1.0e-4f) * static_cast<float> (sampleRate))); }
    float sr() const { return static_cast<float> (sampleRate); }
    void checkQuiet (float env, float y) noexcept
    {
        if (env < 2.0e-5f && std::abs (y) < 1.0e-5f) { if (++quiet > 512) active = false; }
        else quiet = 0;
    }
    static float wrap (float x) noexcept { return x - std::floor (x); }

    Params params;
    double sampleRate = 48000.0;
    Dsp::Noise noise;
    float velAmp = 1.0f, bright = 1.0f;
    int quiet = 0;
    bool active = false;
};

//==============================================================================
class RimVoice : public PercBase
{
public:
    void prepare (double s) { sampleRate = s; reset(); }
    void reset() { active = false; m1.reset(); m2.reset(); hp.reset(); env = 0.0f; }

    void trigger (float vel)
    {
        const auto& p = params;
        velAmp = Dsp::velocityGain (vel);
        bright = 0.6f + 0.4f * std::clamp (vel, 0.0f, 1.0f);
        const float q = 6.0f + 30.0f * p.b * std::min (1.0f, p.decay / 0.08f);
        m1.setCoefficients (p.tune, q, sampleRate);
        m2.setCoefficients (std::min (0.45f * sr(), p.tune * (2.71f - 0.6f * p.b)), q * 0.7f, sampleRate);
        hp.setCutoff (2500.0f, sampleRate);
        env = 1.0f; cEnv = Dsp::decayCoeff (p.decay, sampleRate);
        click = 1.0f; cClick = coeff (0.0007f);
        impulse = 1.0f;
        quiet = 0; active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        const float n = noise.next();
        const float exc = impulse * 6.0f + n * click * 0.6f;
        impulse = 0.0f;
        float y = m1.process (exc).band * (0.5f + 0.5f * p.b) + m2.process (exc).band * 0.45f;
        y *= env;
        y += hp.highpass (n) * click * p.a * 1.2f * bright;
        env *= cEnv; click *= cClick;
        y = std::tanh (y * 1.3f) * p.level * velAmp;
        l = r = y;
        checkQuiet (env, y);
    }

private:
    Dsp::Svf m1, m2;
    Dsp::OnePole hp;
    float env = 0.0f, cEnv = 0.0f, click = 0.0f, cClick = 0.0f, impulse = 0.0f;
};

//==============================================================================
class ClapVoice : public PercBase
{
public:
    void prepare (double s) { sampleRate = s; reset(); }
    void reset() { active = false; bp.reset(); hp.reset(); env = tail = 0.0f; }

    void trigger (float vel)
    {
        const auto& p = params;
        velAmp = Dsp::velocityGain (vel);
        bright = 0.7f + 0.3f * std::clamp (vel, 0.0f, 1.0f);
        bp.setCoefficients (p.tune * bright, 1.1f + 2.0f * p.b, sampleRate);
        hp.setCutoff (380.0f, sampleRate);
        spacing = static_cast<int> ((0.004f + 0.014f * p.a) * sr());
        bursts = 3 + static_cast<int> (p.a * 2.0f + 0.5f);
        burstLeft = bursts; t = 0;
        env = 1.0f; cBurst = coeff (0.0045f);
        tail = 0.0f; cTail = Dsp::decayCoeff (p.decay, sampleRate);
        quiet = 0; active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        if (burstLeft > 0 && t % std::max (1, spacing) == 0)
        {
            env = burstLeft == 1 ? 1.0f : 0.85f;
            if (--burstLeft == 0) tail = 0.75f;
        }
        ++t;
        env *= cBurst; tail *= cTail;
        float n = noise.next();
        if (p.b > 0.0f) n = std::tanh (n * (1.0f + 4.0f * p.b));   // grit: denser, harder grain
        float y = bp.process (hp.highpass (n)).band * (env + tail) * 2.4f;
        y = std::tanh (y) * p.level * velAmp;
        l = r = y;
        checkQuiet (burstLeft > 0 ? 1.0f : env + tail, y);
    }

private:
    Dsp::Svf bp;
    Dsp::OnePole hp;
    float env = 0.0f, tail = 0.0f, cBurst = 0.0f, cTail = 0.0f;
    int spacing = 400, bursts = 4, burstLeft = 0, t = 0;
};

//==============================================================================
class ShakerVoice : public PercBase
{
public:
    void prepare (double s) { sampleRate = s; reset(); }
    void reset() { active = false; r1.reset(); r2.reset(); env = 0.0f; }

    void trigger (float vel)
    {
        const auto& p = params;
        velAmp = Dsp::velocityGain (vel);
        bright = 0.75f + 0.25f * std::clamp (vel, 0.0f, 1.0f);
        r1.setCoefficients (std::min (0.45f * sr(), p.tune * bright), 5.0f, sampleRate);
        r2.setCoefficients (std::min (0.45f * sr(), p.tune * 1.43f * bright), 4.0f, sampleRate);
        // SHAPE: 0 = sharp hit, 1 = swung "shh-k" with a slow rise
        attackStep = 1.0f / ((0.001f + 0.06f * p.b) * sr());
        rise = 0.0f;
        env = 1.0f; cEnv = Dsp::decayCoeff (p.decay, sampleRate);
        density = 0.02f + 0.4f * p.a;   // chance per sample of a particle (scaled by the envelope)
        quiet = 0; active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        if (rise < 1.0f) rise = std::min (1.0f, rise + attackStep);
        else env *= cEnv;
        const float e = rise * env;
        const float u = 0.5f * (noise.next() + 1.0f);
        const float particle = u < density * e ? noise.next() * 4.0f : 0.0f;
        const float fine = noise.next() * 0.25f * e;
        float y = (r1.process (particle + fine).band + r2.process (particle * 0.7f + fine).band * 0.8f) * e;
        y = std::tanh (y * 1.5f) * p.level * velAmp;
        l = r = y;
        checkQuiet (e + (rise < 1.0f ? 1.0f : 0.0f), y);
    }

private:
    Dsp::Svf r1, r2;
    float env = 0.0f, cEnv = 0.0f, rise = 0.0f, attackStep = 1.0f, density = 0.1f;
};

//==============================================================================
class BellVoice : public PercBase
{
public:
    void prepare (double s) { sampleRate = s; reset(); }
    void reset() { active = false; env = mEnv = 0.0f; hp.reset(); }

    void trigger (float vel)
    {
        const auto& p = params;
        velAmp = Dsp::velocityGain (vel);
        bright = 0.6f + 0.4f * std::clamp (vel, 0.0f, 1.0f);
        ph1 = ph2 = phM = 0.0f;
        env = 1.0f; cEnv = Dsp::decayCoeff (p.decay, sampleRate);
        mEnv = 1.0f; cM = Dsp::decayCoeff (p.decay * 0.35f, sampleRate);
        hp.setCutoff (p.tune * 0.6f, sampleRate);
        quiet = 0; active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        const float f = p.tune;
        phM = wrap (phM + f * p.a / sr());
        const float m = Dsp::fastSin (phM) * mEnv * p.b * 1.6f * bright;
        ph1 = wrap (ph1 + f / sr());
        ph2 = wrap (ph2 + f * 1.4815f / sr());   // cowbell-style second partial (540:800)
        float y = Dsp::fastSin (ph1 + m) * 0.6f + Dsp::fastSin (ph2 + m * 0.6f) * 0.4f;
        y = hp.highpass (y) * env;
        env *= cEnv; mEnv *= cM;
        y = std::tanh (y * 1.2f) * p.level * velAmp;
        l = r = y;
        checkQuiet (env, y);
    }

private:
    Dsp::OnePole hp;
    float ph1 = 0.0f, ph2 = 0.0f, phM = 0.0f, env = 0.0f, cEnv = 0.0f, mEnv = 0.0f, cM = 0.0f;
};

//==============================================================================
class ZapVoice : public PercBase
{
public:
    void prepare (double s) { sampleRate = s; reset(); dc.setCutoff (30.0f, s); }
    void reset() { active = false; env = 0.0f; dc.reset(); }

    void trigger (float vel)
    {
        const auto& p = params;
        velAmp = Dsp::velocityGain (vel);
        ph = 0.0f; last = 0.0f;
        pitch = 1.0f;
        cPitch = coeff (0.004f + 0.08f * (1.0f - p.a));
        env = 1.0f; cEnv = Dsp::decayCoeff (p.decay, sampleRate);
        quiet = 0; active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        const float endRatio = std::pow (2.0f, -p.a * 6.0f);
        const float f = p.tune * (endRatio + (1.0f - endRatio) * pitch);
        pitch *= cPitch;
        ph = wrap (ph + std::min (f, 0.45f * sr()) / sr());
        const float y0 = Dsp::fastSin (ph + last * p.b * 0.35f);   // feedback FM: sine -> saw-ish bite
        last = y0;
        float y = dc.highpass (y0) * env;
        env *= cEnv;
        y = y * p.level * velAmp * 0.8f;
        l = r = y;
        checkQuiet (env, y);
    }

private:
    Dsp::OnePole dc;
    float ph = 0.0f, last = 0.0f, pitch = 0.0f, cPitch = 0.0f, env = 0.0f, cEnv = 0.0f;
};

//==============================================================================
class PhantomVoice : public PercBase
{
public:
    void prepare (double s)
    {
        sampleRate = s;
        reset();
        sideHp.setCutoff (300.0f, s);
    }

    void reset()
    {
        active = false; env = 0.0f;
        bufL.fill (0.0f); bufR.fill (0.0f); pos = 0;
        lpL.reset(); lpR.reset(); sideHp.reset(); exHp.reset();
    }

    void trigger (float vel)
    {
        const auto& p = params;
        velAmp = Dsp::velocityGain (vel);
        // SWELL: 0 = a struck ghost, 1 = a reversed swell that rises over most of DECAY, then cuts
        swellLen = std::max (1.0f, p.a * p.decay * 0.8f * sr());
        rise = 0.0f;
        env = 1.0f; cEnv = Dsp::decayCoeff (p.decay * (1.0f - 0.7f * p.a) + 0.02f, sampleRate);
        lpL.setCutoff (2200.0f, sampleRate); lpR.setCutoff (2200.0f, sampleRate);
        exHp.setCutoff (300.0f, sampleRate);
        lfo = 0.0f;
        quiet = 0; active = true;
    }

    void process (float& l, float& r) noexcept
    {
        if (! active) { l = r = 0.0f; return; }
        const auto& p = params;
        float e;
        if (rise < swellLen) { rise += 1.0f; const float x = rise / swellLen; e = x * x * x; }
        else { e = env; env *= cEnv; }

        lfo = wrap (lfo + (0.15f + 1.2f * p.b) / sr());
        const float drift = Dsp::fastSin (lfo) * p.b * 0.03f;
        const float hzL = p.tune * (1.0f + drift), hzR = p.tune * (1.0f - drift) * 1.012f;
        const float ex = exHp.highpass (noise.next()) * e * 0.18f;

        const float yl = readFrac (bufL, sr() / hzL);
        const float yr = readFrac (bufR, sr() / hzR);
        const float fb = 0.93f;
        bufL[pos] = ex + lpL.lowpass (yl) * fb;
        bufR[pos] = ex + lpR.lowpass (yr) * fb;
        pos = (pos + 1) & mask;

        const float mid = 0.5f * (yl + yr), side = sideHp.highpass (0.5f * (yl - yr));
        const float g = p.level * velAmp * 1.4f;
        l = std::tanh ((mid + side) * g);
        r = std::tanh ((mid - side) * g);
        checkQuiet (rise < swellLen ? 1.0f : env, l + r);
    }

private:
    float readFrac (const std::array<float, 8192>& b, float delay) const noexcept
    {
        delay = std::clamp (delay, 2.0f, 8000.0f);
        const float rp = static_cast<float> (pos) - delay + 8192.0f;
        const int i = static_cast<int> (rp);
        const float f = rp - static_cast<float> (i);
        const float a = b[static_cast<size_t> (i & mask)], c = b[static_cast<size_t> ((i + 1) & mask)];
        return a + f * (c - a);
    }

    static constexpr int mask = 8191;
    std::array<float, 8192> bufL {}, bufR {};
    int pos = 0;
    Dsp::OnePole lpL, lpR, sideHp, exHp;
    float env = 0.0f, cEnv = 0.0f, rise = 0.0f, swellLen = 1.0f, lfo = 0.0f;
};
