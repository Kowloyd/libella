// 8-line feedback delay network: the late-reverb core shared by the three reverbs.
// Hadamard mixing, modulated lines, inner allpass (late diffusion), two-band decay
// (bass multiplier around a crossover), high damping, optional saturation in the loop,
// and an external feedback insert (used by the shimmer's pitch shifter).
#pragma once
#include "FxUtil.h"
#include <array>

namespace libella::fx
{
class Fdn8
{
public:
    static constexpr int N = 8;

    void prepare (float sampleRate, float maxLineMs)
    {
        sr = sampleRate;
        for (int i = 0; i < N; ++i)
        {
            lines[(size_t) i].setMaxSamples ((int) (sr * (maxLineMs + 10.0f) * 0.001f));
            inner[(size_t) i].setMax ((int) (sr * 0.03f));
            lows[(size_t) i].reset(); damp[(size_t) i].reset();
            state[(size_t) i] = 0;
            lfoPh[(size_t) i] = (float) i / N;
        }
    }

    struct Settings
    {
        std::array<float, N> lengthsMs {};
        float rt60 = 2.0f, bassMult = 1.0f, xoverHz = 300.0f, dampHz = 8000.0f;
        float innerDiff = 0.5f, modRateHz = 0.5f, modDepthMs = 0.3f, drive = 0.0f;
    };

    void configure (const Settings& s)
    {
        set = s;
        for (int i = 0; i < N; ++i)
        {
            const float lenS = s.lengthsMs[(size_t) i] * 0.001f * sr;
            len[(size_t) i] = std::max (8.0f, lenS);
            const float secs = lenS / sr;
            gHigh[(size_t) i] = std::pow (10.0f, -3.0f * secs / std::max (0.05f, s.rt60));
            gLow[(size_t) i] = std::pow (10.0f, -3.0f * secs / std::max (0.05f, s.rt60 * s.bassMult));
            lows[(size_t) i].set (s.xoverHz, sr);
            damp[(size_t) i].set (s.dampHz, sr);
            innerLen[(size_t) i] = (int) (sr * (0.0031f + 0.0013f * (float) i));
        }
    }

    // insert: optional extra signal added into every line (e.g. pitch-shifted feedback)
    void process (float inL, float inR, float& outL, float& outR, float insert = 0.0f)
    {
        std::array<float, N> x;
        const float modS = set.modDepthMs * 0.001f * sr;
        const float dph = set.modRateHz / sr;
        for (int i = 0; i < N; ++i)
        {
            auto& ph = lfoPh[(size_t) i];
            ph += dph * (1.0f + 0.13f * (float) i); if (ph >= 1.0f) ph -= 1.0f;
            const float m = modS * (1.0f + std::sin (2.0f * kPi * ph));
            float y = lines[(size_t) i].read (len[(size_t) i] + m);
            if (set.innerDiff > 0.0f) y = inner[(size_t) i].process (y, innerLen[(size_t) i], set.innerDiff);
            // two-band decay + damping
            const float lo = lows[(size_t) i].process (y);
            y = lo * gLow[(size_t) i] + (y - lo) * gHigh[(size_t) i];
            y = damp[(size_t) i].process (y);
            if (set.drive > 0.0f) y = std::tanh (y * (1.0f + set.drive)) / (1.0f + set.drive * 0.7f);
            x[(size_t) i] = y;
        }
        outL = (x[0] - x[1] + x[2] - x[3] + x[4] + x[5] - x[6] - x[7]) * 0.5f;
        outR = (x[0] + x[1] - x[2] - x[3] - x[4] + x[5] + x[6] - x[7]) * 0.5f;

        hadamard (x);
        for (int i = 0; i < N; ++i)
        {
            const float in = ((i & 1) ? inR : inL) * 0.5f + insert * 0.35f;
            lines[(size_t) i].push (x[(size_t) i] + in);
        }
    }

private:
    float sr = 48000.0f;
    Settings set;
    std::array<DelayLine, N> lines;
    std::array<Allpass, N> inner;
    std::array<OnePoleLP, N> lows, damp;
    std::array<float, N> len {}, gHigh {}, gLow {}, state {}, lfoPh {};
    std::array<int, N> innerLen {};

    static void hadamard (std::array<float, N>& x)
    {
        for (int h = 1; h < N; h <<= 1)
            for (int i = 0; i < N; i += h << 1)
                for (int j = i; j < i + h; ++j)
                {
                    const float a = x[(size_t) j], b = x[(size_t) (j + h)];
                    x[(size_t) j] = a + b; x[(size_t) (j + h)] = a - b;
                }
        const float k = 0.35355339f; // 1/sqrt(8)
        for (auto& v : x) v *= k;
    }
};

// series input diffuser (early diffusion)
class Diffuser
{
public:
    void prepare (float sampleRate, float maxMs) { sr = sampleRate; for (auto& a : ap) a.setMax ((int) (sr * maxMs * 0.001f)); }
    float process (float x, float sizeScale, float g)
    {
        static const float ms[4] = { 1.42f, 2.37f, 3.81f, 5.13f };
        for (int i = 0; i < 4; ++i) x = ap[i].process (x, std::max (1, (int) (ms[i] * sizeScale * 0.001f * sr)), g);
        return x;
    }
private:
    Allpass ap[4];
    float sr = 48000.0f;
};
} // namespace libella::fx
