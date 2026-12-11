// Tape echo in the spirit of the classic multi-head space echoes (with the later model's chorus):
// three playback heads (1:2:3), tape saturation and bandwidth loss in the loop, wow & flutter,
// motor-speed glide when the time changes, hiss with age, stereo BBD chorus on the output.
#pragma once
#include "FxUtil.h"

namespace libella::fx
{
class TapeEcho
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        tape.setMaxSamples ((int) (sr * 4.8f));      // 3 heads x 1.5 s + wow headroom
        for (auto& d : chorus) d.setMaxSamples ((int) (sr * 0.05f));
        timeGlide.setTime (0.35f, sr);              // motor inertia
        hp.reset(); lp.reset(); lp2.reset(); outHp.reset();
        timeGlide.init = false;
    }

    // knobs 0..10; heads 0..6 = 1|2|3|1+2|2+3|1+3|1+2+3
    void process (float* L, float* R, int n, double bpm, float timeKnob, bool sync, int heads, float fbKnob, float mixKnob,
                  float rate, float depth, float chorusAmt, float tone, float age)
    {
        const float timeMs = std::min (1500.0f, sync ? divisionMs (timeKnob, bpm) : expMap (timeKnob, 20.0f, 1200.0f));
        const float fb = fbKnob * 0.135f;                   // 0..1.35: self-oscillates above ~8, tamed by tape saturation
        float dry, wet; mixGains (mixKnob * 0.1f, dry, wet);
        const float wowHz = expMap (rate, 0.15f, 6.0f);
        const float wowMs = depth * 0.35f * (1.0f + age * 0.05f);
        const float flutMs = 0.04f + age * 0.012f;
        const float ageDrive = 1.0f + age * 0.25f;
        const float lpHz = expMap (tone, 1800.0f, 9000.0f) * (1.0f - age * 0.035f);
        hp.set (90.0f + age * 12.0f, sr);
        lp.set (lpHz, sr);
        lp2.set (lpHz * 1.3f, sr);
        outHp.set (40.0f, sr);
        const bool h1 = heads == 0 || heads == 3 || heads == 5 || heads == 6;
        const bool h2 = heads == 1 || heads == 3 || heads == 4 || heads == 6;
        const bool h3 = heads == 2 || heads == 4 || heads == 5 || heads == 6;
        const float headNorm = 1.0f / std::sqrt ((float) ((int) h1 + (int) h2 + (int) h3));
        const float hiss = age * age * 0.00004f;
        const float chorusMix = chorusAmt * 0.1f;

        for (int i = 0; i < n; ++i)
        {
            const float in = 0.5f * (L[i] + R[i]);
            const float baseSamples = timeGlide.next (timeMs * 0.001f * sr);
            const float wow = std::sin (2.0f * kPi * wowPh) * wowMs + std::sin (2.0f * kPi * flutPh) * flutMs + drift * wowMs * 0.5f;
            wowPh += wowHz / sr; if (wowPh >= 1) wowPh -= 1;
            flutPh += 6.5f / sr; if (flutPh >= 1) flutPh -= 1;
            if (rng.uni() < 1.0f / sr) driftTarget = rng.bipolar();
            drift += (driftTarget - drift) * (2.0f / sr);
            const float mod = wow * 0.001f * sr;

            float play = 0.0f;
            if (h1) play += tape.read (baseSamples + mod);
            if (h2) play += tape.read (2.0f * baseSamples + mod);
            if (h3) play += tape.read (3.0f * baseSamples + mod);
            play *= headNorm;

            // record: input + feedback through the tape path (saturation, bandwidth, hiss)
            float rec = in + fb * play;
            rec = std::tanh (rec * ageDrive) / ageDrive;
            rec = lp2.process (lp.process (hp.process (rec))) + hiss * rng.bipolar();
            tape.push (rec);

            const float w = outHp.process (play);
            float l = dry * L[i] + wet * w;
            float r = dry * R[i] + wet * w;

            if (chorusMix > 0.001f)
            {
                const float m0 = std::sin (2.0f * kPi * chPh), m1 = std::sin (2.0f * kPi * (chPh + 0.5f));
                chPh += 0.55f / sr; if (chPh >= 1) chPh -= 1;
                chorus[0].push (l); chorus[1].push (r);
                const float cl = chorus[0].read ((7.0f + 3.0f * m0) * 0.001f * sr);
                const float cr = chorus[1].read ((7.0f + 3.0f * m1) * 0.001f * sr);
                l = l * (1.0f - 0.5f * chorusMix) + cl * 0.7f * chorusMix;
                r = r * (1.0f - 0.5f * chorusMix) + cr * 0.7f * chorusMix;
            }
            L[i] = l; R[i] = r;
        }
    }

private:
    float sr = 48000.0f;
    DelayLine tape, chorus[2];
    OnePoleHP hp, outHp;
    OnePoleLP lp, lp2;
    Glide timeGlide;
    float wowPh = 0, flutPh = 0, chPh = 0, drift = 0, driftTarget = 0;
    Rng rng;
};
} // namespace libella::fx
