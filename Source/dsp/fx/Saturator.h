// Master saturation: Tape / Tube / Distortion, 2x oversampled (IIR, no added latency).
#pragma once
#include "FxUtil.h"
#include "../Decimator.h"

namespace libella::fx
{
class Saturator
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        for (int c = 0; c < 2; ++c)
        {
            up[c].reset(); down[c].reset(); dcx[c] = dcy[c] = mem[c] = 0;
            bump[c].reset(); post[c].reset(); tiltLo[c].reset(); tiltHi[c].reset(); pre[c].reset();
        }
        dcR = std::exp (-2.0f * kPi * 10.0f / (2.0f * sr));
    }

    // mode 0 tape, 1 tube, 2 distortion; knobs 0..10
    void process (float* L, float* R, int n, int mode, float drive, float tone, float mix, float out)
    {
        const float driveDb = drive * 3.6f;                  // 0..36 dB
        const float g = dbToGain (driveDb);
        const float tilt = (tone - 5.0f) * 1.2f;             // -6..+6 dB
        const float outGain = dbToGain ((out - 5.0f) * 2.4f); // -12..+12 dB
        float dry, wet; mixGains (mix * 0.1f, dry, wet);
        if (mix >= 9.99f) { dry = 0.0f; wet = 1.0f; }

        for (int c = 0; c < 2; ++c)
        {
            tiltLo[c].shelf (false, 700.0f, tilt * -1.0f, sr);
            tiltHi[c].shelf (true, 1400.0f, tilt, sr);
            if (mode == 0) { bump[c].peak (90.0f, 0.8f, 2.0f, sr); post[c].lowpass (16000.0f, 0.6f, sr); }
            if (mode == 1) { bump[c].peak (120.0f, 0.7f, 1.0f, sr); post[c].lowpass (12000.0f, 0.6f, sr); }
            if (mode == 2) { pre[c].peak (900.0f, 0.7f, 6.0f, sr); post[c].lowpass (6500.0f, 0.7f, sr); }
        }
        // loudness compensation: measure the curve's gain on a typical-level sine (-12 dBFS) and undo it,
        // so DRIVE changes colour and density, not level
        float comp = 1.0f;
        {
            double ein = 0, eout = 0;
            for (int i = 0; i < 64; ++i)
            {
                const float x = 0.25f * std::sin (2.0f * kPi * (float) i / 64.0f);
                const float y = mode == 0 ? std::tanh (g * 0.7f * x)
                              : mode == 1 ? std::tanh (g * 0.8f * x + 0.25f) - std::tanh (0.25f)
                                          : std::atan (g * 2.0f * x);
                ein += x * x; eout += y * y;
            }
            comp = (float) std::sqrt (ein / std::max (1.0e-12, eout));
        }

        float* ch[2] = { L, R };
        for (int c = 0; c < 2; ++c)
        {
            float* x = ch[c];
            for (int i = 0; i < n; ++i)
            {
                float in = x[i];
                float s = mode == 2 ? pre[c].process (in) : in;
                // 2x: zero-stuffed interpolation through the elliptic low-pass, shape, decimate
                const float u0 = (float) up[c].filt (2.0 * s), u1 = (float) up[c].filt (0.0);
                const float y0 = shape (u0, g, mode, c), y1 = shape (u1, g, mode, c);
                float y = down[c].process (y0, y1) * comp;
                if (mode == 1) { const float d = y - dcx[c] + dcR * dcy[c]; dcx[c] = y; dcy[c] = d; y = d; }
                if (mode != 2) y = bump[c].process (y);
                y = post[c].process (y);
                y = tiltHi[c].process (tiltLo[c].process (y));
                x[i] = (dry * in + wet * y) * outGain;
            }
        }
    }

private:
    float sr = 48000.0f;
    struct Interp { Decimator2x d; void reset() { d.reset(); } double filt (double v) { return d.filterOnce (v); } };
    Interp up[2];
    Decimator2x down[2];
    Biquad bump[2], post[2], tiltLo[2], tiltHi[2], pre[2];
    float dcx[2], dcy[2], mem[2], dcR = 0.999f;

    float shape (float x, float g, int mode, int c)
    {
        if (mode == 0) // tape: soft, slight hysteresis (memory), compresses
        {
            const float y = std::tanh (g * 0.7f * x - 0.12f * mem[c]);
            mem[c] = y;
            return y;
        }
        if (mode == 1) // tube: asymmetric -> even harmonics
            return std::tanh (g * 0.8f * x + 0.25f) - std::tanh (0.25f);
        return std::atan (g * 2.0f * x); // distortion
    }
};
} // namespace libella::fx
