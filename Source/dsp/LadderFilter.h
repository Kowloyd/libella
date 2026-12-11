// 24 dB/oct low-pass, zero-delay-feedback (TPT) four-pole cascade.
// Rev3 model (CEM3320): saturation in the feedback/input node, bass thins as resonance rises.
// Rev1/2 model (SSM2040): saturation in every stage, punchier, less bass loss.
#pragma once
#include "DspUtil.h"

namespace libella
{
class LadderFilter
{
public:
    void reset() { s[0] = s[1] = s[2] = s[3] = 0.0f; }

    // g = tan(pi * fc / fs), k = resonance feedback (4 = self-oscillation), model 0 = Rev3, 1 = Rev1/2
    float process (float x, float g, float k, int model)
    {
        const float G = g / (1.0f + g);
        const float iG = 1.0f - G;
        const float G2 = G * G, G3 = G2 * G, G4 = G2 * G2;

        // linear estimate of the 4th stage output (solves the zero-delay feedback loop)
        const float S = G3 * iG * s[0] + G2 * iG * s[1] + G * iG * s[2] + iG * s[3];
        const float y4est = (G4 * x + S) / (1.0f + k * G4);

        if (model == 0)
        {
            const float comp = 1.0f + 0.3f * k;           // partial pass-band compensation
            float u = fastTanh (x * comp - k * y4est);    // OTA input stage saturation
            for (int i = 0; i < 4; ++i)
            {
                const float vv = (u - s[i]) * G;
                const float y = vv + s[i];
                s[i] = y + vv;
                u = y;
            }
            return u;
        }
        else
        {
            const float comp = 1.0f + 0.65f * k;
            float u = fastTanh (1.2f * (x * comp - k * y4est)) * (1.0f / 1.2f);
            for (int i = 0; i < 4; ++i)
            {
                const float in = (i == 0) ? u : fastTanh (u * 1.1f) * (1.0f / 1.1f);
                const float vv = (in - s[i]) * G;
                const float y = vv + s[i];
                s[i] = y + vv;
                u = y;
            }
            return u;
        }
    }

private:
    float s[4] { 0, 0, 0, 0 };
};
} // namespace libella
