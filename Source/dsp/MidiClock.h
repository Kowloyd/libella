// MIDI clock output (24 pulses per quarter note), framework independent so it can be tested.
//  - following the host: ticks are placed on the host's musical grid (ppq position), sample-accurate
//  - free running: an internal tempo (standalone, or a host without a transport)
#pragma once
#include <cmath>
#include <functional>

namespace libella
{
class MidiClockGen
{
public:
    // Calls emit(sampleOffset) for every tick that falls inside [0, numSamples) of a block that
    // starts at host position ppqStart (quarter notes).
    static void hostTicks (double ppqStart, double bpm, double sampleRate, int numSamples,
                           const std::function<void (int)>& emit)
    {
        if (bpm <= 0.0 || sampleRate <= 0.0) return;
        const double samplesPerTick = sampleRate * 60.0 / (bpm * 24.0);
        // start one tick early: a tick that rounds onto sample 0 of this block may lie just before ppqStart
        double tick = std::floor (ppqStart * 24.0);
        for (;;)
        {
            const double offset = (tick / 24.0 - ppqStart) * 24.0 * samplesPerTick;
            const int s = (int) std::floor (offset + 0.5);
            if (s >= numSamples) break;
            if (s >= 0) emit (s);
            tick += 1.0;
        }
    }

    // Free-running clock at an internal tempo; keeps its phase across blocks.
    void reset() { phase = 0.0; }
    void freeTicks (double bpm, double sampleRate, int numSamples, const std::function<void (int)>& emit)
    {
        if (bpm <= 0.0 || sampleRate <= 0.0) return;
        const double samplesPerTick = sampleRate * 60.0 / (bpm * 24.0);
        while (phase < (double) numSamples)
        {
            emit ((int) std::floor (phase));
            phase += samplesPerTick;
        }
        phase -= (double) numSamples;
    }

private:
    double phase = 0.0; // samples until the next tick
};
} // namespace libella
