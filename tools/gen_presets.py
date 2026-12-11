"""Generates Source/dsp/Presets.h: Libella presets, File 1 transcribed from the original patch
diagrams (' + __import__('os').path.join(__import__('os').path.dirname(__file__), 'factory_file1_extracted.json') + ' + oscillator pitches from the manual text), and Files 2-3
as interpretations from the program names (the manual has no diagrams for them)."""
import json, os

HERE = os.path.dirname(os.path.abspath(__file__))
ext = json.load(open(os.path.join(HERE, 'factory_file1_extracted.json')))

# ---------------------------------------------------------------- File 1 (from diagrams)
F1 = [  # name, page, oscA "up" semitones, oscB "up" semitones (None = LF mode: use knob)
 ("Brass",51,12,24),("Low Strings",52,12,12),("Muted Clavinet",53,12,12),("Percussive Electric Piano",54,19,24),
 ("Flutes",55,36,None),("Harpsichord",56,24,36),("Sync I",57,15,12),("Percussive Organ",58,43,12),
 ("Unison Glide w/ Resonance",59,24,12),("Harmonium",60,24,24),("Organ w/ Resonance",61,24,24),("Toy Piano",62,36,36),
 ("Trumpet/Flute",63,24,None),("Filter Mod",64,24,24),("Reed Organ",65,40,24),("Bass in Fifths",66,12,19),
 ("Pipe Organ Flutes",67,36,36),("Sync II",68,12,12),("Electric Piano I",69,24,24),("High Strings",70,36,36),
 ("Octave Sawteeth",71,12,24),("Release Repeat",72,24,24),("Delayed Harmonic",73,48,12),("Echo Repeat",74,36,36),
 ("Pulse Width Mod",75,24,None),("Slow Sync Sweep",76,24,24),("Fourths w/ Resonance",77,24,19),("Sweeping Harmonics",78,24,None),
 ("Slow Sync",79,24,0),("Random Arpeggiator",80,12,None),("Sawtooth Arpeggiator",81,12,None),("Clangorous Bells",82,30,23),
 ("Alien",83,0,48),("Noise Sweep",84,0,None),("Descending Bells",85,12,12),("Descending Pulse-Width Mod",86,12,None),
 ("Helicopter",87,0,16),("Resonance Bells",88,0,24),
]
FIX = {61: {'MIX_B': 5.0}, 62: {'AMP_S': 0.5}, 78: {'MIX_A': 5.0}, 83: {'OSCB_FINE': 10.0}}

