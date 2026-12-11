// Analog-style ADSR (CEM3310 behaviour): RC curves, attack aims past full level,
// retriggers from the current level (no clicks when voices are reassigned).
#pragma once
#include "DspUtil.h"

namespace libella
{
class Envelope
{
public:
    enum Stage { Idle, Attack, Decay, Release };

    void setRate (float r) { rate = r; }

    void setTimes (float a, float d, float s, float r)
    {
        // attack: exponential towards 1.3, reaching 1.0 after 'a' seconds
        aCoef = 1.0f - std::exp (-1.4663f / std::max (1.0e-5f, a * rate));
        // decay / release: time constant = t / 3 (reaches ~5 % after t)
        dCoef = 1.0f - std::exp (-3.0f / std::max (1.0e-5f, d * rate));
        rCoef = 1.0f - std::exp (-3.0f / std::max (1.0e-5f, r * rate));
        sus = s;
    }

    void gateOn() { stage = Attack; }
    void gateOff() { if (stage != Idle) stage = Release; }
    void kill() { stage = Idle; v = 0.0f; }

    float process()
    {
        switch (stage)
        {
            case Attack:
                v += (1.3f - v) * aCoef;
                if (v >= 1.0f) { v = 1.0f; stage = Decay; }
                break;
            case Decay:
                v += (sus - v) * dCoef;
                break;
            case Release:
                v += (0.0f - v) * rCoef;
                if (v < 1.0e-5f) { v = 0.0f; stage = Idle; }
                break;
            case Idle: default: break;
        }
        return v;
    }

    bool isIdle() const { return stage == Idle; }
    Stage getStage() const { return stage; }
    float value() const { return v; }

private:
    Stage stage = Idle;
    float v = 0.0f, rate = 96000.0f;
    float aCoef = 1, dCoef = 1, rCoef = 1, sus = 1;
};
} // namespace libella
