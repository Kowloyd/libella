// LIBELLA panel layout — single source of truth for the JUCE editor and the PNG preview
// (tools/render_gui_preview.py parses this file). Coordinates are in base pixels at 100 % size.
#pragma once

namespace libella::gui
{
constexpr int kBaseW = 1560;
constexpr int kBaseH = 600;
constexpr int kHeaderH = 60;
constexpr float kKnobR = 22.0f;        // knob cap radius
constexpr float kSwitchW = 30.0f, kSwitchH = 40.0f;

// header: fiftyONE3 logo (left), then the LIBELLA wordmark
constexpr float kLogoCx = 52.0f, kLogoTop = 5.0f, kLogoH = 31.0f;  // logo image, centred on kLogoCx
constexpr float kLogoTextBaseline = 52.0f, kLogoTextSize = 10.5f;  // "fifty" + bold "ONE" + superscript "3"
constexpr float kWordmarkX = 100.0f, kSubtitleX = 262.0f;

// header controls (x, y, w, h)
struct Box { float x, y, w, h; };
constexpr Box kPrevBtn   {  480, 14,  32, 34 };
constexpr Box kDisplay   {  520, 14, 320, 34 };
constexpr Box kNextBtn   {  848, 14,  32, 34 };
constexpr Box kSaveBtn   {  888, 14,  56, 34 };
constexpr Box kTabSynth  {  960, 16,  66, 30 };
constexpr Box kTabFx     { 1032, 16,  80, 30 };
constexpr Box kTabSetup  { 1118, 16,  70, 30 };
constexpr Box kSizeBox   { 1424, 16, 120, 30 };

enum class Kind { Knob, StepKnob, SilverKnob, Switch,
                  FxKnob,     // knob without 0/10 numbers (dense effects page)
                  FxChoice,   // stepped knob that shows the choice name
                  TimeKnob }; // ms, or note division when the section's SYNC is on

struct Section { const char* title; float x, y, w, h; bool libella; };
struct Control { const char* paramId; Kind kind; float x, y; const char* label; };

// LAYOUT-BEGIN
inline const Section kSections[] = {
    { "POLY-MOD",          20,  70, 340, 160, false },
    { "LFO",               20, 240, 340, 160, false },
    { "WHEEL-MOD",         20, 410, 340, 160, false },
    { "OSCILLATOR A",     375,  70, 460, 160, false },
    { "OSCILLATOR B",     375, 240, 460, 160, false },
    { "VOICE",            375, 410, 460, 160, true  },
    { "MIXER",            850,  70, 330, 160, false },
    { "FILTER",           850, 240, 330, 160, false },
    { "FILTER ENVELOPE",  850, 410, 330, 160, false },
    { "AMPLIFIER",       1195,  70, 345, 160, false },
    { "CHARACTER",       1195, 240, 345, 160, true  },
    { "MASTER",          1195, 410, 345, 160, false },
};

inline const Control kControls[] = {
    // POLY-MOD
    { "pm_fenv",     Kind::Knob,        65, 148, "FILT ENV" },
    { "pm_oscb",     Kind::Knob,       135, 148, "OSC B" },
    { "pm_freqa",    Kind::Switch,     210, 148, "FREQ A" },
    { "pm_pwa",      Kind::Switch,     258, 148, "PW A" },
    { "pm_filt",     Kind::Switch,     306, 148, "FILTER" },
    // LFO
    { "lfo_freq",    Kind::Knob,        65, 318, "FREQUENCY" },
    { "lfo_saw",     Kind::Switch,     210, 318, "SAW" },
    { "lfo_tri",     Kind::Switch,     258, 318, "TRI" },
    { "lfo_sqr",     Kind::Switch,     306, 318, "SQUARE" },
    // WHEEL-MOD
    { "wm_mix",      Kind::Knob,        55, 488, "LFO/NOISE" },
    { "wm_initial",  Kind::Knob,       113, 488, "INITIAL" },
    { "wm_freqa",    Kind::Switch,     162, 488, "FREQ A" },
    { "wm_freqb",    Kind::Switch,     202, 488, "FREQ B" },
    { "wm_pwa",      Kind::Switch,     242, 488, "PW A" },
    { "wm_pwb",      Kind::Switch,     282, 488, "PW B" },
    { "wm_filt",     Kind::Switch,     322, 488, "FILTER" },
    // OSCILLATOR A
    { "oscA_freq",   Kind::StepKnob,   430, 148, "FREQUENCY" },
    { "oscA_saw",    Kind::Switch,     505, 148, "SAW" },
    { "oscA_pulse",  Kind::Switch,     550, 148, "PULSE" },
    { "oscA_pw",     Kind::Knob,       630, 148, "PULSE WIDTH" },
    { "oscA_sync",   Kind::Switch,     710, 148, "SYNC" },
    // OSCILLATOR B
    { "oscB_freq",   Kind::StepKnob,   420, 318, "FREQUENCY" },
    { "oscB_fine",   Kind::Knob,       488, 318, "FINE" },
    { "oscB_saw",    Kind::Switch,     545, 318, "SAW" },
    { "oscB_tri",    Kind::Switch,     587, 318, "TRI" },
    { "oscB_pulse",  Kind::Switch,     629, 318, "PULSE" },
    { "oscB_pw",     Kind::Knob,       695, 318, "PULSE WIDTH" },
    { "oscB_lofreq", Kind::Switch,     760, 318, "LO FREQ" },
    { "oscB_kbd",    Kind::Switch,     803, 318, "KBD" },
    // VOICE
    { "glide",       Kind::Knob,       420, 488, "GLIDE" },
    { "unison",      Kind::Switch,     485, 488, "UNISON" },
    { "uni_detune",  Kind::Knob,       550, 488, "DETUNE" },
    { "polyphony",   Kind::StepKnob,   620, 488, "VOICES" },
    { "double",      Kind::Switch,     690, 488, "DOUBLE" },
    { "spread",      Kind::Knob,       760, 488, "SPREAD" },
    // MIXER
    { "mix_a",       Kind::Knob,       905, 148, "OSC A" },
    { "mix_b",       Kind::Knob,      1015, 148, "OSC B" },
    { "mix_noise",   Kind::Knob,      1125, 148, "NOISE" },
    // FILTER
    { "flt_cutoff",  Kind::Knob,       895, 318, "CUTOFF" },
    { "flt_res",     Kind::Knob,       965, 318, "RESONANCE" },
    { "flt_envamt",  Kind::Knob,      1035, 318, "ENV AMOUNT" },
    { "flt_kbd",     Kind::Switch,    1110, 318, "KBD" },
    // FILTER ENVELOPE
    { "flt_a",       Kind::Knob,       895, 488, "ATTACK" },
    { "flt_d",       Kind::Knob,       965, 488, "DECAY" },
    { "flt_s",       Kind::Knob,      1035, 488, "SUSTAIN" },
    { "flt_r",       Kind::Knob,      1105, 488, "RELEASE" },
    // AMPLIFIER
    { "amp_a",       Kind::Knob,      1240, 148, "ATTACK" },
    { "amp_d",       Kind::Knob,      1305, 148, "DECAY" },
    { "amp_s",       Kind::Knob,      1370, 148, "SUSTAIN" },
    { "amp_r",       Kind::Knob,      1435, 148, "RELEASE" },
    { "release",     Kind::Switch,    1500, 148, "RELEASE" },
    // CHARACTER (LIBELLA)
    { "drive",       Kind::Knob,      1240, 318, "DRIVE" },
    { "lofi",        Kind::Knob,      1305, 318, "LO-FI" },
    { "bell",        Kind::Knob,      1370, 318, "BELL" },
    { "vintage",     Kind::Knob,      1435, 318, "VINTAGE" },
    { "flt_model",   Kind::Switch,    1500, 318, "REV 1/2" },
    // MASTER
    { "vel_amp",     Kind::Knob,      1235, 488, "VEL AMP" },
    { "vel_filt",    Kind::Knob,      1297, 488, "VEL FILT" },
    { "bend_range",  Kind::StepKnob,  1359, 488, "BEND" },
    { "master_tune", Kind::SilverKnob,1421, 488, "TUNE" },
    { "volume",      Kind::SilverKnob,1490, 488, "VOLUME" },
};
// ---------------------------------------------------------------- EFFECTS page
inline const Section kFxSections[] = {
    { "SATURATION",        20,  70, 300, 240, true },
    { "TAPE ECHO",        335,  70, 430, 240, true },
    { "DIGITAL DELAY",    780,  70, 470, 240, true },
    { "TEMPO  /  MIDI",  1265,  70, 275, 240, false },
    { "VINTAGE VERB",      20, 320, 580, 240, true },
    { "DIRTY VERB",       615, 320, 520, 240, true },
    { "SHIMMER",         1150, 320, 390, 240, true },
};

inline const Control kFxControls[] = {
    // SATURATION
    { "sat_on",       Kind::Switch,     60, 138, "ON" },
    { "sat_mode",     Kind::FxChoice,  124, 138, "MODE" },
    { "sat_drive",    Kind::FxKnob,    188, 138, "DRIVE" },
    { "sat_tone",     Kind::FxKnob,    252, 138, "TONE" },
    { "sat_mix",      Kind::FxKnob,    124, 238, "MIX" },
    { "sat_out",      Kind::FxKnob,    188, 238, "OUTPUT" },
    // TAPE ECHO
    { "tape_on",      Kind::Switch,    380, 138, "ON" },
    { "tape_time",    Kind::TimeKnob,  444, 138, "TIME" },
    { "tape_sync",    Kind::Switch,    508, 138, "SYNC" },
    { "tape_heads",   Kind::FxChoice,  572, 138, "HEADS" },
    { "tape_fb",      Kind::FxKnob,    636, 138, "FEEDBACK" },
    { "tape_mix",     Kind::FxKnob,    700, 138, "MIX" },
    { "tape_rate",    Kind::FxKnob,    444, 238, "MOD RATE" },
    { "tape_depth",   Kind::FxKnob,    508, 238, "MOD DEPTH" },
    { "tape_chorus",  Kind::FxKnob,    572, 238, "CHORUS" },
    { "tape_tone",    Kind::FxKnob,    636, 238, "TONE" },
    { "tape_age",     Kind::FxKnob,    700, 238, "AGE" },
    // DIGITAL DELAY
    { "dly_on",       Kind::Switch,    825, 138, "ON" },
    { "dly_time",     Kind::TimeKnob,  889, 138, "TIME" },
    { "dly_sync",     Kind::Switch,    953, 138, "SYNC" },
    { "dly_fb",       Kind::FxKnob,   1017, 138, "FEEDBACK" },
    { "dly_mix",      Kind::FxKnob,   1081, 138, "MIX" },
    { "dly_pingpong", Kind::Switch,   1145, 138, "PING-PONG" },
    { "dly_rate",     Kind::FxKnob,    889, 238, "MOD RATE" },
    { "dly_depth",    Kind::FxKnob,    953, 238, "MOD DEPTH" },
    { "dly_lowcut",   Kind::FxKnob,   1017, 238, "LOW CUT" },
    { "dly_highcut",  Kind::FxKnob,   1081, 238, "HIGH CUT" },
    { "dly_diff",     Kind::FxKnob,   1145, 238, "DIFFUSION" },
    { "dly_color",    Kind::FxKnob,   1209, 238, "COLOR" },
    // VINTAGE VERB
    { "vv_on",        Kind::Switch,     55, 388, "ON" },
    { "vv_mode",      Kind::FxChoice,  119, 388, "MODE" },
    { "vv_color",     Kind::FxChoice,  183, 388, "COLOR" },
    { "vv_mix",       Kind::FxKnob,    247, 388, "MIX" },
    { "vv_predelay",  Kind::TimeKnob,  311, 388, "PREDELAY" },
    { "vv_sync",      Kind::Switch,    375, 388, "SYNC" },
    { "vv_decay",     Kind::FxKnob,    439, 388, "DECAY" },
    { "vv_size",      Kind::FxKnob,    503, 388, "SIZE" },
    { "vv_attack",    Kind::FxKnob,    567, 388, "ATTACK" },
    { "vv_ediff",     Kind::FxKnob,     55, 488, "EARLY DIFF" },
    { "vv_ldiff",     Kind::FxKnob,    119, 488, "LATE DIFF" },
    { "vv_modrate",   Kind::FxKnob,    183, 488, "MOD RATE" },
    { "vv_moddepth",  Kind::FxKnob,    247, 488, "MOD DEPTH" },
    { "vv_highcut",   Kind::FxKnob,    311, 488, "HIGH CUT" },
    { "vv_lowcut",    Kind::FxKnob,    375, 488, "LOW CUT" },
    { "vv_bassmult",  Kind::FxKnob,    439, 488, "BASS MULT" },
    { "vv_bassx",     Kind::FxKnob,    503, 488, "BASS XOVER" },
    { "vv_damp",      Kind::FxKnob,    567, 488, "DAMPING" },
    // DIRTY VERB
    { "dr_on",        Kind::Switch,    655, 388, "ON" },
    { "dr_style",     Kind::FxChoice,  719, 388, "STYLE" },
    { "dr_mix",       Kind::FxKnob,    783, 388, "MIX" },
    { "dr_delay",     Kind::TimeKnob,  847, 388, "DELAY" },
    { "dr_sync",      Kind::Switch,    911, 388, "SYNC" },
    { "dr_fb",        Kind::FxKnob,    975, 388, "FEEDBACK" },
    { "dr_width",     Kind::FxKnob,   1039, 388, "WIDTH" },
    { "dr_drive",     Kind::FxKnob,   1103, 388, "DRIVE" },
    { "dr_diff",      Kind::FxKnob,    655, 488, "DIFFUSION" },
    { "dr_size",      Kind::FxKnob,    719, 488, "SIZE" },
    { "dr_modrate",   Kind::FxKnob,    783, 488, "MOD RATE" },
    { "dr_moddepth",  Kind::FxKnob,    847, 488, "MOD DEPTH" },
    { "dr_warp",      Kind::FxKnob,    911, 488, "WARP" },
    { "dr_highcut",   Kind::FxKnob,    975, 488, "HIGH CUT" },
    { "dr_lowcut",    Kind::FxKnob,   1039, 488, "LOW CUT" },
    // SHIMMER
    { "sh_on",        Kind::Switch,   1190, 388, "ON" },
    { "sh_mix",       Kind::FxKnob,   1254, 388, "MIX" },
    { "sh_predelay",  Kind::TimeKnob, 1318, 388, "PREDELAY" },
    { "sh_sync",      Kind::Switch,   1382, 388, "SYNC" },
    { "sh_size",      Kind::FxKnob,   1446, 388, "SIZE" },
    { "sh_decay",     Kind::FxKnob,   1510, 388, "DECAY" },
    { "sh_amount",    Kind::FxKnob,   1190, 488, "SHIMMER" },
    { "sh_pitch",     Kind::FxChoice, 1254, 488, "PITCH" },
    { "sh_diff",      Kind::FxKnob,   1318, 488, "DIFFUSION" },
    { "sh_mod",       Kind::FxKnob,   1382, 488, "MOD" },
    { "sh_lowcut",    Kind::FxKnob,   1446, 488, "LOW CUT" },
    { "sh_highcut",   Kind::FxKnob,   1510, 488, "HIGH CUT" },
};

// ---------------------------------------------------------------- SETUP page
inline const Section kSetupSections[] = {
    { "SCALE MODE",       20,  70, 1000, 240, false },
    { "MIDI",           1035,  70,  505, 240, false },
    { "USER PRESETS",     20, 320,  760, 240, true  },
    { "ABOUT",           795, 320,  745, 240, false },
};

inline const Control kSetupControls[] = {
    { "tuning",       Kind::FxChoice,   60, 138, "TUNING" },
    { "scale_root",   Kind::FxChoice,  124, 138, "ROOT" },
    { "scale_c",      Kind::FxKnob,     60, 238, "C" },
    { "scale_cs",     Kind::FxKnob,    138, 238, "C#" },
    { "scale_d",      Kind::FxKnob,    216, 238, "D" },
    { "scale_ds",     Kind::FxKnob,    294, 238, "D#" },
    { "scale_e",      Kind::FxKnob,    372, 238, "E" },
    { "scale_f",      Kind::FxKnob,    450, 238, "F" },
    { "scale_fs",     Kind::FxKnob,    528, 238, "F#" },
    { "scale_g",      Kind::FxKnob,    606, 238, "G" },
    { "scale_gs",     Kind::FxKnob,    684, 238, "G#" },
    { "scale_a",      Kind::FxKnob,    762, 238, "A" },
    { "scale_as",     Kind::FxKnob,    840, 238, "A#" },
    { "scale_b",      Kind::FxKnob,    918, 238, "B" },
    { "midi_thru",    Kind::Switch,   1080, 138, "THRU" },
    { "clock_out",    Kind::Switch,   1144, 138, "CLOCK OUT" },
    { "tempo",        Kind::FxKnob,   1222, 138, "TEMPO" },
    { "pedal_mode",   Kind::FxChoice, 1300, 138, "PEDAL" },
};
// buttons inside the USER PRESETS section
constexpr Box kSavePresetBtn { 44, 470, 170, 34 };
constexpr Box kOpenFolderBtn { 228, 470, 170, 34 };

// time knob -> the SYNC switch it follows, and its range in ms when not synced
struct TimeLink { const char* timeId; const char* syncId; float msLo, msHi; bool squareLaw; };
inline const TimeLink kTimeLinks[] = {
    { "tape_time",   "tape_sync", 20.0f, 1200.0f, false },
    { "dly_time",    "dly_sync",  10.0f, 2000.0f, false },
    { "vv_predelay", "vv_sync",    0.0f,  500.0f, true  },
    { "dr_delay",    "dr_sync",    0.0f,  500.0f, true  },
    { "sh_predelay", "sh_sync",    0.0f,  500.0f, true  },
};
// LAYOUT-END

// colours (ARGB)
constexpr unsigned int kColBackground = 0xff2a2c2f;  // anthracite
constexpr unsigned int kColSection    = 0xff323539;
constexpr unsigned int kColSectionLib = 0xff34363c;
constexpr unsigned int kColLine       = 0xff4a4e54;
constexpr unsigned int kColText       = 0xffe7e2d7;  // warm off-white
constexpr unsigned int kColTextDim    = 0xff9da1a7;
constexpr unsigned int kColAccent     = 0xffe9a13b;  // amber LED
constexpr unsigned int kColLibella    = 0xff7fb8b0;  // muted teal for LIBELLA sections
constexpr unsigned int kColKnobCap    = 0xff16171a;
constexpr unsigned int kColWood1      = 0xff4a2f1f, kColWood2 = 0xff2e1c12;
} // namespace libella::gui
