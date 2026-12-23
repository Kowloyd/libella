#!/usr/bin/env python3
"""Renders a PNG preview of the LIBELLA panel from Source/gui/PanelLayout.h, showing the
values of a factory preset (default: "Libella"). Same geometry and styling as the JUCE editor.
Usage: python3 tools/render_gui_preview.py [out.png] [preset name] [scale] [synth|fx|setup]   (needs rsvg-convert)"""
import re, sys, os, subprocess, math, base64

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
lay = open(os.path.join(ROOT, 'Source/gui/PanelLayout.h')).read()
prm = open(os.path.join(ROOT, 'Source/dsp/Params.h')).read()
pre = open(os.path.join(ROOT, 'Source/dsp/Presets.h')).read()

def const(name):
    return float(re.search(r'%s\s*=\s*([0-9.]+)' % name, lay).group(1))
def col(name):
    v = re.search(r'%s\s*=\s*0x([0-9a-fA-F]{8})' % name, lay).group(1)
    return '#' + v[2:]
W, H, HEADER = int(const('kBaseW')), int(const('kBaseH')), const('kHeaderH')
LOGO_CX, LOGO_TOP, LOGO_H = const('kLogoCx'), const('kLogoTop'), const('kLogoH')
LOGO_BASE, LOGO_TS = const('kLogoTextBaseline'), const('kLogoTextSize')
WORD_X, SUB_X = const('kWordmarkX'), const('kSubtitleX')
KR = const('kKnobR'); SW, SH = const('kSwitchW'), const('kSwitchH')
C = {k: col(k) for k in ['kColBackground','kColSection','kColSectionLib','kColLine','kColText','kColTextDim',
                         'kColAccent','kColLibella','kColKnobCap','kColWood1','kColWood2']}

PAGE = sys.argv[4] if len(sys.argv) > 4 else 'synth'
synth_part, rest = lay.split('EFFECTS page')
fx_part, setup_part = rest.split('SETUP page')
setup_part = setup_part.split('time knob ->')[0]
part = {'fx': fx_part, 'setup': setup_part}.get(PAGE, synth_part)
def box(name):
    m = re.search(r'%s\s*\{\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+)\s*\}' % name, lay)
    return tuple(float(v) for v in m.groups())
sections = [(m[0], *map(float, m[1:5]), m[5] == 'true') for m in
            re.findall(r'\{\s*"([^"]+)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*(true|false)\s*\}', part)]
controls = re.findall(r'\{\s*"(\w+)",\s*Kind::(\w+),\s*([\d.]+),\s*([\d.]+),\s*"([^"]*)"\s*\}', part)
timelinks = {m[0]: (m[1], float(m[2]), float(m[3]), m[4] == 'true') for m in
             re.findall(r'\{\s*"(\w+)",\s*"(\w+)",\s*([\d.]+)f,\s*([\d.]+)f,\s*(true|false)\s*\}', lay)}
DIVS = ["1/64","1/32T","1/32","1/16T","1/16","1/8T","1/16D","1/8","1/4T","1/8D","1/4","1/2T","1/4D","1/2","1/2D","1/1"]

# parameters: enum order + ranges/defaults
enum_body = re.search(r'enum P : int\s*\{(.*?)NUM_PARAMS', prm, re.S).group(1)
enum_names = re.findall(r'\b([A-Z][A-Z0-9_]+)\b', re.sub(r'//.*', '', enum_body))
rows = re.findall(r'\{\s*"(\w+)",\s*"[^"]*",\s*PType::(\w+),\s*(-?[\d.]+),\s*(-?[\d.]+),\s*(-?[\d.]+),\s*(nullptr|"[^"]*")', prm)
params = {}
for name, (pid, ptype, lo, hi, d, ch) in zip(enum_names, rows):
    params[name] = dict(id=pid, type=ptype, lo=float(lo), hi=float(hi), val=float(d), choices=ch.strip('"').split('|') if ch != 'nullptr' else None)
by_id = {p['id']: p for p in params.values()}

preset_name = sys.argv[2] if len(sys.argv) > 2 else 'Libella'
m = re.search(r'\{ "%s", \{(.*?)\} \},' % re.escape(preset_name), pre)
if m:
    for k, v in re.findall(r'\{ (\w+), (-?[\d.]+)f? \}', m.group(1)):
        params[k]['val'] = float(v)
preset_index = [n for n in re.findall(r'^\s*\{ "([^"]+)", \{', pre, re.M)].index(preset_name) + 1

