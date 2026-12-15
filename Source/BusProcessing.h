// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "DspUtils.h"
#include <array>
#include <vector>

// Drum-bus processing, JUCE-free. Signal flow (see the processor):
//   voices (+ room return) -> TUBE (12AX7) -> TRANSIENT -> COMPRESSOR -> STEREO WIDTH -> level -> PROTECT
// Every stage is gentle by default; the raw voices are meant to sound finished on their own.
namespace DrumBus
{
    //==============================================================================
    // 2x oversampling with a 47-tap linear-phase half-band FIR (Kaiser window). Up + down together delay
    // the signal by exactly 23 samples at the base rate, so a dry path delayed by `latency` lines up
    // sample-for-sample (clean MIX and click-free bypass crossfades).
    class Oversampler2x
    {
    public:
        static constexpr int taps = 47;
        static constexpr int latency = (taps - 1) / 2;   // base-rate samples, for up + down

        Oversampler2x()
        {
            const double beta = 8.0;
            auto bessel0 = [] (double x) { double s = 1.0, t = 1.0; for (int k = 1; k < 30; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; } return s; };
            const int c = (taps - 1) / 2;
            double sum = 0.0;
            for (int i = 0; i < taps; ++i)
            {
                const int n = i - c;
                const double sinc = n == 0 ? 0.5 : std::sin (3.141592653589793 * 0.5 * n) / (3.141592653589793 * n);
                const double r = static_cast<double> (n) / c;
                const double w = bessel0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / bessel0 (beta);
                h[static_cast<size_t> (i)] = static_cast<float> (sinc * w);
                sum += sinc * w;
            }
            for (auto& v : h) v = static_cast<float> (v / sum);
            reset();
        }

        void reset() { up.fill (0.0f); down.fill (0.0f); upPos = downPos = 0; }

        // one base-rate sample in, two oversampled samples out
        void upsample (float x, float& a, float& b) noexcept
        {
            push (up, upPos, x * 2.0f);  a = conv (up, upPos);
            push (up, upPos, 0.0f);      b = conv (up, upPos);
        }

        // two oversampled samples in, one base-rate sample out
        float downsample (float a, float b) noexcept
        {
            push (down, downPos, a);
            push (down, downPos, b);
            return conv (down, downPos);
        }

    private:
        using Line = std::array<float, taps * 2>;   // doubled, so a window is always contiguous
        static void push (Line& l, int& pos, float v) noexcept
        {
            pos = (pos + 1) % taps;
            l[static_cast<size_t> (pos)] = l[static_cast<size_t> (pos + taps)] = v;
        }
        float conv (const Line& l, int pos) const noexcept
        {
            float s = 0.0f;
            const float* x = l.data() + pos + 1;   // oldest .. newest
            for (int i = 0; i < taps; ++i) s += h[static_cast<size_t> (taps - 1 - i)] * x[i];
            return s;
        }

        std::array<float, taps> h {};
        Line up {}, down {};
        int upPos = 0, downPos = 0;
    };

    // Fixed delay (dry path alignment, per-pad outputs).
    class Delay
    {
    public:
        void setLength (int n) { buf.assign (static_cast<size_t> (std::max (1, n)), 0.0f); pos = 0; }
        void reset() { std::fill (buf.begin(), buf.end(), 0.0f); pos = 0; }
        float process (float x) noexcept
        {
            const float y = buf[static_cast<size_t> (pos)];
            buf[static_cast<size_t> (pos)] = x;
            pos = (pos + 1) % static_cast<int> (buf.size());
            return y;
        }
    private:
        std::vector<float> buf = std::vector<float> (1, 0.0f);
        int pos = 0;
    };

