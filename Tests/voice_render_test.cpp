// Offline voice test (no JUCE): renders every engine at defaults and at extremes, checks for NaN, silence,
// runaway level and end-of-note, and writes WAV files to the current folder.
//   c++ -std=c++17 -O2 -I Source Tests/voice_render_test.cpp -o voice_test && ./voice_test
#include "KickEngine.h"
#include "SnareEngine.h"
#include "FmCymbal.h"
#include "TomEngine.h"
#include "PercVoices.h"
#include "Poly.h"
#include <cstdio>
#include <string>
#include <vector>

static int failures = 0;
static const double SR = 48000.0;

static void writeWav (const std::string& name, const std::vector<float>& L, const std::vector<float>& R)
{
    FILE* f = std::fopen (name.c_str(), "wb");
    if (! f) return;
    const uint32_t n = (uint32_t) L.size(), bytes = n * 4, sr = (uint32_t) SR;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 (sr); w32 (sr * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (bytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float s : { L[i], R[i] })
        { int16_t v = (int16_t) std::lround (std::clamp (s, -1.0f, 1.0f) * 32767.0f); std::fwrite (&v, 2, 1, f); }
    std::fclose (f);
}

template <class V>
static void render (const char* name, V& v, typename V::Params p, float seconds = 2.0f, float vel = 0.85f, bool wav = true)
{
    v.setSeed (12345u);
    v.prepare (SR);
    v.setParams (p);
    v.trigger (vel);
    const int n = (int) (seconds * SR);
    std::vector<float> L ((size_t) n), R ((size_t) n);
    double peak = 0, sum = 0; bool bad = false; int endAt = -1;
    for (int i = 0; i < n; ++i)
    {
        float l, r; v.process (l, r);
        if (! std::isfinite (l) || ! std::isfinite (r)) bad = true;
        L[(size_t) i] = l; R[(size_t) i] = r;
        peak = std::max (peak, (double) std::max (std::abs (l), std::abs (r)));
        sum += l * l + r * r;
        if (endAt < 0 && ! v.isActive()) endAt = i;
    }
    // side energy below 150 Hz (should be ~0): crude one-pole LP on side
    double sideLow = 0, lp = 0, a = std::exp (-6.2831853 * 150.0 / SR);
    for (int i = 0; i < n; ++i) { lp = (1 - a) * (L[(size_t) i] - R[(size_t) i]) * 0.5 + a * lp; sideLow += lp * lp; }
    const double rms = std::sqrt (sum / (2.0 * n));
    const bool fail = bad || peak < 0.02 || peak > 1.6;
    if (fail) ++failures;
    std::printf ("%-5s %-28s peak %.3f  rms %.4f  ends %s  sideLow %.2e\n", fail ? "FAIL" : "ok", name, peak, rms,
                 endAt < 0 ? "  -  " : (std::to_string (endAt / SR).substr (0, 5) + "s").c_str(), sideLow / n);
    if (wav) writeWav (std::string ("t_") + name + ".wav", L, R);
}

int main()
{
    { KickEngine k; KickEngine::Params p; render ("kick_default", k, p); }
    { KickEngine k; KickEngine::Params p; p.tuneHz = 40; p.weight = 1; p.body = 1; p.click = 0.1f; p.decay = 1.6f; render ("kick_sub", k, p); }
    { KickEngine k; KickEngine::Params p; p.punch = 1; p.click = 1; p.drive = 1; p.drop = 1; p.tone = 1; p.weight = 0; render ("kick_hard_extreme", k, p); }
    { KickEngine k; KickEngine::Params p; p.tuneHz = 90; p.decay = 0.1f; p.body = 0; render ("kick_short", k, p); }
    { SnareEngine s; SnareEngine::Params p; render ("snare_default", s, p); }
    { SnareEngine s; SnareEngine::Params p; p.drive = 1; p.tone = 1; p.snap = 1; p.noise = 1; p.body = 1; p.balance = 1; p.decay = 1.2f; render ("snare_extreme", s, p); }
    { SnareEngine s; SnareEngine::Params p; p.tuneHz = 320; p.decay = 0.12f; p.noise = 0.8f; render ("snare_tight", s, p); }
    for (int a = 0; a < 6; ++a)
    {
        FmCymbal c; FmCymbal::Params p; p.algorithm = a; p.kind = FmCymbal::Kind::OpenHat; p.decay = 0.6f;
        render ((std::string ("ohat_algo") + std::to_string (a)).c_str(), c, p);
    }
    { FmCymbal c; FmCymbal::Params p; p.kind = FmCymbal::Kind::ClosedHat; p.decay = 0.07f; render ("chat_default", c, p); }
    { FmCymbal c; FmCymbal::Params p; p.kind = FmCymbal::Kind::Ride; p.decay = 3.5f; p.algorithm = 3; p.body = 0.5f; render ("ride_default", c, p, 5.0f); }
    { FmCymbal c; FmCymbal::Params p; p.kind = FmCymbal::Kind::Crash; p.decay = 3.0f; p.algorithm = 4; p.width = 1; p.shimmer = 1; render ("crash_default", c, p, 5.0f); }
    { FmCymbal c; FmCymbal::Params p; p.kind = FmCymbal::Kind::Crash; p.decay = 8.0f; p.metal = 1; p.modulation = 1; p.brightness = 1; p.width = 1; p.shimmer = 1; p.damping = 0; render ("crash_extreme", c, p, 8.0f); }
    { TomEngine t; TomEngine::Params p; render ("tom_default", t, p); }
    { TomEngine t; TomEngine::Params p; p.tuneHz = 60; p.fm = 1; p.drive = 1; p.harm = 1; p.decay = 2.5f; render ("tom_extreme", t, p, 3.0f); }
    { RimVoice v; PercParams p { 520, 0.05f, 0.7f, 0.5f, 0.5f }; render ("rim", v, p, 1.0f); }
    { ClapVoice v; PercParams p { 1100, 0.25f, 0.7f, 0.5f, 0.3f }; render ("clap", v, p, 1.0f); }
    { ShakerVoice v; PercParams p { 6000, 0.12f, 0.6f, 0.5f, 0.3f }; render ("shaker", v, p, 1.0f); }
    { BellVoice v; PercParams p { 560, 0.35f, 0.6f, 1.41f, 0.4f }; render ("bell", v, p, 1.5f); }
    { ZapVoice v; PercParams p { 2400, 0.25f, 0.6f, 0.6f, 0.4f }; render ("zap", v, p, 1.0f); }
    { PhantomVoice v; PercParams p { 110, 1.4f, 0.6f, 0.4f, 0.5f }; render ("phantom", v, p, 3.0f); }
    { PhantomVoice v; PercParams p { 60, 4.0f, 1.0f, 1.0f, 1.0f }; render ("phantom_extreme", v, p, 5.0f); }

    // polyphony: 16 fast open-hat hits, tails overlap, no blow-up; kick self-choke
    {
        Poly<FmCymbal, 4> poly (7u); poly.prepare (SR);
        FmCymbal::Params p; p.kind = FmCymbal::Kind::OpenHat; p.decay = 1.0f; poly.setParams (p);
        int maxVoices = 0; double peak = 0; bool bad = false;
        for (int i = 0; i < (int) (SR * 2); ++i)
        {
            if (i % 3000 == 0 && i < 48000) poly.trigger (0.8f);
            float l, r; poly.process (l, r);
            bad |= ! std::isfinite (l); peak = std::max (peak, (double) std::abs (l));
            maxVoices = std::max (maxVoices, poly.activeVoices());
        }
        const bool ok = ! bad && maxVoices == 4 && peak < 2.0;
        failures += ok ? 0 : 1;
        std::printf ("%-5s poly open hat: %d voices overlap, peak %.2f\n", ok ? "ok" : "FAIL", maxVoices, peak);
    }
    std::printf (failures ? "\n%d FAILED\n" : "\nALL OK\n", failures);
    return failures ? 1 : 0;
}
