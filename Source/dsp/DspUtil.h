#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace libella
{
constexpr float kPi = 3.14159265358979323846f;

inline float clampf (float x, float lo, float hi) { return std::min (hi, std::max (lo, x)); }

// Pade-style tanh approximation, accurate to ~1e-3 and smooth; saturates to +-1.
inline float fastTanh (float x)
{
    x = clampf (x, -4.97f, 4.97f);
    const float x2 = x * x;
    const float a = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
    const float b = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f));
    return a / b;
}

inline float noteToHz (float semis) { return 440.0f * std::exp2 ((semis - 69.0f) / 12.0f); }

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    void seed (uint32_t x) { s = x ? x : 0x9E3779B9u; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float bipolar() { return (float) ((int32_t) next()) * (1.0f / 2147483648.0f); } // -1..1
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }           // 0..1
};

// Paul Kellet's economy pink noise filter
struct Pink
{
    float b0 = 0, b1 = 0, b2 = 0;
    float process (float white)
    {
        b0 = 0.99765f * b0 + white * 0.0990460f;
        b1 = 0.96300f * b1 + white * 0.2965164f;
        b2 = 0.57000f * b2 + white * 1.0526913f;
        return (b0 + b1 + b2 + white * 0.1848f) * 0.25f;
    }
};

// One-pole smoother
struct Smooth
{
    float v = 0, c = 1;
    void setTime (float seconds, float rate) { c = 1.0f - std::exp (-1.0f / std::max (1.0e-6f, seconds * rate)); }
    float step (float target) { v += (target - v) * c; return v; }
};

// Original panel ADSR curve: 1 ms at 0, ~0.5 s at 5, ~30 s at 10 (exponential pot law).
inline float envKnobToSeconds (float k)
{
    const float x = clampf (k * 0.1f, 0.0f, 1.0f);
    return std::exp (-6.9078f + 14.551f * x - 4.242f * x * x);
}
} // namespace libella
