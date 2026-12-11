// Effect tests: impulse/RT60, stability under extreme settings, tempo-sync accuracy, CPU.
#include "SynthEngine.h"
#include "Presets.h"
#include "fx/FxChain.h"
#include <cstdio>
#include <chrono>
#include <cmath>
#include <vector>
#include <string>
#include <functional>
#include <tuple>
#if defined(__SSE__)
#include <xmmintrin.h>
#endif
using namespace libella;

static const int SR = 48000;

struct Out { std::vector<float> L, R; double cpu; };
static Out run (SynthParams p, double seconds, std::function<void (int, float&, float&)> src, double bpm = 120.0)
{
    fx::FxChain fx; fx.prepare (SR);
    const int n = (int) (seconds * SR);
    Out o; o.L.assign ((size_t) n, 0.0f); o.R.assign ((size_t) n, 0.0f);
    for (int i = 0; i < n; ++i) src (i, o.L[(size_t) i], o.R[(size_t) i]);
    auto t0 = std::chrono::high_resolution_clock::now();
    for (int pos = 0; pos < n; pos += 256) fx.process (&o.L[(size_t) pos], &o.R[(size_t) pos], std::min (256, n - pos), p, bpm);
    o.cpu = std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count() / seconds;
    return o;
}
static SynthParams base() { SynthParams p; return p; }
static double rmsDb (const std::vector<float>& x, double t0, double t1)
{
    double s = 0; int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) s += x[(size_t) i] * x[(size_t) i];
    return 10 * std::log10 (s / std::max (1, b - a) + 1e-30);
}
static bool finite (const Out& o, double& peak)
{
    peak = 0; bool f = true;
    for (size_t i = 0; i < o.L.size(); ++i) { f &= std::isfinite (o.L[i]) && std::isfinite (o.R[i]); peak = std::max (peak, (double) std::max (std::fabs (o.L[i]), std::fabs (o.R[i]))); }
    return f;
}
// RT60 from the energy decay curve (Schroeder integration, T30 fit -5..-35 dB)
static double rt60 (const std::vector<float>& x)
{
    std::vector<double> e (x.size());
    double acc = 0;
    for (size_t i = x.size(); i-- > 0;) { acc += (double) x[i] * x[i]; e[i] = acc; }
    double t5 = -1, t35 = -1;
    for (size_t i = 0; i < e.size(); ++i)
    {
        const double db = 10 * std::log10 (e[i] / e[0] + 1e-30);
        if (t5 < 0 && db < -5) t5 = (double) i / SR;
        if (t35 < 0 && db < -35) { t35 = (double) i / SR; break; }
    }
    return t35 > 0 ? (t35 - t5) * 2.0 : -1;
}