def file1():
    out = []
    for i, (name, page, a, b) in enumerate(F1):
        v = {k: x for k, x in ext[str(page)].items() if not k.startswith('_')}
        v.update(FIX.get(page, {}))
        v['OSCA_FREQ'] = max(-24, min(24, a - 24))
        if b is None or v.get('OSCB_LOFREQ'):
            v['OSCB_FREQ'] = int(round(v['OSCB_FREQ'] * 4.8)) - 24     # LF rate from the knob
        else:
            v['OSCB_FREQ'] = max(-24, min(24, b - 24))
        v.update({'VEL_AMP': 0, 'VEL_FILT': 0, 'POLYPHONY': 5, 'VOLUME': 7})
        out.append(("F1 %d-%d %s" % (i // 8 + 1, i % 8 + 1, name), v))
    out.append(("F1 5-7 Brass (dupe of 1-1)", dict(out[0][1])))
    out.append(("F1 5-8 Harpsichord (dupe of 1-6)", dict(out[5][1])))
    return out

# ---------------------------------------------------------------- building blocks for Files 2-3
BASE = dict(OSCA_SAW=1, OSCA_PULSE=0, OSCB_SAW=0, OSCB_TRI=0, OSCB_PULSE=0, OSCA_FREQ=0, OSCB_FREQ=0,
            MIX_A=8, MIX_B=0, FLT_CUTOFF=5, FLT_RES=0, FLT_ENVAMT=0, FLT_KBD=1, FLT_A=0, FLT_D=5, FLT_S=5, FLT_R=4,
            AMP_A=0, AMP_D=5, AMP_S=10, AMP_R=3, LFO_FREQ=6.6, LFO_TRI=1, WM_FREQA=1, WM_FREQB=1, RELEASE=1,
            POLYPHONY=5, VOLUME=7)
def P(**kw):
    d = dict(BASE); d.update(kw); return d
STR  = dict(OSCA_SAW=1, OSCB_SAW=1, OSCB_FINE=1.6, MIX_A=8, MIX_B=8, FLT_CUTOFF=4.2, AMP_A=4.5, AMP_D=5, AMP_S=10, AMP_R=5.5,
            WM_FREQA=0, WM_FREQB=0, WM_PWA=1, WM_PWB=1)
BRS  = dict(OSCA_SAW=1, OSCB_SAW=1, OSCB_FINE=0.8, MIX_A=9, MIX_B=6, FLT_CUTOFF=1.2, FLT_ENVAMT=6, FLT_A=3.8, FLT_D=5.5, FLT_S=5, FLT_R=4,
            AMP_A=3.5, AMP_D=4, AMP_S=9, AMP_R=4.5)
ORG  = dict(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=5, OSCB_PULSE=1, OSCB_PW=5, MIX_A=8, MIX_B=6, FLT_CUTOFF=4.5,
            AMP_A=0.5, AMP_D=0, AMP_S=10, AMP_R=2)
PLK  = dict(FLT_CUTOFF=1.5, FLT_ENVAMT=5.5, FLT_D=4.5, FLT_S=0, FLT_R=4.5, AMP_D=6, AMP_S=0, AMP_R=5)
SOLO = dict(UNISON=1, GLIDE=2.5, UNI_DETUNE=2)
def M(*dicts, **kw):
    d = dict(BASE)
    for x in dicts: d.update(x)
    d.update(kw); return d

FILE2 = [
 ("Percussive Flute w/ Delay", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=5, OSCB_TRI=1, MIX_B=6, MIX_NOISE=1.5, FLT_CUTOFF=3, FLT_ENVAMT=3.5, FLT_D=4, FLT_S=4, AMP_D=6, AMP_S=6, AMP_R=6.5)),
 ("Comping #42", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=3.5, OSCB_SAW=1, OSCB_FINE=1, MIX_B=6, FLT_CUTOFF=2.5, FLT_ENVAMT=4.5, FLT_D=4.5, FLT_S=2, AMP_D=6, AMP_S=3, AMP_R=3, WM_FREQA=0, WM_FREQB=0, WM_PWA=1)),
 ("Ensemble w/ Release", M(STR, AMP_R=7)),
 ("Cutting Through", M(OSCA_SAW=1, OSCB_PULSE=1, OSCB_PW=2, MIX_B=7, FLT_CUTOFF=4.5, FLT_RES=4, FLT_ENVAMT=3, FLT_D=4.5, FLT_S=5)),
 ("Quack #9", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=3, FLT_CUTOFF=0.5, FLT_RES=7, FLT_ENVAMT=6, FLT_D=3, FLT_S=0, AMP_D=4, AMP_S=6)),
 ("Camp Argon", M(SOLO, OSCB_SAW=1, OSCB_FINE=2, MIX_B=8, FLT_CUTOFF=3, FLT_RES=3, FLT_ENVAMT=4, FLT_D=5, FLT_S=4, GLIDE=3)),
 ("Reedy Solo", M(SOLO, OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=1.8, OSCB_PULSE=1, OSCB_PW=2.5, MIX_B=5, FLT_CUTOFF=3.5, FLT_ENVAMT=2.5, WM_INITIAL=1)),
 ("Solo Sync #73", M(SOLO, OSCA_FREQ=7, OSCA_SYNC=1, OSCB_SAW=1, MIX_B=3, FLT_CUTOFF=4, FLT_ENVAMT=3, FLT_D=6, FLT_S=3, PM_FENV=5, PM_FREQA=1)),
 ("Bass Guitar Unison", M(SOLO, GLIDE=0, OSCA_FREQ=-12, OSCB_FREQ=-12, OSCB_PULSE=1, OSCB_PW=3, MIX_B=7, FLT_CUTOFF=0.5, FLT_ENVAMT=5, FLT_D=4.5, FLT_S=2, AMP_D=6, AMP_S=4, AMP_R=2)),
 ("Spitting Organ", M(ORG, MIX_NOISE=3, FLT_ENVAMT=3, FLT_D=1.5, FLT_S=0)),
 ("Slow Orchestral Brass", M(BRS, FLT_A=5.5, AMP_A=5.5, AMP_R=5.5)),
 ("Pulse Width Echo", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=6, OSCB_PULSE=1, OSCB_PW=4, MIX_B=6, FLT_CUTOFF=3.5, FLT_ENVAMT=3, PM_FENV=4, PM_PWA=1, AMP_R=7, WM_INITIAL=2, WM_FREQA=0, WM_FREQB=0, WM_PWB=1, LFO_FREQ=4.5)),
 ("Dept. Store Clarinet", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=5, FLT_CUTOFF=3, FLT_RES=1, FLT_ENVAMT=1.5, AMP_A=1.5, WM_INITIAL=1)),
 ("Slow Strings", M(STR, AMP_A=6.5, AMP_R=6.5)),
 ("Solo Violin", M(SOLO, OSCB_SAW=1, OSCB_FINE=0.8, MIX_B=7, FLT_CUTOFF=3.5, FLT_ENVAMT=1.5, AMP_A=3, GLIDE=1.5, WM_INITIAL=1.5)),
 ("High Violins", M(STR, OSCA_FREQ=12, OSCB_FREQ=12, FLT_CUTOFF=3.8)),
 ("Clav Slightly Muted", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=1.8, OSCB_PULSE=1, OSCB_PW=2.2, MIX_B=7, FLT_CUTOFF=1.5, FLT_ENVAMT=4, FLT_D=4, FLT_S=0, AMP_D=5, AMP_S=0, AMP_R=1)),
 ("Electric Piano II", M(OSCA_FREQ=7, OSCA_SAW=0, OSCA_PULSE=1, OSCA_SYNC=1, OSCB_TRI=1, MIX_A=4, MIX_B=9, FLT_CUTOFF=2, FLT_ENVAMT=3, FLT_D=5, FLT_S=0, PM_FENV=3.5, PM_FREQA=1, AMP_D=7, AMP_S=0, AMP_R=5)),
 ("Barking Organ", M(ORG, FLT_CUTOFF=2.5, FLT_RES=4, FLT_ENVAMT=5, FLT_D=2, FLT_S=0)),
 ("1960's Organ", M(ORG, OSCB_FREQ=12, LFO_FREQ=7, WM_INITIAL=0.8)),
 ("Jazz Organ", M(ORG, OSCB_PULSE=0, OSCB_TRI=1, OSCB_FREQ=19, MIX_B=6, FLT_ENVAMT=3, FLT_D=3.5, FLT_S=0)),
 ("Rock Organ", M(ORG, OSCA_SAW=1, FLT_CUTOFF=5, FLT_RES=1, LFO_FREQ=7.5, WM_INITIAL=0.6, DRIVE=3)),
 ("Angelic", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=4, OSCB_TRI=1, OSCB_FREQ=12, MIX_B=7, FLT_CUTOFF=3.5, AMP_A=6, AMP_R=7, WM_FREQA=0, WM_FREQB=0, WM_PWA=1, WM_INITIAL=3, LFO_FREQ=4)),
 ("Fat Solo in Sync", M(SOLO, OSCA_FREQ=12, OSCA_SYNC=1, OSCB_SAW=1, MIX_B=5, FLT_CUTOFF=4, FLT_ENVAMT=3, PM_FENV=4, PM_FREQA=1, FLT_D=6, FLT_S=4)),
 ("Painful Solo", M(SOLO, OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=1.5, FLT_CUTOFF=3.5, FLT_RES=7, FLT_ENVAMT=2, WM_INITIAL=1.2)),
 ("Electrocution", M(MIX_A=3, MIX_NOISE=6, OSCB_LOFREQ=1, OSCB_FREQ=20, OSCB_PULSE=1, FLT_CUTOFF=3, FLT_RES=8, FLT_ENVAMT=7, FLT_D=3, FLT_S=2, PM_OSCB=6, PM_FILT=1, AMP_D=5, AMP_S=3)),
 ("Launching Spacecrafts", M(MIX_A=0, MIX_NOISE=9, FLT_KBD=0, FLT_CUTOFF=0, FLT_RES=6, FLT_ENVAMT=10, FLT_A=8, FLT_D=9, FLT_S=3, AMP_A=6, AMP_R=7)),
 ("Digital Indigestion", M(OSCA_SAW=0, OSCA_PULSE=1, OSCB_LOFREQ=1, OSCB_FREQ=12, OSCB_PULSE=1, PM_OSCB=6, PM_FREQA=1, FLT_CUTOFF=4, FLT_RES=3)),
 ("Whistle w/ Glissando", M(SOLO, GLIDE=5, MIX_A=0, FLT_CUTOFF=2.6, FLT_RES=10, AMP_A=1.5, WM_INITIAL=0.6)),
 ("Rubber Knife", M(OSCA_FREQ=12, OSCA_SYNC=1, OSCB_SAW=1, MIX_B=3, PM_FENV=7, PM_FREQA=1, FLT_CUTOFF=4, FLT_D=3, FLT_S=0, AMP_D=5, AMP_S=0, AMP_R=3)),
 ("Digital Solo", M(SOLO, OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=1, OSCB_PULSE=1, OSCB_PW=1.5, OSCB_FREQ=12, MIX_B=5, FLT_CUTOFF=5, FLT_RES=3)),
 ("Banshee Jets", M(MIX_A=3, MIX_NOISE=7, FLT_CUTOFF=3, FLT_RES=8, WM_FREQA=0, WM_FREQB=0, WM_FILT=1, WM_INITIAL=6, LFO_FREQ=3)),
 ("Descending Resonances", M(FLT_CUTOFF=0.5, FLT_RES=9, FLT_ENVAMT=8, FLT_D=7, FLT_S=0, AMP_D=7, AMP_S=0, AMP_R=6)),
 ("Cats Meow", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=3, FLT_CUTOFF=1.5, FLT_RES=6, FLT_ENVAMT=5, FLT_A=3, FLT_D=4, FLT_S=2, PM_FENV=2, PM_FREQA=1, AMP_A=2.5, AMP_D=5, AMP_S=4)),
 ("Birds", M(MIX_A=0, FLT_CUTOFF=4.5, FLT_RES=10, OSCB_LOFREQ=1, OSCB_FREQ=30, OSCB_TRI=1, PM_OSCB=5, PM_FILT=1, AMP_A=1, AMP_D=4, AMP_S=0, AMP_R=3)),
 ("Dog", M(MIX_NOISE=3, FLT_CUTOFF=1, FLT_RES=5, FLT_ENVAMT=6, FLT_D=2.5, FLT_S=0, PM_FENV=4, PM_FREQA=1, AMP_D=3.5, AMP_S=0, AMP_R=2)),
 ("Whistle (use wheels)", M(MIX_A=0, FLT_CUTOFF=2.6, FLT_RES=10, AMP_A=1.5, WM_INITIAL=0)),
 ("Ascending Bleeps", M(OSCA_SAW=0, OSCA_PULSE=1, OSCB_LOFREQ=1, OSCB_FREQ=14, OSCB_SAW=1, PM_OSCB=7, PM_FREQA=1, FLT_CUTOFF=5)),
 ("Morning After", M(MIX_NOISE=4, OSCA_SYNC=1, OSCB_SAW=1, MIX_B=4, FLT_CUTOFF=3, FLT_RES=6, WM_FREQA=0, WM_FREQB=0, WM_FILT=1, WM_MIX=5, WM_INITIAL=4, LFO_FREQ=3)),
 ("N.Y.C.", M(MIX_A=4, MIX_NOISE=6, FLT_CUTOFF=3, FLT_RES=5, WM_FREQA=1, WM_FREQB=1, WM_FILT=1, WM_INITIAL=5, LFO_TRI=0, LFO_SQR=1, LFO_FREQ=4)),
]

