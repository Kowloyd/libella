#include "SynthEngine.h"

namespace libella
{
namespace
{
inline float pattern (int i, int n) { return n <= 1 ? 0.0f : (float) i / (float) (n - 1) * 2.0f - 1.0f; }

inline float resonanceToK (float r)
{
    // original: self-oscillation from ~7 on the knob
    return r <= 7.0f ? 4.0f * r / 7.0f : 4.0f + (r - 7.0f) / 3.0f * 0.8f;
}
} // namespace

SynthEngine::SynthEngine()
{
    for (int i = 0; i < kMaxVoices; ++i)
    {
        voices[(size_t) i].rng.seed (0x1234567u + (uint32_t) i * 7919u);
        updateVoiceCharacter (voices[(size_t) i], i);
    }
    noiseRng.seed (0xBADC0DEu);
    cur = target;
}

void SynthEngine::prepare (double sampleRate, int /*maxBlockSize*/)
{
    sr = sampleRate;
    srOs = sampleRate * kOversample;
    osL.assign (kChunk * kOversample, 0.0f);
    osR.assign (kChunk * kOversample, 0.0f);
    lfoBuf.assign (kChunk * kOversample, 0.0f);
    pinkBuf.assign (kChunk * kOversample, 0.0f);

    const double chunkDur = kChunk / sr;
    smCoef = (float) (1.0 - std::exp (-chunkDur / 0.012));  // ~12 ms parameter smoothing
    driftCoef = (float) (1.0 - std::exp (-chunkDur / 0.8)); // slow analog drift

    for (auto& v : voices)
    {
        v.fenv.setRate ((float) srOs);
        v.aenv.setRate ((float) srOs);
        v.aenv.kill();
        v.fenv.kill();
        v.filter.reset();
        v.oscA.reset (v.rng.uni());
        v.oscB.reset (v.rng.uni());
        v.gate = false;
        v.note = -1;
    }
    held.clear();
    decL.reset();
    decR.reset();
    dcXL = dcYL = dcXR = dcYR = 0.0f;
    dcR1 = (float) std::exp (-2.0 * 3.14159265358979 * 5.0 / sr);
    cur = target;
}

void SynthEngine::updateVoiceCharacter (Voice& v, int /*index*/)
{
    auto gauss = [&v] { return 0.5f * (v.rng.bipolar() + v.rng.bipolar()); };
    v.offA = gauss();
    v.offB = gauss();
    v.offCut = gauss();
    v.envScale = gauss();
    v.driftTargetA = v.rng.bipolar();
    v.driftTargetB = v.rng.bipolar();
}

// size of the voice pool (Double mode uses two voices per note)
int SynthEngine::numVoices() const
{
    const int notes = (int) (cur[POLYPHONY] + 0.5f);
    const bool dbl = cur.on (DOUBLE) && ! unisonActive;
    return std::max (dbl ? 2 : 1, std::min (kMaxVoices, notes * (dbl ? 2 : 1)));
}

float SynthEngine::tunedNote (int note) const
{
    float custom[12];
    for (int i = 0; i < 12; ++i) custom[i] = cur[SCALE_C + i];
    return (float) note + tuningCents (note, (int) cur[TUNING], (int) cur[SCALE_ROOT], custom) * 0.01f;
}

int SynthEngine::activeVoiceCount() const
{
    int n = 0;
    for (auto& v : voices) n += v.active() ? 1 : 0;
    return n;
}

//==============================================================================
void SynthEngine::triggerVoice (Voice& v, int note, float vel, bool retrigger)
{
    const bool wasIdle = ! v.active();
    v.note = note;
    v.gate = true;
    v.sustained = false;
    v.velocity = vel;
    v.stamp = ++counter;
    v.targetPitch = tunedNote (note);

    const bool useGlide = unisonActive && cur[GLIDE] > 0.01f && ! wasIdle;
    if (! useGlide) v.pitch = v.targetPitch;

    if (retrigger || wasIdle)
    {
        v.fenv.gateOn();
        v.aenv.gateOn();
        v.bellEnv = cur[BELL] * 0.1f * vel * vel;
        v.bellPhase = 0.0f;
    }
}

void SynthEngine::releaseVoice (Voice& v)
{
    v.gate = false;
    v.sustained = false;
    v.fenv.gateOff();
    v.aenv.gateOff();
}

void SynthEngine::unisonUpdate (bool retrigger)
{
    if (held.empty()) return;
    const int lowest = *std::min_element (held.begin(), held.end());
    const int n = numVoices();
    for (int i = 0; i < n; ++i)
    {
        auto& v = voices[(size_t) i];
        v.layer = 0;
        if (retrigger)
            triggerVoice (v, lowest, v.velocity, true);
        else
        {
            v.note = lowest;
            v.targetPitch = tunedNote (lowest);
            if (cur[GLIDE] <= 0.01f) v.pitch = v.targetPitch;
        }
    }
}

void SynthEngine::noteOn (int note, float vel)
{
    vel = clampf (vel, 0.0f, 1.0f);

    if (unisonActive)
    {
        bool anyGate = false;
        for (int i = 0; i < numVoices(); ++i) anyGate |= voices[(size_t) i].gate;

        held.erase (std::remove (held.begin(), held.end(), note), held.end());
        held.push_back (note);

        if (! anyGate)
        {
            for (int i = 0; i < numVoices(); ++i) voices[(size_t) i].velocity = vel;
            unisonUpdate (true);
        }
        else
        {
            unisonUpdate (false); // lowest-note priority, legato
        }
        return;
    }

    const int n = numVoices();
    const bool dbl = cur.on (DOUBLE);

    // same key struck again -> same voice(s)
    int found = 0;
    for (int i = 0; i < n; ++i)
    {
        auto& v = voices[(size_t) i];
        if (v.note == note && v.active())
        {
            triggerVoice (v, note, vel, true);
            ++found;
        }
    }
    if (found >= (dbl ? 2 : 1)) return;

    if (! dbl)
    {
        Voice* v = allocateVoice();
        v->layer = 0;
        triggerVoice (*v, note, vel, true);
        return;
    }

    // Double: two takes, left and right
    for (int layer : { -1, 1 })
    {
        Voice* v = allocateVoice();
        v->layer = layer;
        triggerVoice (*v, note, vel, true);
    }
}

// earliest-used free voice, otherwise steal the earliest-used sounding voice
Voice* SynthEngine::allocateVoice()
{
    const int n = numVoices();
    Voice* best = nullptr;
    for (int i = 0; i < n; ++i)
    {
        auto& v = voices[(size_t) i];
        if (! v.gate && (best == nullptr || v.stamp < best->stamp)) best = &v;
    }
    if (best == nullptr)
        for (int i = 0; i < n; ++i)
        {
            auto& v = voices[(size_t) i];
            if (best == nullptr || v.stamp < best->stamp) best = &v;
        }
    return best;
}

void SynthEngine::noteOff (int note)
{
    const bool holdWithPedal = pedal && (int) target[PEDAL_MODE] == 0;

    if (unisonActive)
    {
        held.erase (std::remove (held.begin(), held.end(), note), held.end());
        if (held.empty())
        {
            for (auto& v : voices)
                if (v.gate)
                {
                    if (holdWithPedal) v.sustained = true;
                    else releaseVoice (v);
                }
        }
        else
            unisonUpdate (false);
        return;
    }

    for (auto& v : voices)
        if (v.gate && v.note == note)
        {
            if (holdWithPedal) v.sustained = true;
            else releaseVoice (v);
        }
}

void SynthEngine::sustainPedal (bool down)
{
    pedal = down;
    if (! down)
        for (auto& v : voices)
            if (v.sustained) releaseVoice (v);
}

void SynthEngine::allNotesOff()
{
    held.clear();
    for (auto& v : voices)
        if (v.gate) releaseVoice (v);
}

void SynthEngine::allSoundOff()
{
    held.clear();
    for (auto& v : voices)
    {
        v.gate = false;
        v.sustained = false;
        v.aenv.kill();
        v.fenv.kill();
        v.filter.reset();
    }
}

//==============================================================================
void SynthEngine::render (float* L, float* R, int n)
{
    for (int pos = 0; pos < n; pos += kChunk)
    {
        const int m = std::min (kChunk, n - pos);
        const int nOs = m * kOversample;

        // ---- control rate: parameter smoothing
        for (int i = 0; i < NUM_PARAMS; ++i)
        {
            if (kParams[i].type == PType::Float) cur[i] += (target[i] - cur[i]) * smCoef;
            else cur[i] = target[i];
        }
        bendSm += (bend - bendSm) * std::min (1.0f, smCoef * 2.0f);
        wheelSm += (wheel - wheelSm) * std::min (1.0f, smCoef * 2.0f);

        const bool uni = cur.on (UNISON);
        if (uni != unisonActive)
        {
            allNotesOff();
            unisonActive = uni;
        }

        // ---- global LFO + pink noise (wheel-mod sources)
        {
            const float hz = 0.04f * std::pow (1250.0f, cur[LFO_FREQ] * 0.1f); // 0.04 .. 50 Hz
            const float dt = (float) (hz / srOs);
            const bool s = cur.on (LFO_SAW), t = cur.on (LFO_TRI), q = cur.on (LFO_SQR);
            const int cnt = (int) s + (int) t + (int) q;
            const float norm = cnt > 0 ? 1.0f / (float) cnt : 0.0f;
            for (int j = 0; j < nOs; ++j)
            {
                lfoPhase += dt;
                if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
                float val = 0.0f;
                if (s) val += 2.0f * lfoPhase - 1.0f;
                if (t) val += 1.0f - 4.0f * std::fabs (lfoPhase - 0.5f);
                if (q) val += lfoPhase < 0.5f ? 1.0f : -1.0f;
                lfoBuf[(size_t) j] = val * norm;
                pinkBuf[(size_t) j] = 2.0f * pink.process (noiseRng.bipolar());
            }
        }

        // ---- Lo-Fi: tape wow (~0.55 Hz) + flutter (~6 Hz) + slow random drift, global like a tape
        {
            const float lofi = cur[LOFI] * 0.1f;
            const float dtc = (float) (m / sr);
            wowPhase += 0.55f * dtc;  if (wowPhase >= 1.0f) wowPhase -= 1.0f;
            flutPhase += 6.1f * dtc;  if (flutPhase >= 1.0f) flutPhase -= 1.0f;
            if (noiseRng.uni() < dtc * 1.2f) tapeRandTarget = noiseRng.bipolar();
            tapeRand += (tapeRandTarget - tapeRand) * (1.0f - std::exp (-dtc / 0.4f));
            tapeOffset = lofi * (0.14f * std::sin (2.0f * kPi * wowPhase)
                                 + 0.025f * std::sin (2.0f * kPi * flutPhase)
                                 + 0.08f * tapeRand); // semitones (max ~ +-25 cents)
        }

        std::fill (osL.begin(), osL.begin() + nOs, 0.0f);
        std::fill (osR.begin(), osR.begin() + nOs, 0.0f);

        for (auto& v : voices)
            if (v.active()) renderVoice (v, nOs);

        const float vol = cur[VOLUME] * 0.1f;
        const float gain = vol * vol * 0.4f;
        // Lo-Fi: tape head softens the highs (20 kHz -> ~4.5 kHz at 10)
        const float lofi = cur[LOFI] * 0.1f;
        const float lpFc = 20000.0f * std::exp2 (-2.15f * lofi);
        const float lpC = lofi > 0.001f ? 1.0f - std::exp (-2.0f * kPi * std::min (lpFc, (float) sr * 0.45f) / (float) sr) : 1.0f;
        for (int i = 0; i < m; ++i)
        {
            const float l = decL.process (osL[(size_t) (2 * i)], osL[(size_t) (2 * i + 1)]) * gain;
            const float r = decR.process (osR[(size_t) (2 * i)], osR[(size_t) (2 * i + 1)]) * gain;
            // output AC coupling (~5 Hz DC blocker), like the original's output stage
            const float yl = l - dcXL + dcR1 * dcYL;
            const float yr = r - dcXR + dcR1 * dcYR;
            dcXL = l; dcYL = yl; dcXR = r; dcYR = yr;
            lpL += (yl - lpL) * lpC;
            lpR += (yr - lpR) * lpC;
            L[pos + i] = lpL;
            R[pos + i] = lpR;
        }
    }
}

//==============================================================================
void SynthEngine::renderVoice (Voice& v, int nOs)
{
    const float fsOs = (float) srOs;
    const float vin = cur[VINTAGE] * 0.1f;
    const int vIndex = (int) (&v - voices.data());
    const int nv = numVoices();
    if (v.note >= 0) v.targetPitch = tunedNote (v.note); // live retuning (scale mode)

    // ---- slow analog drift
    const float newTargetChance = (float) (kChunk / sr) / 1.5f; // a new drift target every ~1.5 s
    if (v.rng.uni() < newTargetChance) v.driftTargetA = v.rng.bipolar();
    if (v.rng.uni() < newTargetChance) v.driftTargetB = v.rng.bipolar();
    v.driftA += (v.driftTargetA - v.driftA) * driftCoef;
    v.driftB += (v.driftTargetB - v.driftB) * driftCoef;

    // ---- envelopes
    const bool releaseOn = cur.on (RELEASE) || ((int) cur[PEDAL_MODE] == 1 && pedal);
    const float es = 1.0f + 0.10f * vin * v.envScale;
    v.fenv.setTimes (envKnobToSeconds (cur[FLT_A]) * es, envKnobToSeconds (cur[FLT_D]) * es,
                     cur[FLT_S] * 0.1f, releaseOn ? envKnobToSeconds (cur[FLT_R]) * es : 0.004f);
    v.aenv.setTimes (envKnobToSeconds (cur[AMP_A]) * es, envKnobToSeconds (cur[AMP_D]) * es,
                     cur[AMP_S] * 0.1f, releaseOn ? envKnobToSeconds (cur[AMP_R]) * es : 0.004f);

    // ---- pitch
    const bool dblActive = cur.on (DOUBLE) && ! unisonActive && v.layer != 0;
    float detune = 0.0f;
    if (unisonActive) detune = pattern (vIndex, nv) * cur[UNI_DETUNE] * 0.025f;  // up to +-25 cents
    else if (dblActive) detune = (float) v.layer * cur[UNI_DETUNE] * 0.0125f;    // up to +-12.5 cents
    const float baseOffset = bendSm * cur[BEND_RANGE] + cur[MASTER_TUNE] + detune + tapeOffset;
    const float cA = (v.offA * 6.0f + v.driftA * 2.5f) * vin * 0.01f; // semitones
    const float cB = (v.offB * 6.0f + v.driftB * 2.5f) * vin * 0.01f;
    const float semisA = cur[OSCA_FREQ];
    const float semisB = cur[OSCB_FREQ] + cur[OSCB_FINE] * 0.1f;
    const bool loB = cur.on (OSCB_LOFREQ), kbdB = cur.on (OSCB_KBD);
    const float loBaseHz = 0.4f * std::pow (75.0f, (cur[OSCB_FREQ] + 24.0f) / 48.0f) * std::exp2 (cur[OSCB_FINE] * 0.1f / 12.0f);

    float gcoef = 1.0f;
    if (unisonActive && cur[GLIDE] > 0.01f)
    {
        const float g = cur[GLIDE] * 0.1f;
        const float t = g * g * 2.0f;
        gcoef = 1.0f - std::exp (-3.0f / std::max (1.0f, t * fsOs));
    }

    // ---- wheel-mod
    const float w = clampf (wheelSm + cur[WM_INITIAL] * 0.1f, 0.0f, 1.0f);
    const float wmMix = cur[WM_MIX] * 0.1f;
    const float wFreq = 12.0f * w * w, wPw = 0.45f * w, wFilt = 4.0f * w;
    const bool wmFA = cur.on (WM_FREQA), wmFB = cur.on (WM_FREQB), wmPA = cur.on (WM_PWA), wmPB = cur.on (WM_PWB), wmF = cur.on (WM_FILT);

    // ---- poly-mod
    const float pmF = cur[PM_FENV] * 0.1f;
    const float pmB = (cur[PM_OSCB] * 0.1f) * (cur[PM_OSCB] * 0.1f);
    const bool pmFA = cur.on (PM_FREQA), pmPA = cur.on (PM_PWA), pmFl = cur.on (PM_FILT);

    // ---- oscillator shapes
    Oscillator::Shape shA, shB;
    shA.saw = cur.on (OSCA_SAW) ? 1.0f : 0.0f;
    shA.pulse = cur.on (OSCA_PULSE) ? 1.0f : 0.0f;
    shB.saw = cur.on (OSCB_SAW) ? 1.0f : 0.0f;
    shB.pulse = cur.on (OSCB_PULSE) ? 1.0f : 0.0f;
    shB.tri = cur.on (OSCB_TRI) ? 1.0f : 0.0f;
    const float pwA0 = cur[OSCA_PW] * 0.1f, pwB0 = cur[OSCB_PW] * 0.1f;
    const bool syncA = cur.on (OSCA_SYNC) && ! loB;

    // ---- mixer
    const float mA = cur[MIX_A] * 0.1f, mB = cur[MIX_B] * 0.1f, mN = cur[MIX_NOISE] * 0.1f;

    // ---- filter
    const float vf = cur[VEL_FILT] * 0.1f;
    const float vel = v.velocity;
    const float velEnv = 1.0f + vf * (vel * 1.5f - 0.75f);
    const float cutOct = cur[FLT_CUTOFF] + vf * (vel - 0.5f) * 2.0f + v.offCut * vin * 0.15f; // octaves above 20 Hz
    const float envOct = cur[FLT_ENVAMT] * 1.0f * velEnv; // 10 = full ~10-octave sweep
    const bool kbdF = cur.on (FLT_KBD);
    const float k = resonanceToK (cur[FLT_RES]);
    const int model = (int) cur[FLT_MODEL];
    const float maxFc = 0.42f * fsOs;

    // ---- amp
    const float va = cur[VEL_AMP] * 0.1f;
    const float velGain = (1.0f - va) + va * std::pow (vel, 1.3f);
    const float panPos = (dblActive ? (float) v.layer : pattern (vIndex, nv)) * cur[SPREAD] * 0.1f;

    // ---- drive: more level into the saturating filter input, more with harder playing
    const float driveGain = 1.0f + cur[DRIVE] * 0.3f * (0.35f + 0.65f * vel);
    const float driveComp = 1.0f / std::sqrt (driveGain);

    // ---- bell partial (3rd harmonic, ~110 ms decay), added after the filter
    const float bellDecay = std::exp (-1.0f / (0.11f * fsOs));
    const float gl = std::cos ((panPos + 1.0f) * 0.25f * kPi) * 1.41421356f;
    const float gr = std::sin ((panPos + 1.0f) * 0.25f * kPi) * 1.41421356f;

    for (int j = 0; j < nOs; ++j)
    {
        v.pitch += (v.targetPitch - v.pitch) * gcoef;
        const float wmSrc = ((1.0f - wmMix) * lfoBuf[(size_t) j] + wmMix * pinkBuf[(size_t) j]);
        const float fe = v.fenv.process();
        const float ae = v.aenv.process();
        const float base = v.pitch + baseOffset;

        // ---- OSC B
        float hzB;
        if (loB)
        {
            hzB = loBaseHz;
            if (kbdB) hzB *= std::exp2 ((base - 60.0f) / 12.0f);
            if (wmFB) hzB *= std::exp2 (wmSrc * wFreq / 12.0f);
        }
        else
        {
            float pB = (kbdB ? base : 36.0f) + semisB + cB; // keyboard off: drone as if at the lowest key
            if (wmFB) pB += wmSrc * wFreq;
            hzB = noteToHz (pB);
        }
        const float dtB = clampf (hzB / fsOs, 1.0e-8f, 0.45f);
        shB.pw = clampf (pwB0 + (wmPB ? wmSrc * wPw : 0.0f), 0.002f, 0.998f);
        float wrapB;
        const float bOut = v.oscB.process (dtB, shB, -1.0f, wrapB);

        // ---- poly-mod source
        const float pm = pmF * fe + pmB * bOut;

        // ---- OSC A
        float pA = base + semisA + cA;
        if (pmFA) pA += pm * 36.0f;
        if (wmFA) pA += wmSrc * wFreq;
        const float dtA = clampf (noteToHz (pA) / fsOs, 1.0e-8f, 0.45f);
        shA.pw = clampf (pwA0 + (pmPA ? pm * 0.5f : 0.0f) + (wmPA ? wmSrc * wPw : 0.0f), 0.002f, 0.998f);
        float wrapA;
        const float aOut = v.oscA.process (dtA, shA, (syncA && wrapB >= 0.0f) ? wrapB : -1.0f, wrapA);

        // ---- mixer
        // tiny analog noise floor (~ -80 dB): lets the filter self-oscillate and avoids denormals
        const float white = v.rng.bipolar();
        const float mix = 0.55f * driveGain * (mA * aOut + mB * bOut + mN * white) + 1.0e-4f * white;

        // ---- filter
        float oct = cutOct + envOct * fe;
        if (kbdF) oct += (v.pitch - 36.0f) / 12.0f; // tracking from the lowest key of the original (C2)
        if (pmFl) oct += pm * 6.0f;
        if (wmF) oct += wmSrc * wFilt;
        const float fc = clampf (20.0f * std::exp2 (oct), 8.0f, maxFc);
        const float g = std::tan (kPi * fc / fsOs);
        float y = v.filter.process (mix, g, k, model) * driveComp;

        if (v.bellEnv > 1.0e-5f)
        {
            v.bellPhase += clampf (noteToHz (base + 19.02f) / fsOs, 0.0f, 0.45f);
            if (v.bellPhase >= 1.0f) v.bellPhase -= 1.0f;
            y += 0.35f * v.bellEnv * std::sin (2.0f * kPi * v.bellPhase);
            v.bellEnv *= bellDecay;
        }

        const float out = y * ae * velGain;
        osL[(size_t) j] += out * gl;
        osR[(size_t) j] += out * gr;
    }
}
} // namespace libella
