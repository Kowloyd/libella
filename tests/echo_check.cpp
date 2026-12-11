#include "Presets.h"
#include "fx/FxChain.h"
#include <cstdio>
#include <vector>
#include <cmath>
#include <complex>
using namespace libella;
int main()
{
    const int sr = 48000;
    SynthParams p = factoryPresets()[0].toParams();   // Libella
    p[SAT_ON] = 0; p[VV_ON] = 0; p[TAPE_MIX] = 10;     // echoes only
    fx::FxChain f; f.prepare (sr);
    const int n = sr * 4;
    std::vector<float> L (n, 0.0f), R (n, 0.0f);
    Rng g; for (int i = 0; i < 480; ++i) L[i] = R[i] = 0.5f * g.bipolar();   // 10 ms noise click
    for (int pos = 0; pos < n; pos += 256) f.process (&L[pos], &R[pos], std::min (256, n - pos), p, 120.0);
    const double T = 0.75; // 1/4 dotted @ 120
    for (int k = 1; k <= 4; ++k)
    {
        const int a = (int) ((k * T - 0.01) * sr), len = 2048;
        double e = 0, ef = 0;
        for (int b = 1; b < len / 2; ++b)
        {
            std::complex<double> acc = 0;
            for (int i = 0; i < len; ++i) acc += (double) L[a + i] * (0.5 - 0.5 * std::cos (2 * M_PI * i / len)) * std::polar (1.0, -2 * M_PI * b * i / len);
            const double pw = std::norm (acc); e += pw; ef += pw * b * (double) sr / len;
        }
        std::printf ("echo %d: level %6.1f dB, brightness (centroid) %5.0f Hz\n", k, 10 * std::log10 (e + 1e-20), ef / e);
    }
}