    //==============================================================================
    // 12AX7 / ECC83 triode stage. The curve is not a generic tanh: it is the plate voltage of a common-
    // cathode 12AX7 (Koren's triode model: mu 100, ex 1.4, kG1 1060, kP 600, kVB 300) on a 100k load from a
    // 300 V supply, solved once on the load line for every grid voltage. Grid current softly clamps positive
    // grid swings. BIAS sets the operating point (-0.8 to -2.5 V): further from zero = earlier cutoff on one
    // side = more asymmetry and even harmonics. Signal-dependent bias shift ("sag") compresses and colours
    // sustained loud passages the way a real cathode does. The stage is normalised to unity small-signal gain,
    // so DRIVE changes the character, not the level. Runs at 2x to keep the harmonics clean.
    class Tube12AX7
    {
    public:
        struct Params { bool on = true; float drive = 0.25f; float bias = 0.4f; float mix = 1.0f; float outputDb = 0.0f; };

        Tube12AX7() { buildTable(); }

        void prepare (double sr)
        {
            sampleRate = sr;
            for (auto& c : ch) { c.os.reset(); c.dry.setLength (Oversampler2x::latency); c.dc.setCutoff (8.0f, sr); c.miller.setCutoff (17000.0f, sr * 2.0); }
            sagAtk = std::exp (-1.0f / (0.010f * static_cast<float> (sr)));
            sagRel = std::exp (-1.0f / (0.180f * static_cast<float> (sr)));
            fadeStep = 1.0f / (0.015f * static_cast<float> (sr));
            reset();
        }

        void reset()
        {
            for (auto& c : ch) { c.os.reset(); c.dry.reset(); c.dc.reset(); c.miller.reset(); }
            sag = 0.0f;
            wet = params.on ? 1.0f : 0.0f;
            glow = 0.0f;
        }

        void setParams (const Params& p) { params = p; }

        // Processes in place. Constant latency (Oversampler2x::latency) whether the tube is on or off.
        void process (float* l, float* r, int n) noexcept
        {
            const float swing = 0.12f + std::pow (std::clamp (params.drive, 0.0f, 1.0f), 1.5f) * 5.2f;
            const float vb = -(0.8f + 1.7f * std::clamp (params.bias, 0.0f, 1.0f));
            const float gain = smallSignalGain (vb);
            const float outGain = Dsp::dbToGain (params.outputDb);
            const float target = params.on ? 1.0f : 0.0f;
            float level = 0.0f;

            for (int i = 0; i < n; ++i)
            {
                const float in = std::max (std::abs (l[i]), r != nullptr ? std::abs (r[i]) : 0.0f);
                sag = in > sag ? in + (sag - in) * sagAtk : in + (sag - in) * sagRel;
                const float vbNow = vb - std::min (sag, 1.5f) * params.drive * 0.9f;   // cathode sag
                const float ref = plate (vbNow);
                const float norm = -1.0f / (gain * swing);

                if (wet < target) wet = std::min (target, wet + fadeStep);
                else if (wet > target) wet = std::max (target, wet - fadeStep);

                for (int c = 0; c < (r != nullptr ? 2 : 1); ++c)
                {
                    float* x = c == 0 ? l : r;
                    auto& s = ch[static_cast<size_t> (c)];
                    const float dry = s.dry.process (x[i]);
                    // always run the tube (even while bypassed) so switching it on fades in from a settled state
                    float a, b;
                    s.os.upsample (x[i], a, b);
                    a = s.miller.lowpass ((plate (vbNow + a * swing) - ref) * norm);
                    b = s.miller.lowpass ((plate (vbNow + b * swing) - ref) * norm);
                    const float t = s.dc.highpass (s.os.downsample (a, b)) * outGain;
                    const float processed = dry + (t - dry) * params.mix;
                    const float y = dry + (processed - dry) * wet;
                    x[i] = y;
                    level = std::max (level, std::abs (y));
                }
            }
            glow = std::max (level, glow * 0.9f);
        }

        float getGlow() const noexcept { return glow; }   // recent output peak, for the tube's display
        static constexpr int latency = Oversampler2x::latency;

        // Plate voltage of the stage at grid voltage vg (table lookup; exposed for tests).
        float plate (float vg) const noexcept
        {
            if (vg > 0.0f) vg = gridClamp * std::tanh (vg / gridClamp);   // grid current
            const float pos = (vg - vgMin) / (vgMax - vgMin) * static_cast<float> (tableSize - 1);
            const float p = std::clamp (pos, 0.0f, static_cast<float> (tableSize - 1) - 0.001f);
            const int i = static_cast<int> (p);
            const float f = p - static_cast<float> (i);
            return table[static_cast<size_t> (i)] + f * (table[static_cast<size_t> (i + 1)] - table[static_cast<size_t> (i)]);
        }