FILE3 = [
 ("Malleted Marimba", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=5, OSCA_FREQ=12, OSCB_TRI=1, MIX_A=3, MIX_B=9, FLT_CUTOFF=2.5, FLT_ENVAMT=4, FLT_D=3.5, FLT_S=0, AMP_D=4.5, AMP_S=0, AMP_R=4)),
 ("Trumpet w/ Spit", M(BRS, MIX_NOISE=2, FLT_A=2.5, AMP_A=2.5)),
 ("Oboe", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=1.5, FLT_CUTOFF=3, FLT_RES=3, FLT_ENVAMT=1.5, AMP_A=2, WM_INITIAL=1)),
 ("Trombones", M(BRS, OSCA_FREQ=-12, OSCB_FREQ=-12, AMP_A=3.5)),
 ("Percolating Grunge", M(MIX_NOISE=2, OSCB_LOFREQ=1, OSCB_FREQ=18, OSCB_PULSE=1, PM_OSCB=7, PM_FILT=1, FLT_CUTOFF=2.5, FLT_RES=6)),
 ("Wurlie Electric Piano", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=4, OSCB_TRI=1, OSCB_FREQ=12, MIX_B=3, FLT_CUTOFF=2.5, FLT_ENVAMT=3.5, FLT_D=4, FLT_S=2, AMP_D=6.5, AMP_S=2, AMP_R=3.5, WM_FREQA=0, WM_FREQB=0, WM_FILT=1, LFO_FREQ=6.5)),
 ("Church Organ", M(ORG, OSCA_FREQ=12, OSCB_PULSE=0, OSCB_SAW=1, MIX_B=5, FLT_CUTOFF=5.5, AMP_A=2, AMP_R=6)),
 ("Slow Brass (growl on mod)", M(BRS, FLT_A=4.5, AMP_A=4.5, WM_FREQA=0, WM_FREQB=0, WM_FILT=1, LFO_FREQ=8)),
 ("Triffid Organ", M(ORG, OSCB_FREQ=7, PM_OSCB=2, PM_FREQA=1)),
 ("Plucked Harp", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=3, OSCB_TRI=1, MIX_B=8, FLT_CUTOFF=2, FLT_ENVAMT=4, FLT_D=4, FLT_S=0, AMP_D=6, AMP_S=0, AMP_R=6)),
 ("Arco Violin", M(STR, UNISON=1, UNI_DETUNE=1.5, AMP_A=4, WM_INITIAL=1, WM_FREQA=1, WM_FREQB=1, WM_PWA=0, WM_PWB=0)),
 ("Arco Ensemble", M(STR, AMP_A=4)),
 ("Harpsichord", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=1.5, OSCB_PULSE=1, OSCB_PW=9, OSCB_FREQ=12, MIX_A=6, MIX_B=10, FLT_CUTOFF=10, FLT_RES=5, AMP_D=7, AMP_S=0, AMP_R=4)),
 ("Slow Strings", M(STR, AMP_A=6, AMP_R=6)),
 ("Plucking w/ Brass on VCF Pedal", M(PLK, OSCB_SAW=1, OSCB_FINE=1, MIX_B=6, WM_FREQA=0, WM_FREQB=0, WM_FILT=1)),
 ("Water Organ", M(ORG, LFO_FREQ=5, WM_INITIAL=2)),
 ("Pulse Width Delay", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=7, OSCB_PULSE=1, OSCB_PW=5, MIX_B=6, FLT_CUTOFF=3.5, PM_FENV=4, PM_PWA=1, FLT_D=6, FLT_S=0, AMP_R=7)),
 ("Dulcimer Organ", M(ORG, OSCA_PW=2, OSCA_SYNC=1, OSCA_FREQ=12, FLT_ENVAMT=3, FLT_D=4, FLT_S=3)),
 ("Banjo", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=1.5, OSCB_PULSE=1, OSCB_PW=2, MIX_B=6, FLT_CUTOFF=2.5, FLT_RES=3, FLT_ENVAMT=5, FLT_D=2.5, FLT_S=0, AMP_D=3.5, AMP_S=0, AMP_R=2.5)),
 ("Du. Keg Solo", M(SOLO, OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=3, OSCB_TRI=1, OSCB_FREQ=-12, MIX_B=7, FLT_CUTOFF=3, FLT_RES=4, FLT_ENVAMT=3)),
 ("Sync Comp", M(OSCA_FREQ=10, OSCA_SYNC=1, OSCB_SAW=1, MIX_B=4, PM_FENV=4, PM_FREQA=1, FLT_CUTOFF=4, FLT_D=5, FLT_S=3, AMP_D=5, AMP_S=3)),
 ("Flutes in Fifths", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=5, OSCB_TRI=1, OSCB_FREQ=7, MIX_B=7, MIX_NOISE=1, FLT_CUTOFF=3, AMP_A=1.5, WM_INITIAL=0.8)),
 ("Slide Guitar (use pitch wheel)", M(SOLO, OSCB_PULSE=1, OSCB_PW=3, MIX_B=6, FLT_CUTOFF=4, FLT_ENVAMT=3, DRIVE=4, BEND_RANGE=12, GLIDE=4)),
 ("Steel Drums", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=5, OSCB_TRI=1, OSCB_FREQ=19, MIX_A=6, MIX_B=4, PM_OSCB=3, PM_FREQA=1, FLT_CUTOFF=3, FLT_ENVAMT=3.5, FLT_D=3, FLT_S=0, AMP_D=5, AMP_S=0, AMP_R=4)),
 ("The Nuge R&R Guitar", M(SOLO, OSCB_PULSE=1, OSCB_PW=4, OSCB_FREQ=12, MIX_B=6, FLT_CUTOFF=5, FLT_RES=3, DRIVE=7, WM_INITIAL=0.3)),
 ("Video Games", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=5, OSCB_LOFREQ=1, OSCB_FREQ=22, OSCB_PULSE=1, PM_OSCB=8, PM_FREQA=1, FLT_CUTOFF=6)),
 ("Final Frontier", M(MIX_A=4, MIX_NOISE=4, FLT_CUTOFF=3, FLT_RES=8, WM_FREQA=0, WM_FREQB=0, WM_FILT=1, WM_INITIAL=5, LFO_FREQ=2, AMP_A=6, AMP_R=7)),
 ("The Landing", M(MIX_A=0, MIX_NOISE=10, FLT_KBD=0, OSCB_LOFREQ=1, OSCB_FREQ=6, OSCB_TRI=1, PM_OSCB=5, PM_FILT=1, FLT_CUTOFF=3, FLT_RES=5, FLT_ENVAMT=6, FLT_D=9.5, FLT_S=0, AMP_A=3, AMP_D=9.5, AMP_S=0, AMP_R=7)),
 ("Dead Droids", M(OSCB_SAW=1, OSCB_FREQ=5, PM_OSCB=8, PM_FREQA=1, PM_FILT=1, FLT_CUTOFF=4, FLT_RES=4)),
 ("Steam Engine", M(MIX_A=0, MIX_NOISE=10, FLT_KBD=0, OSCB_LOFREQ=1, OSCB_FREQ=6, OSCB_PULSE=1, PM_OSCB=9, PM_FILT=1, FLT_CUTOFF=3)),
 ("Detroit Solo (use wheels)", M(SOLO, OSCA_SYNC=1, OSCA_FREQ=5, OSCB_SAW=1, MIX_B=4, PM_FENV=3, PM_FREQA=1, FLT_CUTOFF=4, FLT_ENVAMT=3, DRIVE=3)),
 ("Formula II Race Cars", M(SOLO, GLIDE=7, OSCB_SAW=1, OSCB_FINE=2, MIX_B=8, FLT_CUTOFF=4, WM_INITIAL=0.5, LFO_FREQ=8)),
 ("Snare", M(OSCA_SAW=0, OSCA_PULSE=1, OSCA_PW=5, MIX_A=4, MIX_NOISE=10, FLT_KBD=0, FLT_CUTOFF=5, FLT_RES=2, FLT_ENVAMT=4, FLT_D=2.5, FLT_S=0, AMP_D=3, AMP_S=0, AMP_R=3)),
 ("Tom-Toms", M(OSCA_SAW=0, OSCB_TRI=1, MIX_A=0, MIX_B=10, OSCB_FREQ=-12, PM_FENV=3, PM_FREQA=1, FLT_CUTOFF=4, FLT_ENVAMT=3, FLT_D=4, FLT_S=0, AMP_D=4.5, AMP_S=0, AMP_R=4)),
 ("Tympani", M(OSCB_TRI=1, OSCA_FREQ=-12, OSCB_FREQ=-12, MIX_A=4, MIX_B=9, PM_FENV=2, PM_FREQA=1, FLT_CUTOFF=2, FLT_RES=3, FLT_ENVAMT=3, FLT_D=5.5, FLT_S=0, AMP_D=6.5, AMP_S=0, AMP_R=6)),
 ("Electric Drums", M(OSCB_TRI=1, MIX_A=3, MIX_B=9, MIX_NOISE=2, PM_FENV=6, PM_FREQA=1, FLT_CUTOFF=3, FLT_ENVAMT=4, FLT_D=3.5, FLT_S=0, AMP_D=3.5, AMP_S=0, AMP_R=3.5)),
 ("Bombs Dropping", M(MIX_A=0, MIX_NOISE=10, FLT_KBD=0, FLT_CUTOFF=2, FLT_RES=9, FLT_ENVAMT=8, FLT_A=0, FLT_D=9.5, FLT_S=0, AMP_D=9.5, AMP_S=0, AMP_R=8)),
 ("Gunshots", M(MIX_A=0, MIX_NOISE=10, FLT_KBD=0, FLT_CUTOFF=1, FLT_ENVAMT=9, FLT_D=3, FLT_S=0, AMP_D=4.5, AMP_S=0, AMP_R=4)),
 ("Wind", M(MIX_A=0, MIX_NOISE=10, FLT_CUTOFF=3.5, FLT_RES=8, WM_FREQA=0, WM_FREQB=0, WM_FILT=1, WM_INITIAL=4, LFO_FREQ=1.5, AMP_A=6, AMP_R=7)),
 ("Thunder", M(MIX_A=0, MIX_NOISE=10, FLT_KBD=0, FLT_CUTOFF=0.5, FLT_RES=2, FLT_ENVAMT=4, FLT_A=5, FLT_D=9, FLT_S=0, AMP_A=3, AMP_D=9.5, AMP_S=0, AMP_R=8)),
]

