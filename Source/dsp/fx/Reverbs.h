// The three LIBELLA reverbs:
//   VintageReverb — classic digital hall/plate/room algorithms with 1970s / 1980s / Now colours
//   DirtyReverb   — modulated, saturated "dirty ambient hall" and a "distorted vibroverb"
//   ShimmerReverb — huge modulated space with pitch-shifted feedback
#pragma once
#include "Fdn.h"

namespace libella::fx
{
// ---------------------------------------------------------------- shared helpers
class Predelay
{
public:
    void prepare (float sampleRate, float maxMs) { sr = sampleRate; for (auto& l : line) l.setMaxSamples ((int) (sr * maxMs * 0.001f)); g.setTime (0.05f, sr); g.init = false; }
    // taps > 1: attack cluster (taps spread over attackMs with rising gains)
    void process (float inL, float inR, float ms, float attackMs, float& oL, float& oR)
    {
        line[0].push (inL); line[1].push (inR);
        const float d = g.next (std::max (1.0f, ms * 0.001f * sr));
        if (attackMs < 1.0f) { oL = line[0].read (d); oR = line[1].read (d); return; }
        oL = oR = 0.0f;
        const float step = attackMs * 0.001f * sr / 5.0f;
        for (int j = 0; j < 6; ++j)
        {
            const float w = (float) (j + 1) / 21.0f;
            oL += w * line[0].read (d + step * (float) j);
            oR += w * line[1].read (d + step * (float) j);
        }
        oL *= 2.0f; oR *= 2.0f;
    }
private:
    DelayLine line[2];
    Glide g;
    float sr = 48000.0f;
};

struct OutputEq
{
    Biquad hp[2], lp[2];
    void set (float lowHz, float highHz, float sr) { for (int c = 0; c < 2; ++c) { hp[c].highpass (lowHz, 0.7f, sr); lp[c].lowpass (highHz, 0.7f, sr); } }
    float process (int c, float x) { return lp[c].process (hp[c].process (x)); }
};

inline float predelayMs (float knob, bool sync, double bpm)
{
    return sync ? std::min (1000.0f, divisionMs (knob, bpm)) : 500.0f * (knob * 0.1f) * (knob * 0.1f);
}

// ================================================================ VINTAGE
class VintageReverb
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        pre.prepare (sr, 1200.0f);
        for (auto& d : diff) d.prepare (sr, 25.0f);
        fdn.prepare (sr, 200.0f);
    }

    struct Knobs { int mode = 3, color = 2; float mix = 3, predelay = 1; bool sync = false; float decay = 5, size = 6, attack = 3, ediff = 7, ldiff = 7,
                   modRate = 3, modDepth = 3, highCut = 7, lowCut = 1, bassMult = 5, bassX = 4, damp = 4; };

    void process (float* L, float* R, int n, double bpm, const Knobs& k)
    {
        static const float base[6][8] = {
            { 11.3f, 13.9f, 16.7f, 19.1f, 21.7f, 24.1f, 27.3f, 29.9f },  // room
            { 17.1f, 21.3f, 25.9f, 29.3f, 33.7f, 37.9f, 42.1f, 46.9f },  // chamber
            { 13.7f, 18.1f, 22.3f, 26.9f, 31.1f, 35.3f, 39.7f, 44.1f },  // plate
            { 29.7f, 37.1f, 43.9f, 51.7f, 59.3f, 67.1f, 74.9f, 83.3f },  // hall
            { 41.3f, 52.7f, 61.1f, 71.9f, 83.3f, 94.1f, 107.3f, 119.9f },// concert hall
            {  7.1f,  9.3f, 11.9f, 13.7f, 15.9f, 18.3f, 20.1f, 22.7f },  // ambience
        };
        const int mode = std::max (0, std::min (5, k.mode));
        const float sizeScale = 0.45f + k.size * 0.11f;
        Fdn8::Settings s;
        for (int i = 0; i < 8; ++i) s.lengthsMs[(size_t) i] = base[mode][i] * sizeScale;
        s.rt60 = expMap (k.decay, 0.2f, 20.0f);
        if (mode == 5) s.rt60 = std::min (s.rt60, 1.2f);
        if (mode == 0) s.rt60 = std::min (s.rt60, 6.0f);
        s.bassMult = expMap (k.bassMult, 0.25f, 4.0f);
        s.xoverHz = expMap (k.bassX, 50.0f, 2000.0f);
        const float colorCap = k.color == 0 ? 7000.0f : k.color == 1 ? 11000.0f : 20000.0f;
        const float colorMod = k.color == 0 ? 0.5f : k.color == 1 ? 1.3f : 1.0f;
        s.dampHz = std::min (colorCap, 20000.0f * std::pow (2.0f, -k.damp * 0.55f));
        s.innerDiff = k.ldiff * 0.06f * (mode == 2 ? 1.15f : 1.0f);
        s.modRateHz = expMap (k.modRate, 0.05f, 5.0f);
        s.modDepthMs = k.modDepth * 0.12f * colorMod;
        fdn.configure (s);
        eq.set (expMap (k.lowCut, 20.0f, 1000.0f), std::min (colorCap, expMap (k.highCut, 1000.0f, 20000.0f)), sr);
        const float ediffG = std::min (0.78f, k.ediff * 0.075f * (mode == 2 ? 1.05f : 1.0f));
        const float diffScale = sizeScale * (mode == 2 ? 1.4f : 1.0f);
        const float pdMs = predelayMs (k.predelay, k.sync, bpm);
        const float atkMs = k.attack * 12.0f;
        float dry, wet; mixGains (k.mix * 0.1f, dry, wet);

        for (int i = 0; i < n; ++i)
        {
            float pl, pr;
            pre.process (L[i], R[i], pdMs, atkMs, pl, pr);
            pl = diff[0].process (pl, diffScale, ediffG);
            pr = diff[1].process (pr, diffScale * 1.07f, ediffG);
            float ol, orr;
            fdn.process (pl, pr, ol, orr);
            L[i] = dry * L[i] + wet * eq.process (0, ol);
            R[i] = dry * R[i] + wet * eq.process (1, orr);
        }
    }

