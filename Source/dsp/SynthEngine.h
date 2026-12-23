// LIBELLA synth engine: 5-voice (1..16) Prophet-style polysynth core.
// Framework independent (no JUCE), so it can be unit-tested and reused.
#pragma once
#include "Params.h"
#include "Oscillator.h"
#include "Envelope.h"
#include "LadderFilter.h"
#include "Decimator.h"
#include <vector>
#include <array>

namespace libella
{
constexpr int kMaxVoices = 16;
constexpr int kOversample = 2;
constexpr int kChunk = 16; // control-rate update interval (base-rate samples)

struct Voice
{
    // assignment
    int note = -1;
    bool gate = false, sustained = false;
    float velocity = 1.0f;
    uint64_t stamp = 0;

    // pitch
    float pitch = 60.0f, targetPitch = 60.0f;

    // per-voice analog character
    float offA = 0, offB = 0, offCut = 0, envScale = 1, driftA = 0, driftB = 0, driftTargetA = 0, driftTargetB = 0;
    float detune = 0, pan = 0;
    int layer = 0;                 // Double mode: -1 = left take, +1 = right take, 0 = single
    float bellPhase = 0, bellEnv = 0;

    Oscillator oscA, oscB;
    Envelope fenv, aenv;
    LadderFilter filter;
    Rng rng;

    bool active() const { return ! aenv.isIdle(); }
};

class SynthEngine
{
public:
    SynthEngine();

    void prepare (double sampleRate, int maxBlockSize);
    void setParams (const SynthParams& p) { target = p; }

    // MIDI-level events (call between render() calls for sample accuracy)
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void pitchBend (float v) { bend = clampf (v, -1.0f, 1.0f); }   // -1..1
    void modWheel (float v) { wheel = clampf (v, 0.0f, 1.0f); }    // 0..1
    void sustainPedal (bool down);
    void allNotesOff();
    void allSoundOff();

    // Renders n samples (adds nothing, overwrites) into L and R.
    void render (float* L, float* R, int n);

    int activeVoiceCount() const;

private:
    double sr = 48000.0, srOs = 96000.0;
    SynthParams target, cur;
    std::array<Voice, kMaxVoices> voices;
    uint64_t counter = 0;

    float bend = 0, wheel = 0, bendSm = 0, wheelSm = 0;
    bool pedal = false;
    std::vector<int> held;        // held keys, in order (for unison)
    bool unisonActive = false;

    // global modulation
    float lfoPhase = 0;
    Rng noiseRng;
    Pink pink;
    float smCoef = 1;             // parameter smoothing per chunk
    float driftCoef = 0;

    Decimator2x decL, decR;
    float dcXL = 0, dcYL = 0, dcXR = 0, dcYR = 0, dcR1 = 0.999f;

    // Lo-Fi (tape instability)
    float wowPhase = 0, flutPhase = 0, tapeRand = 0, tapeRandTarget = 0, tapeOffset = 0;
    float lpL = 0, lpR = 0;

    Voice* allocateVoice();
    std::vector<float> osL, osR, lfoBuf, pinkBuf;

    int numVoices() const;
    float tunedNote (int note) const; // scale mode
    void triggerVoice (Voice& v, int note, float vel, bool retrigger);
    void releaseVoice (Voice& v);
    void unisonUpdate (bool retrigger);
    void updateVoiceCharacter (Voice& v, int index);
    void renderVoice (Voice& v, int nOs);
};
} // namespace libella
