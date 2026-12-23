// LIBELLA — parameter table (single source of truth for the engine, the plugin and presets).
// Knob ranges follow the original panel: most knobs are 0..10.
#pragma once

namespace libella
{
enum class PType { Float, Bool, Int, Choice };

struct ParamDef
{
    const char* id;
    const char* name;
    PType type;
    float min, max, def;
    const char* choices; // '|' separated, only for Choice
};

enum P : int
{
    // ---- Oscillator A
    OSCA_FREQ, OSCA_SAW, OSCA_PULSE, OSCA_PW, OSCA_SYNC,
    // ---- Oscillator B
    OSCB_FREQ, OSCB_FINE, OSCB_SAW, OSCB_TRI, OSCB_PULSE, OSCB_PW, OSCB_LOFREQ, OSCB_KBD,
    // ---- Mixer
    MIX_A, MIX_B, MIX_NOISE,
    // ---- Filter
    FLT_CUTOFF, FLT_RES, FLT_ENVAMT, FLT_KBD, FLT_A, FLT_D, FLT_S, FLT_R,
    // ---- Amplifier
    AMP_A, AMP_D, AMP_S, AMP_R,
    // ---- Poly-Mod
    PM_FENV, PM_OSCB, PM_FREQA, PM_PWA, PM_FILT,
    // ---- LFO
    LFO_FREQ, LFO_SAW, LFO_TRI, LFO_SQR,
    // ---- Wheel-Mod
    WM_MIX, WM_FREQA, WM_FREQB, WM_PWA, WM_PWB, WM_FILT, WM_INITIAL,
    // ---- Misc (original panel)
    RELEASE, UNISON, GLIDE, MASTER_TUNE, VOLUME,
    // ---- LIBELLA extensions
    VEL_AMP, VEL_FILT, VINTAGE, FLT_MODEL, POLYPHONY, UNI_DETUNE, BEND_RANGE, PEDAL_MODE, SPREAD,
    DOUBLE, DRIVE, LOFI, BELL,
    // ---- Master effects
    SAT_ON, SAT_MODE, SAT_DRIVE, SAT_TONE, SAT_MIX, SAT_OUT,
    TAPE_ON, TAPE_TIME, TAPE_SYNC, TAPE_HEADS, TAPE_FB, TAPE_MIX, TAPE_RATE, TAPE_DEPTH, TAPE_CHORUS, TAPE_TONE, TAPE_AGE,
    DLY_ON, DLY_TIME, DLY_SYNC, DLY_FB, DLY_MIX, DLY_PINGPONG, DLY_RATE, DLY_DEPTH, DLY_LOWCUT, DLY_HIGHCUT, DLY_DIFF, DLY_COLOR,
    VV_ON, VV_MODE, VV_COLOR, VV_MIX, VV_PREDELAY, VV_SYNC, VV_DECAY, VV_SIZE, VV_ATTACK, VV_EDIFF, VV_LDIFF,
    VV_MODRATE, VV_MODDEPTH, VV_HIGHCUT, VV_LOWCUT, VV_BASSMULT, VV_BASSX, VV_DAMP,
    DR_ON, DR_STYLE, DR_MIX, DR_DELAY, DR_SYNC, DR_FB, DR_WIDTH, DR_DRIVE, DR_DIFF, DR_SIZE, DR_MODRATE, DR_MODDEPTH,
    DR_WARP, DR_HIGHCUT, DR_LOWCUT,
    SH_ON, SH_MIX, SH_PREDELAY, SH_SYNC, SH_SIZE, SH_DECAY, SH_AMOUNT, SH_PITCH, SH_DIFF, SH_MOD, SH_LOWCUT, SH_HIGHCUT,
    // ---- Setup (global: not changed by presets)
    TUNING, SCALE_ROOT, SCALE_C, SCALE_CS, SCALE_D, SCALE_DS, SCALE_E, SCALE_F, SCALE_FS, SCALE_G, SCALE_GS, SCALE_A,
    SCALE_AS, SCALE_B, MIDI_THRU, CLOCK_OUT, TEMPO,
    NUM_PARAMS
};

inline const ParamDef kParams[NUM_PARAMS] = {
    // id                name                       type          min    max    def    choices
    { "oscA_freq",     "Osc A Frequency",          PType::Int,   -24,   24,    0,     nullptr },
    { "oscA_saw",      "Osc A Saw",                PType::Bool,   0,    1,     1,     nullptr },
    { "oscA_pulse",    "Osc A Pulse",              PType::Bool,   0,    1,     0,     nullptr },
    { "oscA_pw",       "Osc A Pulse Width",        PType::Float,  0,    10,    5,     nullptr },
    { "oscA_sync",     "Osc A Sync",               PType::Bool,   0,    1,     0,     nullptr },

    { "oscB_freq",     "Osc B Frequency",          PType::Int,   -24,   24,    0,     nullptr },
    { "oscB_fine",     "Osc B Fine",               PType::Float,  0,    10,    0,     nullptr },
    { "oscB_saw",      "Osc B Saw",                PType::Bool,   0,    1,     1,     nullptr },
    { "oscB_tri",      "Osc B Triangle",           PType::Bool,   0,    1,     0,     nullptr },
    { "oscB_pulse",    "Osc B Pulse",              PType::Bool,   0,    1,     0,     nullptr },
    { "oscB_pw",       "Osc B Pulse Width",        PType::Float,  0,    10,    5,     nullptr },
    { "oscB_lofreq",   "Osc B Lo Freq",            PType::Bool,   0,    1,     0,     nullptr },
    { "oscB_kbd",      "Osc B Keyboard",           PType::Bool,   0,    1,     1,     nullptr },

    { "mix_a",         "Mixer Osc A",              PType::Float,  0,    10,    8,     nullptr },
    { "mix_b",         "Mixer Osc B",              PType::Float,  0,    10,    6,     nullptr },
    { "mix_noise",     "Mixer Noise",              PType::Float,  0,    10,    0,     nullptr },

    { "flt_cutoff",    "Filter Cutoff",            PType::Float,  0,    10,    6,     nullptr },
    { "flt_res",       "Filter Resonance",         PType::Float,  0,    10,    1,     nullptr },
    { "flt_envamt",    "Filter Envelope Amount",   PType::Float,  0,    10,    3,     nullptr },
    { "flt_kbd",       "Filter Keyboard",          PType::Bool,   0,    1,     1,     nullptr },
    { "flt_a",         "Filter Attack",            PType::Float,  0,    10,    0,     nullptr },
    { "flt_d",         "Filter Decay",             PType::Float,  0,    10,    5,     nullptr },
    { "flt_s",         "Filter Sustain",           PType::Float,  0,    10,    4,     nullptr },
    { "flt_r",         "Filter Release",           PType::Float,  0,    10,    4,     nullptr },

    { "amp_a",         "Amp Attack",               PType::Float,  0,    10,    0,     nullptr },
    { "amp_d",         "Amp Decay",                PType::Float,  0,    10,    5,     nullptr },
    { "amp_s",         "Amp Sustain",              PType::Float,  0,    10,    10,    nullptr },
    { "amp_r",         "Amp Release",              PType::Float,  0,    10,    4,     nullptr },

    { "pm_fenv",       "Poly-Mod Filter Env",      PType::Float,  0,    10,    0,     nullptr },
    { "pm_oscb",       "Poly-Mod Osc B",           PType::Float,  0,    10,    0,     nullptr },
    { "pm_freqa",      "Poly-Mod -> Freq A",       PType::Bool,   0,    1,     0,     nullptr },
    { "pm_pwa",        "Poly-Mod -> PW A",         PType::Bool,   0,    1,     0,     nullptr },
    { "pm_filt",       "Poly-Mod -> Filter",       PType::Bool,   0,    1,     0,     nullptr },

    { "lfo_freq",      "LFO Frequency",            PType::Float,  0,    10,    5,     nullptr },
    { "lfo_saw",       "LFO Saw",                  PType::Bool,   0,    1,     0,     nullptr },
    { "lfo_tri",       "LFO Triangle",             PType::Bool,   0,    1,     1,     nullptr },
    { "lfo_sqr",       "LFO Square",               PType::Bool,   0,    1,     0,     nullptr },

    { "wm_mix",        "Wheel-Mod Source Mix",     PType::Float,  0,    10,    0,     nullptr },
    { "wm_freqa",      "Wheel-Mod -> Freq A",      PType::Bool,   0,    1,     1,     nullptr },
    { "wm_freqb",      "Wheel-Mod -> Freq B",      PType::Bool,   0,    1,     1,     nullptr },
    { "wm_pwa",        "Wheel-Mod -> PW A",        PType::Bool,   0,    1,     0,     nullptr },
    { "wm_pwb",        "Wheel-Mod -> PW B",        PType::Bool,   0,    1,     0,     nullptr },
    { "wm_filt",       "Wheel-Mod -> Filter",      PType::Bool,   0,    1,     0,     nullptr },
    { "wm_initial",    "Wheel-Mod Initial Amount", PType::Float,  0,    10,    0,     nullptr },

    { "release",       "Release",                  PType::Bool,   0,    1,     1,     nullptr },
    { "unison",        "Unison",                   PType::Bool,   0,    1,     0,     nullptr },
    { "glide",         "Glide",                    PType::Float,  0,    10,    0,     nullptr },
    { "master_tune",   "Master Tune",              PType::Float, -1,    1,     0,     nullptr },
    { "volume",        "Volume",                   PType::Float,  0,    10,    7,     nullptr },

    { "vel_amp",       "Velocity -> Amp",          PType::Float,  0,    10,    0,     nullptr },
    { "vel_filt",      "Velocity -> Filter",       PType::Float,  0,    10,    0,     nullptr },
    { "vintage",       "Vintage",                  PType::Float,  0,    10,    3,     nullptr },
    { "flt_model",     "Filter Model",             PType::Choice, 0,    1,     0,     "Rev3 (CEM3320)|Rev1/2 (SSM2040)" },
    { "polyphony",     "Voices",                   PType::Int,    1,    16,    5,     nullptr },
    { "uni_detune",    "Unison Detune",            PType::Float,  0,    10,    2,     nullptr },
    { "bend_range",    "Pitch Bend Range",         PType::Int,    1,    12,    2,     nullptr },
    { "pedal_mode",    "Pedal Mode",               PType::Choice, 0,    1,     0,     "Sustain|Release (Prophet)" },
    { "spread",        "Stereo Spread",            PType::Float,  0,    10,    0,     nullptr },
    // double-tracking: every note plays two voices, panned by Spread, detuned by Unison Detune
    { "double",        "Double",                   PType::Bool,   0,    1,     0,     nullptr },
    // filter-input drive, grows with velocity (harder playing = dirtier)
    { "drive",         "Drive",                    PType::Float,  0,    10,    0,     nullptr },
    // tape instability: pitch wow/flutter + softened highs
    { "lofi",          "Lo-Fi",                    PType::Float,  0,    10,    0,     nullptr },
    // velocity-dependent bell partial on the attack (hint of an electric-piano tine)
    { "bell",          "Bell",                     PType::Float,  0,    10,    0,     nullptr },

    // ===== MASTER EFFECTS (chain: Saturation > Tape Echo > Digital Delay > Vintage > Dirty > Shimmer)
    { "sat_on",        "Saturation On",            PType::Bool,   0,    1,     0,     nullptr },
    { "sat_mode",      "Saturation Mode",          PType::Choice, 0,    2,     0,     "Tape|Tube|Distortion" },
    { "sat_drive",     "Saturation Drive",         PType::Float,  0,    10,    3,     nullptr },
    { "sat_tone",      "Saturation Tone",          PType::Float,  0,    10,    5,     nullptr },
    { "sat_mix",       "Saturation Mix",           PType::Float,  0,    10,    10,    nullptr },
    { "sat_out",       "Saturation Output",        PType::Float,  0,    10,    5,     nullptr },

    { "tape_on",       "Tape Echo On",             PType::Bool,   0,    1,     0,     nullptr },
    { "tape_time",     "Tape Echo Time",           PType::Float,  0,    10,    6,     nullptr },
    { "tape_sync",     "Tape Echo Sync",           PType::Bool,   0,    1,     1,     nullptr },
    { "tape_heads",    "Tape Echo Heads",          PType::Choice, 0,    6,     0,     "1|2|3|1+2|2+3|1+3|1+2+3" },
    { "tape_fb",       "Tape Echo Feedback",       PType::Float,  0,    10,    4,     nullptr },
    { "tape_mix",      "Tape Echo Mix",            PType::Float,  0,    10,    3,     nullptr },
    { "tape_rate",     "Tape Echo Mod Rate",       PType::Float,  0,    10,    4,     nullptr },
    { "tape_depth",    "Tape Echo Mod Depth",      PType::Float,  0,    10,    3,     nullptr },
    { "tape_chorus",   "Tape Echo Chorus",         PType::Float,  0,    10,    0,     nullptr },
    { "tape_tone",     "Tape Echo Tone",           PType::Float,  0,    10,    5,     nullptr },
    { "tape_age",      "Tape Echo Age",            PType::Float,  0,    10,    3,     nullptr },

    { "dly_on",        "Delay On",                 PType::Bool,   0,    1,     0,     nullptr },
    { "dly_time",      "Delay Time",               PType::Float,  0,    10,    7,     nullptr },
    { "dly_sync",      "Delay Sync",               PType::Bool,   0,    1,     1,     nullptr },
    { "dly_fb",        "Delay Feedback",           PType::Float,  0,    10,    4,     nullptr },
    { "dly_mix",       "Delay Mix",                PType::Float,  0,    10,    3,     nullptr },
    { "dly_pingpong",  "Delay Ping-Pong",          PType::Bool,   0,    1,     0,     nullptr },
    { "dly_rate",      "Delay Mod Rate",           PType::Float,  0,    10,    3,     nullptr },
    { "dly_depth",     "Delay Mod Depth",          PType::Float,  0,    10,    1,     nullptr },
    { "dly_lowcut",    "Delay Low Cut",            PType::Float,  0,    10,    2,     nullptr },
    { "dly_highcut",   "Delay High Cut",           PType::Float,  0,    10,    7,     nullptr },
    { "dly_diff",      "Delay Diffusion",          PType::Float,  0,    10,    0,     nullptr },
    { "dly_color",     "Delay Color",              PType::Float,  0,    10,    3,     nullptr },

    { "vv_on",         "Vintage Verb On",          PType::Bool,   0,    1,     0,     nullptr },
    { "vv_mode",       "Vintage Verb Mode",        PType::Choice, 0,    5,     3,     "Room|Chamber|Plate|Hall|Concert Hall|Ambience" },
    { "vv_color",      "Vintage Verb Color",       PType::Choice, 0,    2,     2,     "1970s|1980s|Now" },
    { "vv_mix",        "Vintage Verb Mix",         PType::Float,  0,    10,    3,     nullptr },
    { "vv_predelay",   "Vintage Verb Predelay",    PType::Float,  0,    10,    1,     nullptr },
    { "vv_sync",       "Vintage Verb Sync",        PType::Bool,   0,    1,     0,     nullptr },
    { "vv_decay",      "Vintage Verb Decay",       PType::Float,  0,    10,    5,     nullptr },
    { "vv_size",       "Vintage Verb Size",        PType::Float,  0,    10,    6,     nullptr },
    { "vv_attack",     "Vintage Verb Attack",      PType::Float,  0,    10,    3,     nullptr },
    { "vv_ediff",      "Vintage Verb Early Diffusion", PType::Float, 0, 10,    7,     nullptr },
    { "vv_ldiff",      "Vintage Verb Late Diffusion",  PType::Float, 0, 10,    7,     nullptr },
    { "vv_modrate",    "Vintage Verb Mod Rate",    PType::Float,  0,    10,    3,     nullptr },
    { "vv_moddepth",   "Vintage Verb Mod Depth",   PType::Float,  0,    10,    3,     nullptr },
    { "vv_highcut",    "Vintage Verb High Cut",    PType::Float,  0,    10,    7,     nullptr },
    { "vv_lowcut",     "Vintage Verb Low Cut",     PType::Float,  0,    10,    1,     nullptr },
    { "vv_bassmult",   "Vintage Verb Bass Mult",   PType::Float,  0,    10,    5,     nullptr },
    { "vv_bassx",      "Vintage Verb Bass Xover",  PType::Float,  0,    10,    4,     nullptr },
    { "vv_damp",       "Vintage Verb Damping",     PType::Float,  0,    10,    4,     nullptr },

    { "dr_on",         "Dirty Verb On",            PType::Bool,   0,    1,     0,     nullptr },
    { "dr_style",      "Dirty Verb Style",         PType::Choice, 0,    1,     0,     "Dirty Ambient Hall|Distorted Vibroverb" },
    { "dr_mix",        "Dirty Verb Mix",           PType::Float,  0,    10,    3,     nullptr },
    { "dr_delay",      "Dirty Verb Delay",         PType::Float,  0,    10,    3,     nullptr },
    { "dr_sync",       "Dirty Verb Sync",          PType::Bool,   0,    1,     0,     nullptr },
    { "dr_fb",         "Dirty Verb Feedback",      PType::Float,  0,    10,    6,     nullptr },
    { "dr_width",      "Dirty Verb Width",         PType::Float,  0,    10,    8,     nullptr },
    { "dr_drive",      "Dirty Verb Drive",         PType::Float,  0,    10,    4,     nullptr },
    { "dr_diff",       "Dirty Verb Diffusion",     PType::Float,  0,    10,    7,     nullptr },
    { "dr_size",       "Dirty Verb Size",          PType::Float,  0,    10,    6,     nullptr },
    { "dr_modrate",    "Dirty Verb Mod Rate",      PType::Float,  0,    10,    4,     nullptr },
    { "dr_moddepth",   "Dirty Verb Mod Depth",     PType::Float,  0,    10,    4,     nullptr },
    { "dr_warp",       "Dirty Verb Warp",          PType::Float,  0,    10,    3,     nullptr },
    { "dr_highcut",    "Dirty Verb High Cut",      PType::Float,  0,    10,    6,     nullptr },
    { "dr_lowcut",     "Dirty Verb Low Cut",       PType::Float,  0,    10,    2,     nullptr },

    { "sh_on",         "Shimmer On",               PType::Bool,   0,    1,     0,     nullptr },
    { "sh_mix",        "Shimmer Mix",              PType::Float,  0,    10,    3,     nullptr },
    { "sh_predelay",   "Shimmer Predelay",         PType::Float,  0,    10,    1,     nullptr },
    { "sh_sync",       "Shimmer Sync",             PType::Bool,   0,    1,     0,     nullptr },
    { "sh_size",       "Shimmer Size",             PType::Float,  0,    10,    7,     nullptr },
    { "sh_decay",      "Shimmer Decay",            PType::Float,  0,    10,    7,     nullptr },
    { "sh_amount",     "Shimmer Amount",           PType::Float,  0,    10,    5,     nullptr },
    { "sh_pitch",      "Shimmer Pitch",            PType::Choice, 0,    5,     0,     "+12|+7|+19|+24|-12|+5" },
    { "sh_diff",       "Shimmer Diffusion",        PType::Float,  0,    10,    7,     nullptr },
    { "sh_mod",        "Shimmer Mod",              PType::Float,  0,    10,    3,     nullptr },
    { "sh_lowcut",     "Shimmer Low Cut",          PType::Float,  0,    10,    3,     nullptr },
    { "sh_highcut",    "Shimmer High Cut",         PType::Float,  0,    10,    6,     nullptr },

    // ===== SETUP (global settings: presets do not change them)
    // scale mode, as on the original: retune the 12 notes of the octave
    { "tuning",        "Tuning",                   PType::Choice, 0,    5,     0,     "Equal|Just|Pythagorean|Werckmeister III|Meantone 1/4|Custom" },
    { "scale_root",    "Tuning Root",              PType::Choice, 0,    11,    0,     "C|C#|D|D#|E|F|F#|G|G#|A|A#|B" },
    { "scale_c",       "Custom Tuning C",          PType::Float, -100,  100,   0,     nullptr },
    { "scale_cs",      "Custom Tuning C#",         PType::Float, -100,  100,   0,     nullptr },
    { "scale_d",       "Custom Tuning D",          PType::Float, -100,  100,   0,     nullptr },
    { "scale_ds",      "Custom Tuning D#",         PType::Float, -100,  100,   0,     nullptr },
    { "scale_e",       "Custom Tuning E",          PType::Float, -100,  100,   0,     nullptr },
    { "scale_f",       "Custom Tuning F",          PType::Float, -100,  100,   0,     nullptr },
    { "scale_fs",      "Custom Tuning F#",         PType::Float, -100,  100,   0,     nullptr },
    { "scale_g",       "Custom Tuning G",          PType::Float, -100,  100,   0,     nullptr },
    { "scale_gs",      "Custom Tuning G#",         PType::Float, -100,  100,   0,     nullptr },
    { "scale_a",       "Custom Tuning A",          PType::Float, -100,  100,   0,     nullptr },
    { "scale_as",      "Custom Tuning A#",         PType::Float, -100,  100,   0,     nullptr },
    { "scale_b",       "Custom Tuning B",          PType::Float, -100,  100,   0,     nullptr },
    { "midi_thru",     "MIDI Thru",                PType::Bool,   0,    1,     1,     nullptr },
    { "clock_out",     "MIDI Clock Out",           PType::Bool,   0,    1,     0,     nullptr },
    { "tempo",         "Standalone Tempo",         PType::Float,  40,   240,   120,   nullptr },
};

// Global settings that a preset change must leave alone.
inline bool isGlobalParam (int i)
{
    return (i >= TUNING && i <= TEMPO) || i == PEDAL_MODE;
}

// Scale mode: cents offset of a MIDI note. Tables are relative to the root key;
// "Custom" uses the 12 knobs (absolute note names, C..B).
inline float tuningCents (int note, int tuning, int root, const float* custom12)
{
    static const float tables[5][12] = {
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },                                                          // equal
        { 0, 11.73f, 3.91f, 15.64f, -13.69f, -1.96f, -9.78f, 1.96f, 13.69f, -15.64f, -3.91f, -11.73f },    // just (5-limit)
        { 0, 13.69f, 3.91f, -5.87f, 7.82f, -1.96f, 11.73f, 1.96f, 15.64f, 5.87f, -3.91f, 9.78f },          // pythagorean
        { 0, -9.78f, -7.82f, -5.87f, -9.78f, -1.96f, -11.73f, -3.91f, -7.82f, -11.73f, -3.91f, -7.82f },  // werckmeister III
        { 0, -24.0f, -6.84f, 10.26f, -13.69f, 3.42f, -20.53f, -3.42f, -27.37f, -10.26f, 6.84f, -17.11f },  // 1/4-comma meantone
    };
    if (tuning <= 0) return 0.0f;
    if (tuning >= 5) return custom12[((note % 12) + 12) % 12];
    const int degree = (((note - root) % 12) + 12) % 12;
    return tables[tuning][degree];
}

struct SynthParams
{
    float v[NUM_PARAMS];
    SynthParams() { for (int i = 0; i < NUM_PARAMS; ++i) v[i] = kParams[i].def; }
    float operator[] (int i) const { return v[i]; }
    float& operator[] (int i) { return v[i]; }
    bool on (int i) const { return v[i] > 0.5f; }
};
} // namespace libella