private:
    float sr = 48000.0f;
    Predelay pre;
    Diffuser diff[2];
    Fdn8 fdn;
    OutputEq eq;
};

// ================================================================ DIRTY
class DirtyReverb
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        pre.prepare (sr, 1200.0f);
        for (auto& d : diff) d.prepare (sr, 25.0f);
        for (auto& v : vib) v.setMaxSamples ((int) (sr * 0.03f));
        for (auto& a : spring) a.setMax ((int) (sr * 0.01f));
        fdn.prepare (sr, 220.0f);
    }

    struct Knobs { int style = 0; float mix = 3, delay = 3; bool sync = false; float fb = 6, width = 8, drive = 4, diffusion = 7, size = 6,
                   modRate = 4, modDepth = 4, warp = 3, highCut = 6, lowCut = 2; };

    void process (float* L, float* R, int n, double bpm, const Knobs& k)
    {
        static const float hall[8]   = { 31.1f, 39.7f, 47.3f, 55.9f, 63.1f, 71.3f, 79.9f, 89.1f };
        static const float springs[8] = { 23.0f, 29.0f, 31.0f, 37.0f, 41.0f, 43.0f, 47.0f, 53.0f };
        const bool vibro = k.style == 1;
        const float sizeScale = 0.5f + k.size * 0.11f;
        Fdn8::Settings s;
        for (int i = 0; i < 8; ++i) s.lengthsMs[(size_t) i] = (vibro ? springs[i] : hall[i]) * sizeScale;
        s.rt60 = std::min (25.0f, expMap (k.fb, 0.3f, 30.0f));
        s.bassMult = vibro ? 0.7f : 1.2f;
        s.xoverHz = 250.0f;
        s.dampHz = expMap (k.highCut, 1500.0f, 18000.0f);
        s.innerDiff = k.diffusion * 0.06f;
        // warp: slow, deep line modulation (tape-like wobble of the whole space)
        s.modRateHz = vibro ? 0.4f : expMap (k.modRate, 0.05f, 4.0f) * (1.0f - 0.5f * k.warp * 0.1f);
        s.modDepthMs = vibro ? 0.2f : (k.modDepth * 0.25f + k.warp * 0.35f);
        s.drive = k.drive * 0.35f;
        fdn.configure (s);
        eq.set (expMap (k.lowCut, 20.0f, 1000.0f), expMap (k.highCut, 1500.0f, 18000.0f), sr);
        const float diffG = std::min (0.78f, k.diffusion * 0.075f);
        const float pdMs = predelayMs (k.delay, k.sync, bpm);
        const float inDrive = 1.0f + k.drive * 0.6f;
        const float width = k.width * 0.1f;
        const float vibHz = expMap (k.modRate, 0.5f, 9.0f), vibMs = k.modDepth * 0.25f; // vibroverb vibrato
        float dry, wet; mixGains (k.mix * 0.1f, dry, wet);

        for (int i = 0; i < n; ++i)
        {
            float pl, pr;
            pre.process (L[i], R[i], pdMs, 0.0f, pl, pr);
            if (vibro)
            {
                // amp-style drive, then a dispersive "spring" chain
                pl = std::tanh (pl * inDrive) / inDrive;
                pr = std::tanh (pr * inDrive) / inDrive;
                for (int j = 0; j < 4; ++j)
                {
                    pl = spring[j].process (pl, (int) ((1.1f + 0.7f * (float) j) * 0.001f * sr), 0.62f);
                    pr = spring[j + 4].process (pr, (int) ((1.3f + 0.7f * (float) j) * 0.001f * sr), 0.62f);
                }
            }
            else
            {
                pl = diff[0].process (std::tanh (pl * (1.0f + k.drive * 0.15f)), sizeScale, diffG);
                pr = diff[1].process (std::tanh (pr * (1.0f + k.drive * 0.15f)), sizeScale * 1.09f, diffG);
            }
            float ol, orr;
            fdn.process (pl, pr, ol, orr);
            ol = eq.process (0, ol); orr = eq.process (1, orr);
            if (vibro)
            {
                vib[0].push (ol); vib[1].push (orr);
                const float m = std::sin (2.0f * kPi * vibPh);
                vibPh += vibHz / sr; if (vibPh >= 1) vibPh -= 1;
                const float d = (4.0f + vibMs * (1.0f + m)) * 0.001f * sr;
                ol = vib[0].read (d); orr = vib[1].read (d);
            }
            // width (mid/side)
            const float mid = 0.5f * (ol + orr), side = 0.5f * (ol - orr) * width;
            L[i] = dry * L[i] + wet * (mid + side);
            R[i] = dry * R[i] + wet * (mid - side);
        }
    }