out = []
def add(s): out.append(s)
FONT = "Inter, 'Inter Display', DejaVu Sans, sans-serif"
add('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">' % (W, H, W, H))
add('''<defs>
<linearGradient id="bg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#303236"/><stop offset="1" stop-color="%s"/></linearGradient>
<linearGradient id="wood" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="%s"/><stop offset="0.5" stop-color="%s"/><stop offset="1" stop-color="%s"/></linearGradient>
<radialGradient id="cap" cx="0.4" cy="0.35" r="0.75"><stop offset="0" stop-color="#3a3c40"/><stop offset="0.55" stop-color="#1c1d20"/><stop offset="1" stop-color="%s"/></radialGradient>
<radialGradient id="silver" cx="0.4" cy="0.35" r="0.8"><stop offset="0" stop-color="#eceef0"/><stop offset="0.6" stop-color="#b9bcc1"/><stop offset="1" stop-color="#7e8288"/></radialGradient>
<radialGradient id="led" cx="0.5" cy="0.5" r="0.5"><stop offset="0" stop-color="#ffe2a8"/><stop offset="0.45" stop-color="%s"/><stop offset="1" stop-color="%s" stop-opacity="0"/></radialGradient>
</defs>''' % (C['kColBackground'], C['kColWood1'], C['kColWood2'], C['kColWood1'], C['kColKnobCap'], C['kColAccent'], C['kColAccent']))
add('<rect width="%d" height="%d" fill="url(#bg)"/>' % (W, H))
add('<rect x="0" y="0" width="12" height="%d" fill="url(#wood)"/><rect x="%d" y="0" width="12" height="%d" fill="url(#wood)"/>' % (H, W - 12, H))

# header
# fiftyONE3 logo (transparent PNG) + label
logo_png = os.path.join(ROOT, 'assets', 'fiftyone3_logo_160.png')
from PIL import Image as _I
lw = LOGO_H * _I.open(logo_png).size[0] / _I.open(logo_png).size[1]
b64 = base64.b64encode(open(logo_png, 'rb').read()).decode()
add('<image x="%.1f" y="%.1f" width="%.1f" height="%.1f" href="data:image/png;base64,%s"/>' % (LOGO_CX - lw / 2, LOGO_TOP, lw, LOGO_H, b64))
add('<text x="%.1f" y="%.1f" text-anchor="middle" font-family="%s" font-size="%g" fill="%s">fifty<tspan font-weight="700">ONE</tspan><tspan font-size="%g" dy="-4.2" fill="%s">3</tspan></text>' % (
    LOGO_CX, LOGO_BASE, FONT, LOGO_TS, C['kColText'], LOGO_TS * 0.68, C['kColAccent']))
add('<text x="%g" y="40" font-family="%s" font-size="26" font-weight="600" letter-spacing="7" fill="%s">LIBELLA</text>' % (WORD_X, FONT, C['kColText']))
add('<text x="%g" y="39" font-family="%s" font-size="10" letter-spacing="2.5" fill="%s">POLYPHONIC SYNTHESIZER</text>' % (SUB_X, FONT, C['kColTextDim']))
lx, ly, lw, lh = box('kDisplay')
add('<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="#111214" stroke="%s"/>' % (lx, ly, lw, lh, C['kColLine']))
add('<text x="%g" y="37" font-family="DejaVu Sans Mono, monospace" font-size="15" fill="%s">%03d  %s</text>' % (lx + 14, C['kColAccent'], preset_index, preset_name))
for bname, glyph, fs in [('kPrevBtn', '&#9664;', 11), ('kNextBtn', '&#9654;', 11), ('kSaveBtn', 'SAVE', 10)]:
    bx, by, bw, bh = box(bname)
    add('<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="#1b1c1f" stroke="%s"/>' % (bx, by, bw, bh, C['kColLine']))
    add('<text x="%g" y="36" text-anchor="middle" font-family="%s" font-size="%d" font-weight="600" letter-spacing="1" fill="%s">%s</text>' % (bx + bw / 2, FONT, fs, C['kColText'], glyph))
for bname, name, pg in [('kTabSynth', 'SYNTH', 'synth'), ('kTabFx', 'EFFECTS', 'fx'), ('kTabSetup', 'SETUP', 'setup')]:
    tx, ty, tw, th = box(bname); active = PAGE == pg
    add('<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="%s" stroke="%s"/>' % (tx, ty, tw, th, '#26282b' if active else '#1b1c1f', C['kColAccent'] if active else C['kColLine']))
    add('<text x="%g" y="35.5" text-anchor="middle" font-family="%s" font-size="10" font-weight="600" letter-spacing="1.5" fill="%s">%s</text>' % (tx + tw / 2, FONT, C['kColAccent'] if active else C['kColTextDim'], name))
sx, sy, sw_, sh_ = box('kSizeBox')
add('<text x="%g" y="35" font-family="%s" font-size="9.5" letter-spacing="1.5" fill="%s">SIZE</text>' % (sx - 48, FONT, C['kColTextDim']))
add('<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="#1b1c1f" stroke="%s"/>' % (sx, sy, sw_, sh_, C['kColLine']))
add('<text x="%g" y="35" font-family="%s" font-size="11" fill="%s">100 %%  &#9662;</text>' % (sx + 10, FONT, C['kColText']))