# ---------------------------------------------------------------- Libella
LIBELLA = {  # v2: darker, more saturated, more bass and mids (sub-octave pulse), heavier drive
 'OSCA_FREQ':0,'OSCA_SAW':1,'OSCA_PULSE':0,'OSCB_FREQ':-12,'OSCB_FINE':0.3,'OSCB_SAW':0,'OSCB_PULSE':1,'OSCB_PW':4.4,
 'MIX_A':9,'MIX_B':6.5,'MIX_NOISE':0,'FLT_CUTOFF':3.3,'FLT_RES':1.8,'FLT_ENVAMT':2.2,'FLT_KBD':1,'FLT_MODEL':0,
 'FLT_A':0,'FLT_D':5.6,'FLT_S':2.6,'FLT_R':3.5,'AMP_A':1.6,'AMP_D':7.5,'AMP_S':7.5,'AMP_R':3.6,
 'LFO_FREQ':6.6,'LFO_TRI':1,'WM_FREQA':1,'WM_FREQB':1,'RELEASE':1,
 'VEL_FILT':4.5,'VEL_AMP':5,'DRIVE':7,'BELL':1.2,'VINTAGE':4,'LOFI':4,
 'DOUBLE':1,'SPREAD':7,'UNI_DETUNE':2.5,'POLYPHONY':6,'VOLUME':7.5,
 # effects: light tape saturation, warm darkening tape echo (1/4 dotted), dark 1970s hall
 'SAT_ON':1,'SAT_MODE':0,'SAT_DRIVE':2.5,'SAT_TONE':4.5,'SAT_MIX':10,'SAT_OUT':5,
 'TAPE_ON':1,'TAPE_SYNC':1,'TAPE_TIME':8.0,'TAPE_HEADS':0,'TAPE_FB':3.5,'TAPE_MIX':2.2,'TAPE_RATE':3,'TAPE_DEPTH':2.5,
 'TAPE_CHORUS':2,'TAPE_TONE':3.5,'TAPE_AGE':4,
 'VV_ON':1,'VV_MODE':3,'VV_COLOR':0,'VV_MIX':2.6,'VV_PREDELAY':1.5,'VV_DECAY':6,'VV_SIZE':6.5,'VV_ATTACK':2,'VV_EDIFF':7,
 'VV_LDIFF':6.5,'VV_MODRATE':3,'VV_MODDEPTH':4,'VV_HIGHCUT':5.5,'VV_LOWCUT':1.5,'VV_BASSMULT':5.5,'VV_BASSX':4,'VV_DAMP':4.5}
