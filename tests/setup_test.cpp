// Tests for the SETUP features: scale-mode tuning (measured on rendered audio) and MIDI clock timing.
#include "SynthEngine.h"
#include "MidiClock.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <complex>
using namespace libella;

static const int SR = 48000;

// frequency of the strongest spectral peak, refined by parabolic interpolation
static double peakHz (const std::vector<float>& x, int start, int len)
{
    std::vector<double> mag ((size_t) len / 2, 0.0);
    const double kPiD = 3.14159265358979323846;
    for (int k = 1; k < len / 2; ++k)
    {
        const double f = (double) k * SR / len;
        if (f < 50 || f > 2000) continue;
        std::complex<double> acc = 0;
        for (int i = 0; i < len; ++i)
            acc += (double) x[(size_t) (start + i)] * (0.5 - 0.5 * std::cos (2 * kPiD * i / len)) * std::polar (1.0, -2 * kPiD * k * i / len);
        mag[(size_t) k] = std::abs (acc);
    }
    size_t b = 1;
    for (size_t k = 1; k + 1 < mag.size(); ++k) if (mag[k] > mag[b]) b = k;
    const double a = mag[b - 1], m = mag[b], c = mag[b + 1];
    const double d = 0.5 * (a - c) / (a - 2 * m + c);
    return ((double) b + d) * SR / len;
}

static double renderNoteHz (int note, int tuning, int root, float customCents = 0.0f)
{
    SynthParams p;
    p[OSCA_SAW] = 1; p[OSCB_SAW] = 0; p[MIX_A] = 10; p[MIX_B] = 0; p[FLT_CUTOFF] = 6; p[FLT_RES] = 0; p[FLT_ENVAMT] = 0;
    p[VINTAGE] = 0; p[AMP_S] = 10; p[TUNING] = (float) tuning; p[SCALE_ROOT] = (float) root;
    for (int i = 0; i < 12; ++i) p[SCALE_C + i] = customCents;
    SynthEngine e; e.setParams (p); e.prepare (SR, 256);
    std::vector<float> L (SR), R (SR);
    e.noteOn (note, 0.8f);
    e.render (L.data(), R.data(), SR);
    return peakHz (L, SR / 4, 16384);
}

int main()
{
    int problems = 0;
    auto check = [&problems] (bool ok, const char* what) { std::printf ("  %-60s %s\n", what, ok ? "ok" : "FAIL"); problems += ! ok; };

    std::printf ("== Scale mode (measured on rendered audio) ==\n");
    const double et = renderNoteHz (64, 0, 0);
    struct T { int tuning, root, note; double cents; const char* name; };
    const T cases[] = {
        { 1, 0, 64, -13.69, "Just, root C: E4 is 13.7 c flat (pure major third)" },
        { 2, 0, 64,   7.82, "Pythagorean, root C: E4 is 7.8 c sharp" },
        { 4, 0, 64, -13.69, "Meantone 1/4, root C: E4 = pure third (-13.7 c)" },
        { 1, 4, 64,   0.00, "Just, root E: E4 is the root (0 c)" },
    };
    for (const auto& t : cases)
    {
        const double hz = renderNoteHz (t.note, t.tuning, t.root);
        const double c = 1200.0 * std::log2 (hz / et);
        std::printf ("  %-50s measured %+6.2f c\n", t.name, c);
        char buf[96]; std::snprintf (buf, sizeof buf, "  -> within 1 c of %+.2f", t.cents);
        check (std::fabs (c - t.cents) < 1.0, buf);
    }
    {
        const double hz = renderNoteHz (69, 5, 0, 50.0f);
        const double c = 1200.0 * std::log2 (hz / 440.0);
        std::printf ("  Custom +50 c on every note: A4 measured %+6.2f c\n", c);
        check (std::fabs (c - 50.0) < 1.0, "  -> custom knobs work");
    }

    std::printf ("\n== MIDI clock: following the host, 4 bars at 128 BPM in 512-sample blocks ==\n");
    {
        const double bpm = 128.0, spb = SR * 60.0 / bpm;
        std::vector<long> ticks;
        long pos = 0;
        const int block = 512;
        for (int b = 0; pos < (long) (16 * spb); ++b, pos += block)
        {
            const double ppq = (double) pos / spb;
            MidiClockGen::hostTicks (ppq, bpm, SR, block, [&] (int s) { ticks.push_back (pos + s); });
        }
        const long endSample = std::lround (16 * spb);
        while (! ticks.empty() && ticks.back() >= endSample) ticks.pop_back(); // the last block runs past bar 4
        long maxErr = 0;
        for (size_t i = 0; i < ticks.size(); ++i)
            maxErr = std::max (maxErr, std::labs (ticks[i] - std::lround ((double) i * spb / 24.0)));
        std::printf ("  ticks: %zu (expected %d), max timing error %ld samples\n", ticks.size(), 16 * 24, maxErr);
        check (ticks.size() == (size_t) (16 * 24), "  -> 24 ticks per quarter, none lost or doubled at block edges");
        check (maxErr <= 1, "  -> every tick within 1 sample of the ideal grid");
    }
    std::printf ("\n== MIDI clock: free running (standalone) at 120 BPM, odd block sizes ==\n");
    {
        MidiClockGen g;
        std::vector<long> ticks;
        long pos = 0;
        const int sizes[] = { 64, 441, 512, 97, 1024, 333 };
        for (int b = 0; pos < SR * 2; ++b)
        {
            const int n = sizes[b % 6];
            g.freeTicks (120.0, SR, n, [&] (int s) { ticks.push_back (pos + s); });
            pos += n;
        }
        while (! ticks.empty() && ticks.back() >= SR * 2) ticks.pop_back(); // the last block runs past 2 s
        long worst = 0;
        for (size_t i = 1; i < ticks.size(); ++i) worst = std::max (worst, std::labs ((ticks[i] - ticks[i - 1]) - 1000));
        std::printf ("  ticks in 2 s: %zu (expected 96), spacing error max %ld samples (ideal 1000)\n", ticks.size(), worst);
        check (ticks.size() == 96, "  -> 48 ticks per second at 120 BPM");
        check (worst <= 1, "  -> even spacing regardless of block size");
    }
    std::printf ("\n%d problem(s)\n", problems);
    return problems;
}
