// Offline test harness for the LIBELLA engine (no JUCE needed).
// Renders demo WAVs and prints sanity checks + CPU usage.
//   g++ -O2 -std=c++17 -I../Source/dsp render.cpp ../Source/dsp/SynthEngine.cpp -o render
#include "SynthEngine.h"
#include "Presets.h"
#include "fx/FxChain.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <chrono>
#include <functional>
#include <filesystem>
#include <cmath>
#if defined(__SSE__)
#include <xmmintrin.h>
#endif

using namespace libella;

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    const uint32_t n = (uint32_t) L.size();
    const uint32_t dataBytes = n * 2 * 3;
    auto u32 = [f] (uint32_t x) { std::fwrite (&x, 4, 1, f); };
    auto u16 = [f] (uint16_t x) { std::fwrite (&x, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + dataBytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 ((uint32_t) sr); u32 ((uint32_t) sr * 6); u16 (6); u16 (24);
    std::fwrite ("data", 1, 4, f); u32 (dataBytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float s : { L[i], R[i] })
        {
            int32_t v = (int32_t) std::lrint (std::fmax (-1.0, std::fmin (1.0, (double) s)) * 8388607.0);
            uint8_t b[3] = { (uint8_t) (v & 255), (uint8_t) ((v >> 8) & 255), (uint8_t) ((v >> 16) & 255) };
            std::fwrite (b, 1, 3, f);
        }
    std::fclose (f);
}

// --- listening aid only: small Schroeder/Freeverb-style room (the real reverbs come in step 3)
static void testRoom (std::vector<float>& L, std::vector<float>& R, int sr, float mix)
{
    struct Comb { std::vector<float> b; size_t i = 0; float fb, damp, s = 0;
        float p (float x) { float y = b[i]; s = y * (1 - damp) + s * damp; b[i] = x + s * fb; if (++i >= b.size()) i = 0; return y; } };
    struct Ap { std::vector<float> b; size_t i = 0;
        float p (float x) { float y = b[i]; b[i] = x + y * 0.5f; if (++i >= b.size()) i = 0; return y - x; } };
    const int cl[] = { 1116, 1188, 1277, 1356, 1422, 1491 }, al[] = { 556, 441, 341 };
    for (int ch = 0; ch < 2; ++ch)
    {
        auto& X = ch ? R : L;
        std::vector<Comb> c; std::vector<Ap> a;
        for (int k : cl) c.push_back ({ std::vector<float> ((size_t) ((k + ch * 23) * sr / 44100), 0.0f), 0, 0.78f, 0.45f });
        for (int k : al) a.push_back ({ std::vector<float> ((size_t) ((k + ch * 23) * sr / 44100), 0.0f) });
        for (auto& x : X)
        {
            float in = x * 0.1f, y = 0;
            for (auto& cc : c) y += cc.p (in);
            for (auto& aa : a) y = aa.p (y);
            x = x * (1 - mix * 0.5f) + y * mix;
        }
    }
}

struct Event { double time; int type; int note; float val; }; // type 0 on, 1 off, 2 wheel, 3 bend, 4 pedal

struct Result { double peak; bool finite; double cpuRatio; };

static Result renderScene (const std::string& name, const SynthParams& p, std::vector<Event> ev, double seconds,
                           int sr = 48000, std::function<void (SynthParams&, double)> automate = nullptr, float room = 0.0f)
{
    SynthEngine e;
    e.setParams (p);
    e.prepare (sr, 512);
    fx::FxChain fxc;
    fxc.prepare (sr);
    const int total = (int) (seconds * sr);
    std::vector<float> L ((size_t) total), R ((size_t) total);
    std::sort (ev.begin(), ev.end(), [] (auto& a, auto& b) { return a.time < b.time; });
    size_t ei = 0;
    const int block = 256;
    SynthParams cp = p;
    auto t0 = std::chrono::high_resolution_clock::now();
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        if (automate) { automate (cp, (double) pos / sr); e.setParams (cp); }
        int done = 0;
        while (done < n)
        {
            while (ei < ev.size() && (int) (ev[ei].time * sr) <= pos + done)
            {
                auto& x = ev[ei++];
                if (x.type == 0) e.noteOn (x.note, x.val);
                else if (x.type == 1) e.noteOff (x.note);
                else if (x.type == 2) e.modWheel (x.val);
                else if (x.type == 3) e.pitchBend (x.val);
                else if (x.type == 4) e.sustainPedal (x.val > 0.5f);
            }
            int next = n;
            if (ei < ev.size()) next = std::min (n, (int) (ev[ei].time * sr) - pos);
            e.render (&L[(size_t) (pos + done)], &R[(size_t) (pos + done)], next - done);
            done = next;
        }
        fxc.process (&L[(size_t) pos], &R[(size_t) pos], n, automate ? cp : p, 120.0);
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    double cpu = std::chrono::duration<double> (t1 - t0).count() / seconds;
    double peak = 0; bool fin = true;
    for (size_t i = 0; i < L.size(); ++i)
    {
        fin &= std::isfinite (L[i]) && std::isfinite (R[i]);
        peak = std::max (peak, (double) std::max (std::fabs (L[i]), std::fabs (R[i])));
    }
    if (room > 0.0f) testRoom (L, R, sr, room);
    writeWav ("out/" + name + ".wav", L, R, sr);
    std::printf ("%-28s peak %6.2f dBFS  finite %s  CPU %5.2f %% of one core\n", name.c_str(),
                 20 * std::log10 (peak + 1e-12), fin ? "yes" : "NO!", cpu * 100);
    return { peak, fin, cpu };
}

static void chord (std::vector<Event>& ev, double t, double len, std::initializer_list<int> notes, std::initializer_list<float> vels)
{
    auto vi = vels.begin();
    for (int n : notes)
    {
        float v = (vi != vels.end()) ? *vi++ : 0.7f;
        ev.push_back ({ t, 0, n, v });
        ev.push_back ({ t + len, 1, n, 0 });
    }
}

int main()
{
#if defined(__SSE__)
    _mm_setcsr (_mm_getcsr() | 0x8040);
#endif
    std::filesystem::create_directories ("out");

    // ---------- 1-1 Brass (approximation of the factory patch)
    {
        SynthParams p;
        p[OSCA_FREQ] = 0; p[OSCA_SAW] = 1; p[OSCA_PULSE] = 0;
        p[OSCB_SAW] = 0; p[MIX_A] = 10; p[MIX_B] = 0;
        p[FLT_CUTOFF] = 4.2f; p[FLT_RES] = 0.5f; p[FLT_ENVAMT] = 5; p[FLT_A] = 3.6f; p[FLT_D] = 5; p[FLT_S] = 6; p[FLT_R] = 4;
        p[AMP_A] = 2.5f; p[AMP_D] = 5; p[AMP_S] = 9; p[AMP_R] = 4;
        p[LFO_FREQ] = 5.5f; p[WM_FREQA] = 1; p[WM_FREQB] = 1;
        std::vector<Event> ev;
        chord (ev, 0.1, 1.2, { 55, 60, 64, 67 }, {});
        chord (ev, 1.6, 1.2, { 53, 57, 60, 65 }, {});
        chord (ev, 3.1, 1.8, { 52, 55, 60, 64, 72 }, {});
        ev.push_back ({ 3.6, 2, 0, 0.22f });
        renderScene ("01_brass", p, ev, 5.5);
    }

    // ---------- LIBELLA presets: new (0) vs Light (1), and the demo one octave lower
    for (int which = 0; which < 2; ++which)
    {
        const SynthParams p = factoryPresets()[(size_t) which].toParams();
        const std::string tag = which == 0 ? "libella" : "libella_light";
        std::vector<Event> m;
        chord (m, 0.2, 1.5, { 43, 48, 52, 55 }, { 0.35f, 0.33f, 0.35f, 0.35f });
        chord (m, 2.2, 1.5, { 43, 48, 52, 55 }, { 0.35f, 0.33f, 0.35f, 0.95f });
        renderScene ("20_" + tag + "_measure", p, m, 4.5);
    }
    {
        const SynthParams p = factoryPresets()[0].toParams();
        std::vector<Event> ev;
        double t = 0.2;
        struct C { std::initializer_list<int> n; std::initializer_list<float> v; double len; };
        const C prog[] = { // original progression, played one octave lower (-12)
            { { 38, 45, 48, 52, 53 }, { 0.42f, 0.36f, 0.34f, 0.36f, 0.55f }, 1.9 },
            { { 34, 41, 45, 48, 50 }, { 0.40f, 0.35f, 0.33f, 0.35f, 0.80f }, 1.9 },
            { { 31, 38, 43, 46, 50 }, { 0.42f, 0.34f, 0.34f, 0.34f, 0.45f }, 1.9 },
            { { 33, 40, 43, 48, 52 }, { 0.40f, 0.35f, 0.33f, 0.36f, 0.92f }, 1.9 },
            { { 38, 45, 48, 52, 57 }, { 0.30f, 0.28f, 0.28f, 0.30f, 0.62f }, 1.9 },
            { { 34, 41, 45, 50, 53 }, { 0.36f, 0.33f, 0.33f, 0.36f, 0.85f }, 1.9 },
            { { 29, 36, 45, 48, 52 }, { 0.38f, 0.33f, 0.33f, 0.34f, 0.40f }, 3.2 },
        };
        for (auto& c : prog) { chord (ev, t, c.len * 0.92, c.n, c.v); t += c.len; }
        ev.push_back ({ 8.0, 2, 0, 0.18f }); ev.push_back ({ 10.5, 2, 0, 0.0f });
        renderScene ("23_libella_demo_dry", p, ev, t + 1.5);
        renderScene ("24_libella_demo_room", p, ev, t + 2.5, 48000, nullptr, 0.35f);
    }

    // ---------- effects tour: the same phrase through each effect
    {
        SynthParams base = factoryPresets()[0].toParams();
        for (int id : { SAT_ON, TAPE_ON, DLY_ON, VV_ON, DR_ON, SH_ON }) base[id] = 0;
        std::vector<Event> ev;
        chord (ev, 0.1, 1.3, { 45, 52, 55, 60 }, { 0.5f, 0.45f, 0.45f, 0.6f });
        int mel[] = { 64, 67, 69 };
        for (int i = 0; i < 3; ++i) { ev.push_back ({ 1.6 + i * 0.35, 0, mel[i], 0.8f }); ev.push_back ({ 1.8 + i * 0.35, 1, mel[i], 0 }); }
        struct T { const char* name; std::function<void (SynthParams&)> f; };
        std::vector<T> tour = {
            { "30_fx_dry", [] (SynthParams&) {} },
            { "31_fx_saturation_tube", [] (SynthParams& q) { q[SAT_ON] = 1; q[SAT_MODE] = 1; q[SAT_DRIVE] = 6; } },
            { "32_fx_tape_echo", [] (SynthParams& q) { q[TAPE_ON] = 1; q[TAPE_SYNC] = 1; q[TAPE_TIME] = 8; q[TAPE_FB] = 4.5f; q[TAPE_MIX] = 3.5f; q[TAPE_CHORUS] = 3; q[TAPE_TONE] = 4; q[TAPE_AGE] = 4; q[TAPE_HEADS] = 3; } },
            { "33_fx_digital_pingpong", [] (SynthParams& q) { q[DLY_ON] = 1; q[DLY_SYNC] = 1; q[DLY_TIME] = 6; q[DLY_FB] = 5; q[DLY_MIX] = 3.5f; q[DLY_PINGPONG] = 1; q[DLY_DIFF] = 3; } },
            { "34_fx_vintage_hall_1970s", [] (SynthParams& q) { q[VV_ON] = 1; q[VV_MODE] = 3; q[VV_COLOR] = 0; q[VV_MIX] = 3.5f; q[VV_DECAY] = 6.5f; q[VV_HIGHCUT] = 5.5f; } },
            { "35_fx_vintage_plate_1980s", [] (SynthParams& q) { q[VV_ON] = 1; q[VV_MODE] = 2; q[VV_COLOR] = 1; q[VV_MIX] = 3.5f; q[VV_DECAY] = 5.5f; q[VV_HIGHCUT] = 8; } },
            { "36_fx_dirty_ambient_hall", [] (SynthParams& q) { q[DR_ON] = 1; q[DR_STYLE] = 0; q[DR_MIX] = 4; q[DR_FB] = 7; q[DR_DRIVE] = 5; q[DR_WARP] = 5; } },
            { "37_fx_distorted_vibroverb", [] (SynthParams& q) { q[DR_ON] = 1; q[DR_STYLE] = 1; q[DR_MIX] = 4; q[DR_FB] = 5; q[DR_DRIVE] = 6; q[DR_MODRATE] = 5; q[DR_MODDEPTH] = 5; } },
            { "38_fx_shimmer", [] (SynthParams& q) { q[SH_ON] = 1; q[SH_MIX] = 4.5f; q[SH_DECAY] = 7.5f; q[SH_AMOUNT] = 6; } },
        };
        for (auto& t : tour) { SynthParams q = base; t.f (q); renderScene (t.name, q, ev, 6.0); }
    }

    // ---------- 1-7 Sync I style: poly-mod filter env -> freq A, sync on
    {
        SynthParams p;
        p[OSCA_FREQ] = 15; p[OSCA_SAW] = 1; p[OSCA_SYNC] = 1; p[OSCB_FREQ] = 12; p[OSCB_SAW] = 1;
        p[MIX_A] = 10; p[MIX_B] = 3; p[FLT_CUTOFF] = 6.5f; p[FLT_ENVAMT] = 0; p[FLT_D] = 6; p[FLT_S] = 0;
        p[PM_FENV] = 7; p[PM_FREQA] = 1; p[AMP_S] = 10; p[AMP_R] = 3; p[UNISON] = 1; p[GLIDE] = 3;
        std::vector<Event> ev;
        int line[] = { 48, 51, 55, 58, 60, 58, 55 };
        for (int i = 0; i < 7; ++i) { ev.push_back ({ 0.1 + i * 0.45, 0, line[i], 0.8f }); ev.push_back ({ 0.1 + i * 0.45 + 0.4, 1, line[i], 0 }); }
        renderScene ("03_sync_unison", p, ev, 3.8);
    }

    // ---------- 1-4 Percussive electric piano: sync + poly-mod
    {
        SynthParams p;
        p[OSCA_FREQ] = 19; p[OSCA_SAW] = 0; p[OSCA_PULSE] = 1; p[OSCA_PW] = 5; p[OSCA_SYNC] = 1;
        p[OSCB_FREQ] = 12; p[OSCB_PULSE] = 1; p[OSCB_SAW] = 0; p[OSCB_PW] = 4;
        p[MIX_A] = 4; p[MIX_B] = 8; p[FLT_CUTOFF] = 5.5f; p[FLT_ENVAMT] = 3; p[FLT_D] = 4.5f; p[FLT_S] = 0;
        p[PM_FENV] = 4; p[PM_FREQA] = 1; p[AMP_D] = 7; p[AMP_S] = 0; p[AMP_R] = 5;
        std::vector<Event> ev;
        chord (ev, 0.1, 0.8, { 57, 60, 64 }, {});
        chord (ev, 1.0, 0.8, { 55, 59, 62 }, {});
        chord (ev, 1.9, 1.4, { 53, 57, 60, 65 }, {});
        renderScene ("04_epiano_polymod", p, ev, 4.0);
    }

    // ---------- self-oscillating filter played from keyboard
    {
        SynthParams p;
        p[MIX_A] = 0; p[MIX_B] = 0; p[FLT_RES] = 10; p[FLT_CUTOFF] = 4.645f; p[FLT_KBD] = 1; p[FLT_ENVAMT] = 0;
        p[AMP_S] = 10; p[AMP_R] = 2;
        std::vector<Event> ev;
        ev.push_back ({ 0.0, 0, 60, 1 }); ev.push_back ({ 1.0, 1, 60, 0 });
        ev.push_back ({ 1.2, 0, 72, 1 }); ev.push_back ({ 2.2, 1, 72, 0 });
        renderScene ("05_selfosc", p, ev, 2.6);
    }

    // ---------- aliasing probe: single high saw, filter wide open, no drift
    {
        SynthParams p;
        p[OSCA_SAW] = 1; p[MIX_A] = 10; p[MIX_B] = 0; p[FLT_CUTOFF] = 10; p[FLT_RES] = 0; p[FLT_ENVAMT] = 0;
        p[VINTAGE] = 0; p[AMP_S] = 10;
        std::vector<Event> ev; ev.push_back ({ 0.0, 0, 100, 1 }); // ~2637 Hz
        renderScene ("06_alias_probe", p, ev, 1.0);
        p[OSCA_SYNC] = 1; p[OSCA_FREQ] = 7; p[OSCB_SAW] = 0;
        renderScene ("07_alias_probe_sync", p, ev, 1.0);
    }

    // ---------- CPU stress: 16 voices, everything on, poly-mod audio-rate
    {
        SynthParams p;
        p[POLYPHONY] = 16; p[OSCA_PULSE] = 1; p[OSCA_SYNC] = 1; p[OSCB_TRI] = 1; p[OSCB_PULSE] = 1;
        p[PM_OSCB] = 3; p[PM_FILT] = 1; p[PM_PWA] = 1; p[MIX_NOISE] = 2; p[WM_FILT] = 1; p[WM_INITIAL] = 3;
        p[FLT_RES] = 6; p[VINTAGE] = 5; p[SPREAD] = 6; p[FLT_MODEL] = 1;
        std::vector<Event> ev;
        for (int i = 0; i < 16; ++i) { ev.push_back ({ 0.0, 0, 36 + i * 3, 0.8f }); ev.push_back ({ 3.0, 1, 36 + i * 3, 0 }); }
        renderScene ("08_stress_16voices", p, ev, 4.0, 48000);
    }

    // ---------- cutoff sweep with resonance, both filter models
    for (int model = 0; model < 2; ++model)
    {
        SynthParams p;
        p[OSCA_SAW] = 1; p[OSCB_SAW] = 1; p[OSCB_FINE] = 0.8f; p[MIX_A] = 8; p[MIX_B] = 8; p[FLT_RES] = 7.5f; p[FLT_ENVAMT] = 0;
        p[FLT_MODEL] = (float) model; p[AMP_S] = 10;
        std::vector<Event> ev; ev.push_back ({ 0.0, 0, 36, 0.8f }); ev.push_back ({ 0.0, 0, 48, 0.8f });
        renderScene (model == 0 ? "09_sweep_rev3" : "10_sweep_rev1", p, ev, 5.0, 48000,
                     [] (SynthParams& q, double t) { q[FLT_CUTOFF] = (float) (2.0 + 7.0 * (0.5 - 0.5 * std::cos (t * 1.25))); });
    }
    // ---------- voice logic: 6 keys on 5 voices + sustain pedal; must end in silence
    {
        SynthParams p; p[AMP_R] = 3;
        std::vector<Event> ev;
        ev.push_back ({ 0.05, 4, 0, 1 });
        for (int i = 0; i < 6; ++i) { ev.push_back ({ 0.1 + i * 0.1, 0, 60 + i * 2, 0.7f }); ev.push_back ({ 0.15 + i * 0.1, 1, 60 + i * 2, 0 }); }
        ev.push_back ({ 1.5, 4, 0, 0 });
        auto r = renderScene ("11_pedal_steal", p, ev, 3.5);
        (void) r;
    }
    return 0;
}