    private:
        static constexpr int tableSize = 4096;
        static constexpr float vgMin = -12.0f, vgMax = 1.0f, gridClamp = 0.45f;

        static double plateCurrent (double vg, double vp)
        {
            constexpr double mu = 100.0, ex = 1.4, kg1 = 1060.0, kp = 600.0, kvb = 300.0;
            const double e1 = (vp / kp) * std::log1p (std::exp (kp * (1.0 / mu + vg / std::sqrt (kvb + vp * vp))));
            return e1 > 0.0 ? std::pow (e1, ex) / kg1 : 0.0;
        }

        void buildTable()
        {
            constexpr double supply = 300.0, load = 100000.0;
            for (int i = 0; i < tableSize; ++i)
            {
                const double vg = vgMin + (vgMax - vgMin) * i / (tableSize - 1.0);
                double lo = 0.0, hi = supply;
                for (int it = 0; it < 60; ++it)   // load line: vp = B - R * Ip(vg, vp)
                {
                    const double mid = 0.5 * (lo + hi);
                    if (mid - (supply - load * plateCurrent (vg, mid)) > 0.0) hi = mid; else lo = mid;
                }
                table[static_cast<size_t> (i)] = static_cast<float> (0.5 * (lo + hi));
            }
        }

        float smallSignalGain (float vb) const noexcept   // dVp / dVg at the operating point (negative)
        {
            const float d = 0.01f;
            const float g = (plate (vb + d) - plate (vb - d)) / (2.0f * d);
            return std::abs (g) > 1.0e-3f ? g : -1.0f;
        }

        struct Channel { Oversampler2x os; Delay dry; Dsp::OnePole dc, miller; };
        std::array<Channel, 2> ch;
        std::array<float, tableSize> table {};
        Params params;
        double sampleRate = 48000.0;
        float sag = 0.0f, sagAtk = 0.0f, sagRel = 0.0f, wet = 1.0f, fadeStep = 0.001f, glow = 0.0f;
    };

    //==============================================================================
    // Transient shaper: a fast and a slow envelope of the (linked) input; their difference in dB says
    // "attack" (fast above slow) or "tail". ATTACK and SUSTAIN (-1..+1) push or pull each, up to +-12 dB.
    // Both at 0 = exact bypass.
    class TransientShaper
    {
    public:
        void prepare (double sr)
        {
            const float s = static_cast<float> (sr);
            fa = std::exp (-1.0f / (0.0005f * s)); fr = std::exp (-1.0f / (0.030f * s));
            sa = std::exp (-1.0f / (0.025f * s));  sr_ = std::exp (-1.0f / (0.250f * s));
            gs = std::exp (-1.0f / (0.001f * s));
            reset();
        }
        void reset() { fast = slow = 0.0f; gainDb = 0.0f; }

        void process (float* l, float* r, int n, float attackAmt, float sustainAmt) noexcept
        {
            if (attackAmt == 0.0f && sustainAmt == 0.0f && std::abs (gainDb) < 0.01f) { gainDb = 0.0f; return; }
            for (int i = 0; i < n; ++i)
            {
                const float in = std::max (std::abs (l[i]), r != nullptr ? std::abs (r[i]) : 0.0f);
                fast = in > fast ? in + (fast - in) * fa : in + (fast - in) * fr;
                slow = in > slow ? in + (slow - in) * sa : in + (slow - in) * sr_;
                float target = 0.0f;
                if (slow > 1.0e-4f)
                {
                    const float diff = Dsp::gainToDb (fast) - Dsp::gainToDb (slow);
                    target = attackAmt * std::clamp (diff, 0.0f, 15.0f) * 0.8f
                           + sustainAmt * std::clamp (-diff, 0.0f, 15.0f) * 0.8f;
                    target = std::clamp (target, -12.0f, 12.0f);
                }
                gainDb = target + (gainDb - target) * gs;
                const float g = Dsp::dbToGain (gainDb);
                l[i] *= g;
                if (r != nullptr) r[i] *= g;
            }
        }
    private:
        float fa = 0, fr = 0, sa = 0, sr_ = 0, gs = 0, fast = 0, slow = 0, gainDb = 0;
    };