for title, x, y, w, h, lib in sections:
    add('<rect x="%g" y="%g" width="%g" height="%g" rx="8" fill="%s" stroke="%s"/>' % (x, y, w, h, C['kColSectionLib'] if lib else C['kColSection'], C['kColLine']))
    add('<text x="%g" y="%g" font-family="%s" font-size="10.5" font-weight="600" letter-spacing="2" fill="%s">%s</text>' % (x + 14, y + 22, FONT, C['kColLibella'] if lib else C['kColText'], title))

def norm(p):
    return (p['val'] - p['lo']) / (p['hi'] - p['lo']) if p['hi'] > p['lo'] else 0

for pid, kind, x, y, label in controls:
    x, y = float(x), float(y); p = by_id[pid]
    ls = 0.3 if kind == 'Switch' else 0.6
    add('<text x="%g" y="%g" text-anchor="middle" font-family="%s" font-size="8.8" letter-spacing="%g" fill="%s">%s</text>' % (x, y + 50, FONT, ls, C['kColTextDim'], label))
    if kind == 'Switch':
        on = norm(p) > 0.5
        add('<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="#1a1b1e" stroke="%s"/>' % (x - SW / 2, y - SH / 2, SW, SH, C['kColLine']))
        add('<rect x="%g" y="%g" width="%g" height="%g" rx="3" fill="%s"/>' % (x - SW / 2 + 4, y - 2, SW - 8, SH / 2 - 2, '#2a2c30'))
        if on:
            add('<circle cx="%g" cy="%g" r="9" fill="url(#led)"/>' % (x, y - 10))
            add('<circle cx="%g" cy="%g" r="3.6" fill="%s"/>' % (x, y - 10, C['kColAccent']))
        else:
            add('<circle cx="%g" cy="%g" r="3.6" fill="#3b3d42"/>' % (x, y - 10))
        continue
    # scale dots
    steps = 11
    if kind in ('StepKnob', 'FxChoice'): steps = int(p['hi'] - p['lo']) + 1 if p['hi'] - p['lo'] <= 16 else 9
    for i in range(steps):
        a = math.radians(-150 + 300 * i / (steps - 1))
        r = KR + 8
        add('<circle cx="%.2f" cy="%.2f" r="%.2f" fill="%s"/>' % (x + r * math.sin(a), y - r * math.cos(a), 1.7 if i in (0, steps - 1) else 1.2, C['kColTextDim']))
    if kind in ('Knob', 'SilverKnob') and pid not in ('master_tune',):
        for i, t in [(0, '0'), (1, '10')]:
            a = math.radians(-150 + 300 * i); r = KR + 17
            add('<text x="%.1f" y="%.1f" text-anchor="middle" font-family="%s" font-size="7.5" fill="%s">%s</text>' % (x + r * math.sin(a), y - r * math.cos(a) + 3, FONT, C['kColTextDim'], t))
    silver = kind == 'SilverKnob'
    add('<circle cx="%g" cy="%g" r="%g" fill="#000" opacity="0.35"/>' % (x + 1.5, y + 2.5, KR + 1))
    add('<circle cx="%g" cy="%g" r="%g" fill="url(#%s)" stroke="%s" stroke-width="1"/>' % (x, y, KR, 'silver' if silver else 'cap', '#5a5e64' if not silver else '#d8dbde'))
    a = math.radians(-150 + 300 * norm(p))
    add('<line x1="%.2f" y1="%.2f" x2="%.2f" y2="%.2f" stroke="%s" stroke-width="3" stroke-linecap="round"/>' % (
        x + 6 * math.sin(a), y - 6 * math.cos(a), x + (KR - 3) * math.sin(a), y - (KR - 3) * math.cos(a), '#222' if silver else C['kColText']))
    txt = None
    if kind == 'StepKnob':
        v = int(round(p['val']))
        txt = ('%+d' % v) if p['lo'] < 0 else str(v)
    elif kind == 'FxChoice':
        txt = p['choices'][int(round(p['val']))]
    elif kind == 'TimeKnob':
        sync_id, lo, hi, sq = timelinks[pid]
        k = p['val'] / 10.0
        if by_id[sync_id]['val'] > 0.5: txt = DIVS[int(round(k * 15))]
        else:
            ms = hi * k * k if sq else lo * (hi / lo) ** k
            txt = '%.0f ms' % ms
    elif pid.startswith('scale_') and kind == 'FxKnob':
        txt = '%+d c' % round(p['val']) if round(p['val']) != 0 else '0 c'
    elif pid == 'tempo':
        txt = '%d BPM' % round(p['val'])
    if txt is not None:
        add('<text x="%g" y="%g" text-anchor="middle" font-family="DejaVu Sans Mono" font-size="8.6" fill="%s">%s</text>' % (x, y + 60, C['kColAccent'], txt))