LIBELLA_LIGHT = {  # v1 (brighter), retuned for the calibrated filter
 'OSCA_FREQ':0,'OSCA_SAW':1,'OSCA_PULSE':0,'OSCB_FREQ':0,'OSCB_FINE':0.25,'OSCB_SAW':0,'OSCB_PULSE':1,'OSCB_PW':3.6,
 'MIX_A':9,'MIX_B':4,'MIX_NOISE':0,'FLT_CUTOFF':2.4,'FLT_RES':2.2,'FLT_ENVAMT':2.4,'FLT_KBD':1,
 'FLT_A':0,'FLT_D':5.6,'FLT_S':2.8,'FLT_R':3.5,'AMP_A':1.6,'AMP_D':7.5,'AMP_S':7.5,'AMP_R':3.6,
 'LFO_FREQ':6.6,'LFO_TRI':1,'WM_FREQA':1,'WM_FREQB':1,'RELEASE':1,
 'VEL_FILT':6,'VEL_AMP':5,'DRIVE':2.5,'BELL':2.5,'VINTAGE':4,'LOFI':2,
 'DOUBLE':1,'SPREAD':7,'UNI_DETUNE':2.5,'POLYPHONY':6,'VOLUME':7.5,
 # effects: short room that puts the instrument in a space
 'VV_ON':1,'VV_MODE':0,'VV_COLOR':2,'VV_MIX':2.5,'VV_PREDELAY':0.8,'VV_DECAY':4,'VV_SIZE':4,'VV_ATTACK':1,'VV_EDIFF':7,
 'VV_LDIFF':6,'VV_MODRATE':3,'VV_MODDEPTH':2,'VV_HIGHCUT':6.5,'VV_LOWCUT':1.5,'VV_BASSMULT':4.5,'VV_BASSX':4,'VV_DAMP':4}