private:
    float sr = 48000.0f;
    Predelay pre;
    Diffuser diff[2];
    Allpass spring[8];
    DelayLine vib[2];
    float vibPh = 0;
    Fdn8 fdn;
    OutputEq eq;
};

// ================================================================ SHIMMER
class PitchShifter
{
public:
    void prepare (float sampleRate) { sr = sampleRate; buf.setMaxSamples ((int) (sr * 0.12f)); }
    float process (float x, float ratio)
    {
        buf.push (x);
        const float win = 0.06f * sr;
        ph += (1.0f - ratio) / win;
        ph -= std::floor (ph);
        const float p2 = ph + 0.5f - std::floor (ph + 0.5f);
        const float a = buf.read (1.0f + ph * win), b = buf.read (1.0f + p2 * win);
        return a * std::sin (kPi * ph) + b * std::sin (kPi * p2);
    }
private:
    DelayLine buf;
    float sr = 48000.0f, ph = 0;
};

class ShimmerReverb
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        pre.prepare (sr, 1200.0f);
        for (auto& d : diff) d.prepare (sr, 30.0f);
        shifter.prepare (sr);
        fdn.prepare (sr, 260.0f);
        fbHp.reset(); fbLp.reset();
    }

    struct Knobs { float mix = 3, predelay = 1; bool sync = false; float size = 7, decay = 7, amount = 5; int pitch = 0;
                   float diffusion = 7, mod = 3, lowCut = 3, highCut = 6; };

    void process (float* L, float* R, int n, double bpm, const Knobs& k)
    {
        static const float base[8] = { 41.3f, 52.7f, 61.1f, 71.9f, 83.3f, 94.1f, 107.3f, 119.9f };
        static const float semis[6] = { 12.0f, 7.0f, 19.0f, 24.0f, -12.0f, 5.0f };
        const float sizeScale = 0.6f + k.size * 0.12f;
        Fdn8::Settings s;
        for (int i = 0; i < 8; ++i) s.lengthsMs[(size_t) i] = base[i] * sizeScale;
        s.rt60 = expMap (k.decay, 1.0f, 60.0f);
        s.bassMult = 0.8f;
        s.xoverHz = 300.0f;
        s.dampHz = expMap (k.highCut, 2000.0f, 18000.0f);
        s.innerDiff = k.diffusion * 0.06f;
        s.modRateHz = 0.35f;
        s.modDepthMs = k.mod * 0.15f;
        fdn.configure (s);
        fbHp.set (expMap (k.lowCut, 80.0f, 2000.0f), sr);
        fbLp.set (expMap (k.highCut, 2000.0f, 18000.0f), sr);
        eq.set (expMap (k.lowCut, 20.0f, 600.0f), expMap (k.highCut, 2000.0f, 18000.0f), sr);
        const float ratio = std::pow (2.0f, semis[std::max (0, std::min (5, k.pitch))] / 12.0f);
        const float amt = k.amount * 0.05f;  // 0..0.5
        const float diffG = std::min (0.78f, k.diffusion * 0.075f);
        const float pdMs = predelayMs (k.predelay, k.sync, bpm);
        float dry, wet; mixGains (k.mix * 0.1f, dry, wet);

        for (int i = 0; i < n; ++i)
        {
            float pl, pr;
            pre.process (L[i], R[i], pdMs, 0.0f, pl, pr);
            pl = diff[0].process (pl, sizeScale, diffG);
            pr = diff[1].process (pr, sizeScale * 1.05f, diffG);
            float shimmer = shifter.process (fbHp.process (fbLp.process (last)), ratio);
            shimmer = std::tanh (shimmer * amt * 1.5f) / 1.5f;
            float ol, orr;
            fdn.process (pl, pr, ol, orr, shimmer);
            last = 0.5f * (ol + orr);
            L[i] = dry * L[i] + wet * eq.process (0, ol);
            R[i] = dry * R[i] + wet * eq.process (1, orr);
        }
    }

private:
    float sr = 48000.0f;
    Predelay pre;
    Diffuser diff[2];
    PitchShifter shifter;
    OnePoleHP fbHp;
    OnePoleLP fbLp;
    Fdn8 fdn;
    OutputEq eq;
    float last = 0;
};
} // namespace libella::fx