def para(text, x, y, w, size=10.5, bright=False, lh=15):
    words = text.split(); line = ''; yy = y
    maxch = int(w / (size * 0.52))
    for wd in words:
        if len(line) + len(wd) + 1 > maxch:
            add('<text x="%g" y="%g" font-family="%s" font-size="%g" fill="%s">%s</text>' % (x, yy, FONT, size, C['kColText'] if bright else C['kColTextDim'], line.replace('&', '&amp;')))
            line = wd; yy += lh
        else:
            line = (line + ' ' + wd).strip()
    if line: add('<text x="%g" y="%g" font-family="%s" font-size="%g" fill="%s">%s</text>' % (x, yy, FONT, size, C['kColText'] if bright else C['kColTextDim'], line.replace('&', '&amp;')))
if PAGE == 'setup':
    para('Scale mode, as on the original: retunes the 12 notes of the octave. Choose a temperament and its root key, or CUSTOM and set each note in cents with the knobs below.', 190, 124, 800)
    para('Tempo now: 120.0 BPM  (TEMPO knob)', 1060, 222, 460, bright=True)
    para('CLOCK OUT sends MIDI clock (24 ppq): in a DAW it follows the transport (Start / Stop), standalone it runs at the TEMPO knob. THRU passes incoming MIDI to the output.', 1060, 244, 460)
    para('Save the current sound (synth + effects) with SAVE in the top bar or the button below. User presets appear in the preset menu (click the display) under "User presets". Tuning, MIDI and pedal settings are global: presets do not change them.', 44, 372, 710)
    para('Folder:  ~/Documents/fiftyONE3/Libella/Presets', 44, 442, 710, bright=True)
    para('LIBELLA 1.0.0  -  fiftyONE3', 820, 372, 700, bright=True)
    para('Polyphonic synthesizer modelled on the classic 5-voice analog poly of 1978, with master effects. File 1 programs are transcribed from the original Rev 3.3 owner\'s manual; File 2 and 3 are interpretations of the program names. Formats: AU (macOS), VST3, LV2 (Linux), standalone.', 820, 398, 700)
    para('Right-click any control for MIDI Learn. Double-click a knob to reset it.', 820, 482, 700)
    for bname, label in [('kSavePresetBtn', 'SAVE PRESET...'), ('kOpenFolderBtn', 'OPEN FOLDER')]:
        bx, by, bw, bh = box(bname)
        add('<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="#1b1c1f" stroke="%s"/>' % (bx, by, bw, bh, C['kColLine']))
        add('<text x="%g" y="%g" text-anchor="middle" font-family="%s" font-size="10" font-weight="600" letter-spacing="1.2" fill="%s">%s</text>' % (bx + bw / 2, by + 21, FONT, C['kColText'], label))
if PAGE == 'fx':
    add('<text x="1290" y="150" font-family="%s" font-size="34" font-weight="600" fill="%s">120.0</text>' % (FONT, C['kColAccent']))
    add('<text x="1400" y="150" font-family="%s" font-size="12" letter-spacing="2" fill="%s">BPM</text>' % (FONT, C['kColTextDim']))
    add('<text x="1290" y="176" font-family="%s" font-size="10" letter-spacing="1.5" fill="%s">SYNC SOURCE:  HOST</text>' % (FONT, C['kColTextDim']))
    for j, line in enumerate(['MIDI LEARN', 'Right-click any knob or switch', 'and choose MIDI Learn, then move', 'a controller. Learned controls are', 'saved with the project.']):
        add('<text x="1290" y="%d" font-family="%s" font-size="%s" %s fill="%s">%s</text>' % (214 + j * 16, FONT, '10' if j == 0 else '10.5', 'font-weight="600" letter-spacing="1.5"' if j == 0 else '', C['kColText'] if j == 0 else C['kColTextDim'], line))

add('<text x="%d" y="%d" text-anchor="end" font-family="%s" font-size="9" letter-spacing="1.5" fill="%s">MODEL L5  ·  REV 3 / REV 1-2 FILTER</text>' % (W - 24, H - 10, FONT, C['kColTextDim']))
add('</svg>')

svg_path = os.path.join(ROOT, 'build_preview.svg')
open(svg_path, 'w').write('\n'.join(out))
png = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'gui_preview.png')
scale = float(sys.argv[3]) if len(sys.argv) > 3 else 1.0
subprocess.run(['rsvg-convert', '-z', str(scale), '-o', png, svg_path], check=True)
os.remove(svg_path)
print('wrote', png)
