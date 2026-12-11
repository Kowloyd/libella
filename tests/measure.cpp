// measure <presetIndex> [PARAM_INDEX=value ...] : band levels of a soft and an accented low chord
#include "SynthEngine.h"
#include "Presets.h"
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <complex>
using namespace libella;
static void bands (const float* x, int n, int sr, double out[4])
{
    // naive DFT band energy via Goertzel-ish binning on a downsampled grid (n small enough)
    std::vector<double> e (4, 0.0);
    for (int k = 1; k < n / 2; k += 1)
    {
        double f = (double) k * sr / n; if (f > 12000) break;
        std::complex<double> acc = 0;
        for (int i = 0; i < n; ++i) { double w = 0.5 - 0.5 * std::cos (2 * M_PI * i / n); acc += w * x[i] * std::polar (1.0, -2 * M_PI * k * i / n); }
        double p = std::norm (acc);
        e[f < 250 ? 0 : f < 2000 ? 1 : 2] += p; e[3] += p * f;
    }
    double tot = e[0] + e[1] + e[2];
    for (int i = 0; i < 3; ++i) out[i] = 10 * std::log10 (e[i] + 1e-20);
    out[3] = e[3] / tot;
}
int main (int argc, char** argv)
{
    const int sr = 24000; // enough for band levels, faster DFT
    SynthParams p = factoryPresets()[(size_t) std::atoi (argv[1])].toParams();
    for (int i = 2; i < argc; ++i) { int id; float v; if (std::sscanf (argv[i], "%d=%f", &id, &v) == 2) p[id] = v; }
    for (float top : { 0.35f, 0.95f })
    {
        SynthEngine e; e.setParams (p); e.prepare (sr, 256);
        std::vector<float> L (sr), R (sr);
        e.noteOn (43, 0.35f); e.noteOn (48, 0.33f); e.noteOn (52, 0.35f); e.noteOn (55, top);
        e.render (L.data(), R.data(), sr);
        double b[4]; bands (&L[2400], 4096, sr, b);
        std::printf ("%s  bass %6.1f  mid %6.1f  high %6.1f dB  centroid %5.0f Hz\n", top < 0.5 ? "soft  " : "accent", b[0], b[1], b[2], b[3]);
    }
}
