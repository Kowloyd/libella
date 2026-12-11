// Hybrid digital delay: clean stereo / ping-pong delay with modulation, filters and diffusion in
// the loop, and a COLOR control that moves it from pristine digital towards a warm, saturated BBD.
#pragma once
#include "FxUtil.h"

namespace libella::fx
{
class DigitalDelay
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        for (int c = 0; c < 2; ++c)
        {
            line[c].setMaxSamples ((int) (sr * 2.2f));
            ap1[c].setMax ((int) (sr * 0.02f)); ap2[c].setMax ((int) (sr * 0.02f));
            hp[c].reset(); lp[c].reset(); bbd[c].reset();
            fbState[c] = 0;
        }
        timeGlide.setTime (0.08f, sr);
        timeGlide.init = false;
    }

    void process (float* L, float* R, int n, double bpm, float timeKnob, bool sync, float fbKnob, float mixKnob, bool pingpong,
                  float rate, float depth, float lowcut, float highcut, float diff, float color)
    {
        const float timeMs = std::min (2000.0f, sync ? divisionMs (timeKnob, bpm) : expMap (timeKnob, 10.0f, 2000.0f));
        const float fb = fbKnob * 0.098f;                 // 0..0.98
        float dry, wet; mixGains (mixKnob * 0.1f, dry, wet);
        const float modHz = expMap (rate, 0.05f, 8.0f);
        const float modS = depth * 0.0004f * sr;          // up to 4 ms
        const float diffG = diff * 0.065f;                // 0..0.65
        const float c01 = color * 0.1f;
        const float drive = 1.0f + 3.0f * c01;
        for (int c = 0; c < 2; ++c)
        {
            hp[c].set (expMap (lowcut, 20.0f, 1000.0f), sr);
            lp[c].set (expMap (highcut, 1000.0f, 20000.0f) * (1.0f - 0.55f * c01), sr);
            bbd[c].set (20000.0f - 15000.0f * c01, sr);
        }
        const int ap1d = (int) (0.0071f * sr), ap2d = (int) (0.0113f * sr);

        for (int i = 0; i < n; ++i)
        {
            const float d = timeGlide.next (timeMs * 0.001f * sr);
            const float m = lfo.process (modHz, sr);
            const float mR = std::sin (2.0f * kPi * (lfo.ph + 0.25f));
            float tap[2] = { line[0].read (d + modS * (1.0f + m)), line[1].read (d + modS * (1.0f + mR)) };

            for (int c = 0; c < 2; ++c)
            {
                float y = tap[c];
                if (diffG > 0.0f) y = ap2[c].process (ap1[c].process (y, ap1d + c * 37, diffG), ap2d + c * 53, diffG);
                y = lp[c].process (hp[c].process (y));
                if (c01 > 0.0f) y = bbd[c].process (std::tanh (y * drive) / drive);
                fbState[c] = y;
                tap[c] = y;
            }
            const float inL = L[i], inR = R[i];
            if (pingpong)
            {
                line[0].push (0.5f * (inL + inR) + fb * fbState[1]);
                line[1].push (fb * fbState[0]);
            }
            else
            {
                line[0].push (inL + fb * fbState[0]);
                line[1].push (inR + fb * fbState[1]);
            }
            L[i] = dry * inL + wet * tap[0];
            R[i] = dry * inR + wet * tap[1];
        }
    }

private:
    float sr = 48000.0f;
    DelayLine line[2];
    Allpass ap1[2], ap2[2];
    OnePoleHP hp[2];
    OnePoleLP lp[2], bbd[2];
    float fbState[2] { 0, 0 };
    SineLfo lfo;
    Glide timeGlide;
};
} // namespace libella::fx
