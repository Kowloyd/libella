// Plays every factory preset (chord + held low note + mod wheel) and reports level / sanity.
//   g++ -O2 -std=c++17 -I../Source/dsp presets_test.cpp ../Source/dsp/SynthEngine.cpp -o presets_test
#include "SynthEngine.h"
#include "Presets.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>

using namespace libella;

int main()
{
    const int sr = 48000;
    int bad = 0;
    std::printf ("%-40s %8s %8s %s\n", "preset", "peak dB", "rms dB", "status");
    for (auto& pr : factoryPresets())
    {
        SynthEngine e;
        e.setParams (pr.toParams());
        e.prepare (sr, 256);
        const int total = sr * 4;
        std::vector<float> L ((size_t) total), R ((size_t) total);
        auto renderTo = [&] (int from, int to) { e.render (&L[(size_t) from], &R[(size_t) from], to - from); };
        renderTo (0, 2400);
        for (int n : { 48, 55, 60, 64 }) e.noteOn (n, 0.8f);
        renderTo (2400, sr * 3 / 2);
        e.modWheel (0.5f);
        renderTo (sr * 3 / 2, sr * 2);
        for (int n : { 48, 55, 60, 64 }) e.noteOff (n);
        e.modWheel (0.0f);
        renderTo (sr * 2, total);

        double peak = 0, sum = 0; bool fin = true;
        for (int i = 0; i < sr * 2; ++i)
        {
            fin &= std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]);
            peak = std::max (peak, (double) std::max (std::fabs (L[(size_t) i]), std::fabs (R[(size_t) i])));
            sum += L[(size_t) i] * L[(size_t) i];
        }
        const double rms = std::sqrt (sum / (sr * 2));
        const char* st = ! fin ? "NaN!" : peak >= 1.0 ? "CLIP" : peak < 0.003 ? "SILENT?" : "ok";
        if (std::string (st) != "ok") ++bad;
        std::printf ("%-40s %8.1f %8.1f %s\n", pr.name, 20 * std::log10 (peak + 1e-12), 20 * std::log10 (rms + 1e-12), st);
    }
    std::printf ("\n%d problem(s)\n", bad);
    return bad;
}