presets = [("Libella", LIBELLA, "Libella: dark, saturated chord synth (Kid A opening-keys colour, Rhodes dynamics)"),
           ("Libella Light", LIBELLA_LIGHT, "Libella v1: brighter, cleaner")]
for n, v in file1(): presets.append((n, v, None))
for i, (n, v) in enumerate(FILE2): presets.append(("F2 %d-%d %s" % (i // 8 + 1, i % 8 + 1, n), v, None))
for i, (n, v) in enumerate(FILE3): presets.append(("F3 %d-%d %s" % (i // 8 + 1, i % 8 + 1, n), v, None))
presets.append(("Init", {}, None))

def fmt(x):
    x = float(x)
    return ("%g" % x) + ("f" if not float(x).is_integer() else "")

lines = ['// GENERATED by gen_presets.py - do not edit by hand.',
 '// File 1 (1-xx): transcribed from the original factory patch diagrams (Prophet-5 Rev 3.3 manual).',
 '// File 2/3 (2-xx, 3-xx): the manual lists only the names; these are LIBELLA interpretations.',
 '#pragma once', '#include "Params.h"', '#include <vector>', '#include <utility>', '', 'namespace libella', '{',
 'struct Preset', '{', '    const char* name;', '    std::vector<std::pair<int, float>> values;', '',
 '    SynthParams toParams() const', '    {', '        SynthParams p;', '        for (auto& [id, v] : values) p[id] = v;', '        return p;', '    }', '};', '',
 'inline const std::vector<Preset>& factoryPresets()', '{', '    static const std::vector<Preset> presets = {']
for name, vals, comment in presets:
    if comment: lines.append('        // ' + comment)
    items = ', '.join('{ %s, %s }' % (k, fmt(v)) for k, v in vals.items())
    lines.append('        { "%s", { %s } },' % (name.replace('"', '\\"'), items))
lines += ['    };', '    return presets;', '}', '} // namespace libella', '']
open(os.path.join(HERE, '..', 'Source', 'dsp', 'Presets.h'), 'w').write('\n'.join(lines))
print(len(presets), 'presets written')