int main()
{
#if defined(__SSE__)
    _mm_setcsr (_mm_getcsr() | 0x8040); // FTZ/DAZ, like ScopedNoDenormals in the plugin
#endif
    auto impulse = [] (int i, float& l, float& r) { l = r = (i == 100) ? 1.0f : 0.0f; };
    auto noiseBurst = [] (int i, float& l, float& r) { static Rng g; float v = i < SR / 2 ? 0.3f * g.bipolar() : 0.0f; l = r = v; };
    int problems = 0;

    std::printf ("== Vintage verb: RT60 vs DECAY knob (Hall, Now) ==\n");
    for (float d : { 2.0f, 5.0f, 8.0f })
    {
        SynthParams p = base(); p[VV_ON] = 1; p[VV_MIX] = 10; p[VV_DECAY] = d; p[VV_MODE] = 3; p[VV_BASSMULT] = 5; p[VV_DAMP] = 0; p[VV_HIGHCUT] = 10; p[VV_LOWCUT] = 0;
        auto o = run (p, 14.0, impulse);
        std::printf ("  decay %.0f -> target %.2f s, measured %.2f s\n", d, fx::expMap (d, 0.2f, 20.0f), rt60 (o.L));
    }

    std::printf ("\n== Stability at extreme settings (6 s noise burst + tail) ==\n");
    struct Case { const char* name; std::function<void (SynthParams&)> set; };
    std::vector<Case> cases = {
        { "saturation tape max", [] (SynthParams& p) { p[SAT_ON] = 1; p[SAT_DRIVE] = 10; p[SAT_MODE] = 0; } },
        { "saturation tube max", [] (SynthParams& p) { p[SAT_ON] = 1; p[SAT_DRIVE] = 10; p[SAT_MODE] = 1; } },
        { "saturation dist max", [] (SynthParams& p) { p[SAT_ON] = 1; p[SAT_DRIVE] = 10; p[SAT_MODE] = 2; } },
        { "tape echo runaway fb=10", [] (SynthParams& p) { p[TAPE_ON] = 1; p[TAPE_FB] = 10; p[TAPE_MIX] = 10; p[TAPE_HEADS] = 6; p[TAPE_AGE] = 10; p[TAPE_CHORUS] = 10; } },
        { "digital delay fb=10 pingpong diff", [] (SynthParams& p) { p[DLY_ON] = 1; p[DLY_FB] = 10; p[DLY_MIX] = 10; p[DLY_PINGPONG] = 1; p[DLY_DIFF] = 10; p[DLY_COLOR] = 10; p[DLY_DEPTH] = 10; } },
        { "vintage max decay all modes", [] (SynthParams& p) { p[VV_ON] = 1; p[VV_DECAY] = 10; p[VV_MIX] = 10; p[VV_BASSMULT] = 10; p[VV_SIZE] = 10; p[VV_MODDEPTH] = 10; p[VV_MODE] = 4; } },
        { "dirty hall max fb/drive/warp", [] (SynthParams& p) { p[DR_ON] = 1; p[DR_FB] = 10; p[DR_DRIVE] = 10; p[DR_WARP] = 10; p[DR_MIX] = 10; p[DR_MODDEPTH] = 10; } },
        { "dirty vibroverb max", [] (SynthParams& p) { p[DR_ON] = 1; p[DR_STYLE] = 1; p[DR_FB] = 10; p[DR_DRIVE] = 10; p[DR_MIX] = 10; p[DR_MODDEPTH] = 10; } },
        { "shimmer max decay+amount +12", [] (SynthParams& p) { p[SH_ON] = 1; p[SH_DECAY] = 10; p[SH_AMOUNT] = 10; p[SH_MIX] = 10; p[SH_PITCH] = 0; } },
        { "shimmer max -12 lowcut 0", [] (SynthParams& p) { p[SH_ON] = 1; p[SH_DECAY] = 10; p[SH_AMOUNT] = 10; p[SH_MIX] = 10; p[SH_PITCH] = 4; p[SH_LOWCUT] = 0; p[SH_HIGHCUT] = 10; } },
        { "everything on", [] (SynthParams& p) { p[SAT_ON] = 1; p[TAPE_ON] = 1; p[DLY_ON] = 1; p[VV_ON] = 1; p[DR_ON] = 1; p[SH_ON] = 1; } },
    };
    for (auto& c : cases)
    {
        SynthParams p = base(); c.set (p);
        auto o = run (p, 12.0, noiseBurst);
        double peak; const bool f = finite (o, peak);
        const double early = rmsDb (o.L, 1.0, 3.0), late = rmsDb (o.L, 10.0, 12.0);
        // the tape echo is *meant* to run away at max feedback (like the original); it must stay bounded
        const bool runawayOk = std::string (c.name).rfind ("tape echo", 0) == 0;
        if (runawayOk)
        {
            auto o2 = run (p, 40.0, noiseBurst); double pk2; finite (o2, pk2);
            std::printf ("  (tape runaway, 40 s: peak %.1f dB, last 2 s rms %.1f dB)\n", 20 * std::log10 (pk2 + 1e-12), rmsDb (o2.L, 38.0, 40.0));
            peak = std::max (peak, pk2);
        }
        const bool grows = ! runawayOk && late > early + 1.0;
        const bool bad = ! f || peak > 8.0 || grows;
        problems += bad;
        std::printf ("  %-36s peak %6.1f dB  rms 1-3s %6.1f  10-12s %6.1f  CPU %5.2f%%  %s\n", c.name, 20 * std::log10 (peak + 1e-12), early, late, o.cpu * 100,
                     ! f ? "NaN!" : grows ? "GROWS!" : peak > 8.0 ? "HUGE" : "ok");
    }

    std::printf ("\n== Tempo sync: digital delay 1/4 @ 120 BPM and 1/8D @ 97 BPM ==\n");
    for (auto [knob, bpm, beats] : { std::tuple<float, double, double> { 10.0f * 10 / 15, 120.0, 1.0 }, { 10.0f * 9 / 15, 97.0, 0.75 } })
    {
        SynthParams p = base(); p[DLY_ON] = 1; p[DLY_MIX] = 10; p[DLY_FB] = 0; p[DLY_SYNC] = 1; p[DLY_TIME] = knob; p[DLY_DEPTH] = 0; p[DLY_HIGHCUT] = 10; p[DLY_LOWCUT] = 0; p[DLY_COLOR] = 0;
        auto o = run (p, 2.0, impulse, bpm);
        size_t best = 0; for (size_t i = 200; i < o.L.size(); ++i) if (std::fabs (o.L[i]) > std::fabs (o.L[best])) best = i;
        const double ms = (double) (best - 100) * 1000.0 / SR, want = beats * 60000.0 / bpm;
        std::printf ("  %s @ %.0f BPM: echo at %.2f ms, expected %.2f ms (%+.2f ms)\n", fx::kDivisions[fx::divisionIndex (knob)].name, bpm, ms, want, ms - want);
    }
    std::printf ("\n%d problem(s)\n", problems);
    return problems;
}
