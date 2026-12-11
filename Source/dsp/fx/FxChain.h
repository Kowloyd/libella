// LIBELLA master effects chain (insert order):
// Saturation > Tape Echo > Digital Delay > Vintage Verb > Dirty Verb > Shimmer
// Every block has its own on/off and mix. Nothing here adds latency.
#pragma once
#include "../Params.h"
#include "Saturator.h"
#include "TapeEcho.h"
#include "DigitalDelay.h"
#include "Reverbs.h"

namespace libella::fx
{
class FxChain
{
public:
    void prepare (double sampleRate)
    {
        const float sr = (float) sampleRate;
        sat.prepare (sr); tape.prepare (sr); delay.prepare (sr);
        vintage.prepare (sr); dirty.prepare (sr); shimmer.prepare (sr);
    }

    void process (float* L, float* R, int n, const SynthParams& target, double bpm)
    {
        // per-block smoothing of continuous controls (~15 ms), switches/choices change immediately
        for (int i = 0; i < NUM_PARAMS; ++i)
            sm[i] = (kParams[i].type == PType::Float && primed) ? sm[i] + (target[i] - sm[i]) * 0.35f : target[i];
        primed = true;
        const SynthParams& p = sm;

        if (p.on (SAT_ON))
            sat.process (L, R, n, (int) p[SAT_MODE], p[SAT_DRIVE], p[SAT_TONE], p[SAT_MIX], p[SAT_OUT]);
        if (p.on (TAPE_ON))
            tape.process (L, R, n, bpm, p[TAPE_TIME], p.on (TAPE_SYNC), (int) p[TAPE_HEADS], p[TAPE_FB], p[TAPE_MIX],
                          p[TAPE_RATE], p[TAPE_DEPTH], p[TAPE_CHORUS], p[TAPE_TONE], p[TAPE_AGE]);
        if (p.on (DLY_ON))
            delay.process (L, R, n, bpm, p[DLY_TIME], p.on (DLY_SYNC), p[DLY_FB], p[DLY_MIX], p.on (DLY_PINGPONG),
                           p[DLY_RATE], p[DLY_DEPTH], p[DLY_LOWCUT], p[DLY_HIGHCUT], p[DLY_DIFF], p[DLY_COLOR]);
        if (p.on (VV_ON))
        {
            VintageReverb::Knobs k;
            k.mode = (int) p[VV_MODE]; k.color = (int) p[VV_COLOR]; k.mix = p[VV_MIX]; k.predelay = p[VV_PREDELAY]; k.sync = p.on (VV_SYNC);
            k.decay = p[VV_DECAY]; k.size = p[VV_SIZE]; k.attack = p[VV_ATTACK]; k.ediff = p[VV_EDIFF]; k.ldiff = p[VV_LDIFF];
            k.modRate = p[VV_MODRATE]; k.modDepth = p[VV_MODDEPTH]; k.highCut = p[VV_HIGHCUT]; k.lowCut = p[VV_LOWCUT];
            k.bassMult = p[VV_BASSMULT]; k.bassX = p[VV_BASSX]; k.damp = p[VV_DAMP];
            vintage.process (L, R, n, bpm, k);
        }
        if (p.on (DR_ON))
        {
            DirtyReverb::Knobs k;
            k.style = (int) p[DR_STYLE]; k.mix = p[DR_MIX]; k.delay = p[DR_DELAY]; k.sync = p.on (DR_SYNC); k.fb = p[DR_FB];
            k.width = p[DR_WIDTH]; k.drive = p[DR_DRIVE]; k.diffusion = p[DR_DIFF]; k.size = p[DR_SIZE]; k.modRate = p[DR_MODRATE];
            k.modDepth = p[DR_MODDEPTH]; k.warp = p[DR_WARP]; k.highCut = p[DR_HIGHCUT]; k.lowCut = p[DR_LOWCUT];
            dirty.process (L, R, n, bpm, k);
        }
        if (p.on (SH_ON))
        {
            ShimmerReverb::Knobs k;
            k.mix = p[SH_MIX]; k.predelay = p[SH_PREDELAY]; k.sync = p.on (SH_SYNC); k.size = p[SH_SIZE]; k.decay = p[SH_DECAY];
            k.amount = p[SH_AMOUNT]; k.pitch = (int) p[SH_PITCH]; k.diffusion = p[SH_DIFF]; k.mod = p[SH_MOD];
            k.lowCut = p[SH_LOWCUT]; k.highCut = p[SH_HIGHCUT];
            shimmer.process (L, R, n, bpm, k);
        }
    }

private:
    SynthParams sm;
    bool primed = false;
    Saturator sat;
    TapeEcho tape;
    DigitalDelay delay;
    VintageReverb vintage;
    DirtyReverb dirty;
    ShimmerReverb shimmer;
};
} // namespace libella::fx
