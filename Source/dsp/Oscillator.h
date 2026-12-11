// Band-limited oscillator with hard sync.
// Uses 2-point PolyBLEP corrections applied to the current and the previous sample
// (output is delayed by one oversampled sample), so arbitrary discontinuities such as
// hard-sync resets are anti-aliased exactly like the regular waveform edges.
#pragma once
#include "DspUtil.h"

namespace libella
{
class Oscillator
{
public:
    void reset (float phase = 0.0f) { ph = phase; prevOut = 0.0f; prevTri = 0.0f; }

    struct Shape { float saw = 0, pulse = 0, tri = 0; float pw = 0.5f; };

    // Advances one sample. dt = freq / sampleRate (< 0.5).
    // syncAt >= 0: an external reset happens at time syncAt (0..1) inside this sample.
    // Returns the output (delayed by one sample). wrapTime is set to the time (0..1) of
    // this oscillator's own wrap within the sample, or -1 if it did not wrap.
    float process (float dt, const Shape& s, float syncAt, float& wrapTime)
    {
        wrapTime = -1.0f;
        shape = s;
        corrCur = 0.0f;
        corrPrev = 0.0f;

        if (syncAt >= 0.0f)
        {
            advance (dt, 0.0f, syncAt, wrapTime);
            const float before = value (ph);
            ph = 0.0f;
            emit (value (0.0f) - before, syncAt);
            advance (dt, syncAt, 1.0f, wrapTime);
        }
        else
        {
            advance (dt, 0.0f, 1.0f, wrapTime);
        }

        const float out = prevOut + corrPrev;
        prevOut = value (ph) + corrCur;

        // triangle: naive (its spectrum falls at 12 dB/oct, fine at 2x oversampling)
        const float tri = s.tri > 0.0f ? s.tri * (4.0f * std::fabs (ph - 0.5f) - 1.0f) : 0.0f;
        const float triOut = prevTri;
        prevTri = tri;
        return out + triOut;
    }

    float phase() const { return ph; }

private:
    float ph = 0.0f, prevOut = 0.0f, prevTri = 0.0f;
    float corrCur = 0.0f, corrPrev = 0.0f;
    Shape shape;

    // saw + mean-removed pulse (so a pulse driven to 0% or 100% fades to silence, as on the original)
    float value (float p) const
    {
        float v = 0.0f;
        if (shape.saw > 0.0f) v += shape.saw * (2.0f * p - 1.0f);
        if (shape.pulse > 0.0f)
        {
            const float pw = shape.pw;
            v += shape.pulse * ((p < pw ? 1.0f : -1.0f) - (2.0f * pw - 1.0f));
        }
        return v;
    }

    // discontinuity of height h at time t (0..1) inside the current sample
    void emit (float h, float t)
    {
        if (std::fabs (h) < 1.0e-9f) return;
        const float d = 1.0f - t; // time since the step, in samples
        corrCur  += 0.5f * h * (2.0f * d - d * d - 1.0f);
        corrPrev += 0.5f * h * (d * d);
    }

    void advance (float dt, float t0, float t1, float& wrapTime)
    {
        float t = t0;
        const float pw = shape.pw;
        for (int guard = 0; guard < 8; ++guard)
        {
            float tWrap = t + (1.0f - ph) / dt;
            float tPw = (shape.pulse > 0.0f && ph < pw) ? t + (pw - ph) / dt : 2.0f;
            if (tPw <= tWrap && tPw <= t1)
            {
                const float before = value (ph);
                ph = pw;
                const float after = value (pw);
                emit (after - before, tPw);
                t = tPw;
                // nudge past the edge so it is not detected again
                ph = std::nextafter (pw, 2.0f);
                continue;
            }
            if (tWrap <= t1)
            {
                const float before = value (std::nextafter (1.0f, 0.0f));
                ph = 0.0f;
                emit (value (0.0f) - before, tWrap);
                wrapTime = tWrap;
                t = tWrap;
                continue;
            }
            ph += dt * (t1 - t);
            if (ph >= 1.0f) ph -= 1.0f;
            return;
        }
    }
};
} // namespace libella