    //==============================================================================
    // Bus compressor: linked stereo, feed-forward, soft 6 dB knee, side-chain high-passed at 90 Hz (so the
    // kick doesn't drag the whole bus down), automatic partial make-up, parallel MIX.
    class Compressor
    {
    public:
        struct Params { bool on = true; float thresholdDb = -12.0f; float ratio = 2.0f; float attackMs = 10.0f; float releaseMs = 140.0f; float mix = 1.0f; };

        void prepare (double sr) { sampleRate = sr; sc.setCoefficients (90.0f, 0.7f, sr); reset(); }
        void reset() { env = 0.0f; sc.reset(); grDb = 0.0f; }
        void setParams (const Params& p) { params = p; }
        float getGainReductionDb() const noexcept { return grDb; }

        void process (float* l, float* r, int n) noexcept
        {
            if (! params.on) { grDb = 0.0f; return; }
            const float s = static_cast<float> (sampleRate);
            const float atk = std::exp (-1.0f / (std::max (0.1f, params.attackMs) * 0.001f * s));
            const float rel = std::exp (-1.0f / (std::max (5.0f, params.releaseMs) * 0.001f * s));
            const float ratio = std::max (1.0f, params.ratio), knee = 6.0f, thr = params.thresholdDb;
            const float makeup = 0.4f * -thr * (1.0f - 1.0f / ratio);
            float maxGr = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                const float m = r != nullptr ? 0.5f * (l[i] + r[i]) : l[i];
                const float det = std::max (std::abs (sc.process (m).high), 1.0e-6f);
                const float x = Dsp::gainToDb (det);
                float over = x - thr, gr = 0.0f;
                if (over > knee * 0.5f)       gr = over * (1.0f - 1.0f / ratio);
                else if (over > -knee * 0.5f) { const float k = over + knee * 0.5f; gr = (1.0f - 1.0f / ratio) * k * k / (2.0f * knee); }
                env = gr > env ? gr + (env - gr) * atk : gr + (env - gr) * rel;
                maxGr = std::max (maxGr, env);
                const float g = Dsp::dbToGain (makeup - env);
                const float wetMix = params.mix;
                l[i] = l[i] * (1.0f - wetMix) + l[i] * g * wetMix;
                if (r != nullptr) r[i] = r[i] * (1.0f - wetMix) + r[i] * g * wetMix;
            }
            grDb = maxGr;
        }
    private:
        Params params;
        double sampleRate = 48000.0;
        Dsp::Svf sc;
        float env = 0.0f, grDb = 0.0f;
    };

    //==============================================================================
    // Room: short, dark ambience. 8-line feedback delay network (Householder matrix), three allpass
    // diffusers in front, a low-pass in every line (DAMP), input high-passed at 160 Hz so kicks and bass
    // never wash. SIZE sets the line lengths and the decay (about 0.25 - 1.8 s).
    class Room
    {
    public:
        void prepare (double sr)
        {
            sampleRate = sr;
            const float scale = static_cast<float> (sr) / 48000.0f;
            for (size_t i = 0; i < 8; ++i) lines[i].assign (static_cast<size_t> (2400 * scale) + 8, 0.0f);
            static constexpr int ap[3] = { 142, 107, 379 };
            for (size_t i = 0; i < 3; ++i) { apLen[i] = std::max (1, static_cast<int> (ap[i] * scale)); apBuf[i].assign (static_cast<size_t> (apLen[i]), 0.0f); }
            inHp.setCutoff (160.0f, sr);
            reset();
        }

        void reset()
        {
            for (auto& l : lines) std::fill (l.begin(), l.end(), 0.0f);
            for (auto& a : apBuf) std::fill (a.begin(), a.end(), 0.0f);
            pos = 0; apPos.fill (0); lp.fill (0.0f); inHp.reset(); outL.reset(); outR.reset();
        }

        void setParams (float size, float damp)
        {
            static constexpr float baseMs[8] = { 11.3f, 13.7f, 16.1f, 19.3f, 22.9f, 26.3f, 29.9f, 34.7f };
            const float s = 0.45f + 0.9f * std::clamp (size, 0.0f, 1.0f);
            const float rt = 0.25f + 1.55f * size;
            const float sr = static_cast<float> (sampleRate);
            for (size_t i = 0; i < 8; ++i)
            {
                len[i] = std::min (static_cast<int> (lines[i].size()) - 2, static_cast<int> (baseMs[i] * 0.001f * sr * s));
                gain[i] = std::pow (10.0f, -3.0f * static_cast<float> (len[i]) / (rt * sr));
            }
            const float cut = 9000.0f * std::pow (0.15f, std::clamp (damp, 0.0f, 1.0f));   // 9 kHz .. 1.35 kHz
            lpA = std::exp (-Dsp::twoPi * cut / sr);
            outL.setCutoff (std::min (7000.0f, cut * 1.4f), sampleRate);
            outR.setCutoff (std::min (7000.0f, cut * 1.4f), sampleRate);
        }

        // in: mono send; adds the wet stereo signal (times `level`) to l / r.
        void process (const float* in, float* l, float* r, int n, float level) noexcept
        {
            for (int i = 0; i < n; ++i)
            {
                float x = inHp.highpass (in[i]);
                for (size_t a = 0; a < 3; ++a)   // diffusion
                {
                    auto& b = apBuf[a];
                    const float d = b[static_cast<size_t> (apPos[a])];
                    const float v = x + 0.6f * d;
                    b[static_cast<size_t> (apPos[a])] = v;
                    x = d - 0.6f * v;
                    apPos[a] = (apPos[a] + 1) % apLen[a];
                }
                std::array<float, 8> o;
                float sum = 0.0f;
                const int size = static_cast<int> (lines[0].size());
                for (size_t k = 0; k < 8; ++k)
                {
                    const int rp = (pos - len[k] + size) % size;
                    float v = lines[k][static_cast<size_t> (rp)];
                    lp[k] = v + (lp[k] - v) * lpA;
                    o[k] = lp[k] * gain[k];
                    sum += o[k];
                }
                const float h = sum * 0.25f;   // Householder: o - 2/N * sum
                for (size_t k = 0; k < 8; ++k)
                    lines[k][static_cast<size_t> (pos)] = o[k] - h + x * 0.35f;
                pos = (pos + 1) % size;
                const float wl = outL.lowpass (o[0] - o[2] + o[4] - o[6]) * 0.6f;
                const float wr = outR.lowpass (o[1] - o[3] + o[5] - o[7]) * 0.6f;
                l[i] += wl * level;
                if (r != nullptr) r[i] += wr * level;
            }
        }
    private:
        double sampleRate = 48000.0;
        std::array<std::vector<float>, 8> lines;
        std::array<int, 8> len {};
        std::array<float, 8> gain {}, lp {};
        std::array<std::vector<float>, 3> apBuf;
        std::array<int, 3> apLen {}, apPos {};
        Dsp::OnePole inHp, outL, outR;
        float lpA = 0.5f;
        int pos = 0;
    };

    //==============================================================================
    // Stereo width with mono low end: side below MONO FREQ is removed (2-pole), side above is scaled by WIDTH.
    class Width
    {
    public:
        void prepare (double sr) { sampleRate = sr; reset(); }
        void reset() { a.reset(); b.reset(); }
        void process (float* l, float* r, int n, float width, float monoHz) noexcept
        {
            if (r == nullptr) return;
            a.setCutoff (monoHz, sampleRate); b.setCutoff (monoHz, sampleRate);
            for (int i = 0; i < n; ++i)
            {
                const float m = 0.5f * (l[i] + r[i]);
                float s = 0.5f * (l[i] - r[i]);
                s = (s - b.lowpass (a.lowpass (s))) * width;
                l[i] = m + s; r[i] = m - s;
            }
        }
    private:
        double sampleRate = 48000.0;
        Dsp::OnePole a, b;
    };
}
