// Shared building blocks for the LIBELLA master effects.
#pragma once
#include "../DspUtil.h"
#include <vector>
#include <cmath>

namespace libella::fx
{
// ---------------------------------------------------------------- tempo divisions (in beats)
// knob 0..10 selects a division when SYNC is on
struct Division { const char* name; float beats; };
inline const Division kDivisions[] = {
    { "1/64", 0.0625f }, { "1/32T", 0.08333f }, { "1/32", 0.125f }, { "1/16T", 0.16667f }, { "1/16", 0.25f },
    { "1/8T", 0.33333f }, { "1/16D", 0.375f }, { "1/8", 0.5f }, { "1/4T", 0.66667f }, { "1/8D", 0.75f },
    { "1/4", 1.0f }, { "1/2T", 1.33333f }, { "1/4D", 1.5f }, { "1/2", 2.0f }, { "1/2D", 3.0f }, { "1/1", 4.0f },
};
constexpr int kNumDivisions = 16;
inline int divisionIndex (float knob) { return (int) std::lround (clampf (knob, 0.0f, 10.0f) / 10.0f * (kNumDivisions - 1)); }
inline float divisionMs (float knob, double bpm) { return (float) (kDivisions[divisionIndex (knob)].beats * 60000.0 / std::max (20.0, bpm)); }

// exponential knob mapping 0..10 -> lo..hi
inline float expMap (float knob, float lo, float hi) { return lo * std::pow (hi / lo, clampf (knob, 0.0f, 10.0f) * 0.1f); }
inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

// ---------------------------------------------------------------- delay line (cubic Hermite read)
class DelayLine
{
public:
    void setMaxSamples (int n)
    {
        int size = 1;
        while (size < n + 4) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1;
        w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // delay in samples (>= 1), fractional
    float read (float d) const
    {
        d = clampf (d, 1.0f, (float) (mask - 3));
        const float rp = (float) w - d;
        int i = (int) std::floor (rp);
        const float f = rp - (float) i;
        const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }
    float readInt (int d) const { return at (w - d); }
    int capacity() const { return mask - 3; }

private:
    std::vector<float> buf { 0, 0, 0, 0, 0, 0, 0, 0 };
    int mask = 7, w = 0;
    float at (int i) const { return buf[(size_t) (i & mask)]; }
};

// ---------------------------------------------------------------- simple filters
struct OnePoleLP
{
    float a = 1, z = 0;
    void set (float hz, float sr) { a = 1.0f - std::exp (-2.0f * kPi * clampf (hz, 5.0f, 0.49f * sr) / sr); }
    float process (float x) { z += a * (x - z); return z; }
    void reset() { z = 0; }
};
struct OnePoleHP
{
    OnePoleLP lp;
    void set (float hz, float sr) { lp.set (hz, sr); }
    float process (float x) { return x - lp.process (x); }
    void reset() { lp.reset(); }
};

// RBJ biquad (TDF-II)
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
    void setCoefs (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }
    void lowpass (float f, float q, float sr)
    {
        const double w = 2.0 * 3.14159265358979 * clampf (f, 10.0f, 0.45f * sr) / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setCoefs ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highpass (float f, float q, float sr)
    {
        const double w = 2.0 * 3.14159265358979 * clampf (f, 10.0f, 0.45f * sr) / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setCoefs ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (float f, float q, float db, float sr)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * 3.14159265358979 * clampf (f, 10.0f, 0.45f * sr) / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setCoefs (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void shelf (bool high, float f, float db, float sr)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * 3.14159265358979 * clampf (f, 10.0f, 0.45f * sr) / sr;
        const double c = std::cos (w), s = std::sin (w), al = s / 2.0 * std::sqrt (2.0), sq = 2.0 * std::sqrt (A) * al;
        if (high)
            setCoefs (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
                      (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
        else
            setCoefs (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
                      (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
};

// Schroeder allpass with integer delay
class Allpass
{
public:
    void setMax (int n) { line.setMaxSamples (n); }
    void clear() { line.clear(); }
    float process (float x, int d, float g)
    {
        const float delayed = line.readInt (d);
        const float v = x + g * delayed;
        line.push (v);
        return delayed - g * v;
    }
    // modulated (fractional) version
    float processFrac (float x, float d, float g)
    {
        const float delayed = line.read (d);
        const float v = x + g * delayed;
        line.push (v);
        return delayed - g * v;
    }

private:
    DelayLine line;
};

struct SineLfo
{
    float ph = 0;
    float process (float hz, float sr)
    {
        ph += hz / sr;
        if (ph >= 1.0f) ph -= 1.0f;
        return std::sin (2.0f * kPi * ph);
    }
};

// equal-power dry/wet
inline void mixGains (float mix01, float& dry, float& wet)
{
    const float m = clampf (mix01, 0.0f, 1.0f);
    dry = std::cos (m * 0.5f * kPi);
    wet = std::sin (m * 0.5f * kPi);
}

// smoothed control value (per block target, per sample glide)
struct Glide
{
    float v = 0, c = 0.001f;
    bool init = false;
    void setTime (float sec, float sr) { c = 1.0f - std::exp (-1.0f / std::max (1.0f, sec * sr)); }
    float next (float target)
    {
        if (! init) { v = target; init = true; }
        v += (target - v) * c;
        return v;
    }
};
} // namespace libella::fx
