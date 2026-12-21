"""One ordered contract for Bytez: the parameter list (order and ids are permanent once released), which page and
Q-Link column each parameter is on, and src/bz_params.h for the engine. tools/make_skin.py imports it to draw the skin.

    python tools/panel.py        writes src/bz_params.h and refreshes plugin.json
"""
import json
import pathlib

VERSION = "0.1.0"
UID = "Bytz"
DESCRIPTION = (
    "Polyphonic algorithmic Bytebeat, Floatbeat and recursive math synthesizer. Twenty-four curated one-line math "
    "formulas plus a live 3-stage visual Formula Composer, four variable knobs (A-D), selectable 8-Bit / Signed / "
    "Liquid / Float / 1-Bit / Dual cores, recursive output feedback, true stereo math offset, loop windowing and "
    "slicing, a second Layer B audio/XOR/Ring/ByteCV generator, clean sub-oscillator, resonant analog filter and "
    "wavefolder, envelopes, LFOs, modulation matrix, stereo FX, a one-tap Mutate button and a circuit-bent BENT "
    "board (REV GC-98)."
)
root = pathlib.Path(__file__).resolve().parents[1]

FORMULAS = [
    "Classic 42", "Sierpinski", "Byte Rave", "Step Arp",
    "Lost Arcade", "XOR Bass", "Acid Math", "Polyrhythm",
    "Break Logic", "FM Modulo", "Fractal Pad", "Glass Ring",
    "Dub Chord", "Cyber Choir", "Sub Cavern", "Pulse Organ",
    "Micro Glitch", "Swarm Lead", "Float Sine", "Float Harp",
    "Float Drift", "Radio Alien", "Bit Cathedrl", "Chaos Engine",
    "Custom",
]
BFORMULAS = ["Off"] + FORMULAS
MODES = ["Pitch", "Song", "Slice", "Chord"]
CORES = ["8-Bit", "Signed", "Liquid", "Float", "1-Bit", "Dual"]
OPS1 = ["AND &", "OR |", "XOR ^", "MUL *", "MOD %", "ADD +", "SUB -", "SHR >>"]
OPS2 = ["AND &", "OR |", "XOR ^", "MUL *", "MOD %", "ADD +", "SUB -", "SIN ~"]
JOINOPS = ["AND &", "OR |", "XOR ^", "ADD +", "SUB -", "MUL *", "AVG", "MIN"]
VLINKS = ["Var A", "Var B", "Var C", "Var D", "Time t"]
LOOPMODES = ["Free", "Note Rst", "Bar Sync", "Slice"]
LOOPLENS = ["Full", "1/1", "1/2", "1/4", "1/8", "1/16", "4096", "1024", "256"]
LOOPDIRS = ["Forward", "Reverse", "PingPong", "Chaos"]
BROLES = ["Mix", "XOR", "Ring Mod", "ByteCV"]
CVDSTS = ["Off", "Var A", "Var B", "Var C", "Cutoff", "Loop St", "Pitch", "Bits"]
FTYPES = ["Off", "LP 12", "LP 24", "BP", "HP", "Notch"]
SUBWAVES = ["Sine", "Tri", "Square"]
LSHAPES = ["Sine", "Triangle", "Saw", "Square", "Steps", "Drift"]
SYNC = ["Free", "8 Bars", "4 Bars", "2 Bars", "1 Bar", "1/2", "1/4", "1/8", "1/16"]
SRC = ["Off", "LFO 1", "LFO 2", "Mod Env", "Amp Env", "ByteCV", "Velocity", "Key", "Wheel", "Pressure", "Random"]
DST = ["Off", "Var A", "Var B", "Var C", "Var D", "Rate", "Loop St", "Recurs",
       "Bits", "Cutoff", "Reso", "Drive", "Fold", "Pitch", "Stereo Dt", "Level"]
DTIMES = ["1/32", "1/16", "1/16 D", "1/8 T", "1/8", "1/8 D", "1/4", "1/4 D", "1/2"]
VOICES = ["Mono", "Legato", "2", "4", "6"]
CHIPS = ["Stock", "CMOS", "Overclk"]

pages = {}      # page -> list of columns, each (caption, [parameter indices])
params = []     # (id, name, default, lo, hi, unit, kind, choices, dec)


def page(label):
    global cols
    cols = pages.setdefault(label, [])


def col(caption):
    global slots
    slots = []
    cols.append((caption, slots))


def add(id, name, val, lo=0, hi=100, unit="%", kind="float", choices=None, dec=1):
    slots.append(len(params))
    params.append((id, name, val, lo, hi, unit, kind, choices, dec))


def choice(id, name, opts, index=0):
    add(id, name, index, 0, len(opts) - 1, "", "choice", opts, 0)


def adsr(pre, name, a, d, s, r):
    add(pre + "atk", name + " Attack", a, 1, 8000, "ms", "log", dec=0)
    add(pre + "dec", name + " Decay", d, 5, 10000, "ms", "log", dec=0)
    add(pre + "sus", name + " Sustain", s, 0, 100, "%", "float", dec=1)
    add(pre + "rel", name + " Release", r, 5, 12000, "ms", "log", dec=0)


# Parameter 0 is master volume: the MPC nudges parameter 0 on every load. Placed at bottom of ENGINE on BYTEZ.
page("BYTEZ")
col("ENGINE")
add("volume", "Volume", -6.0, -40.0, 6.0, "dB", "float", dec=1)
engine_slots = slots

col("FORMULA")
choice("formula", "Formula", FORMULAS, 0)
add("vara", "Var A", 128, 0, 255, "", "int", dec=0)
add("varb", "Var B", 96, 0, 255, "", "int", dec=0)
add("varc", "Var C", 64, 0, 255, "", "int", dec=0)

col("CLOCK")
choice("mode", "Clock Mode", MODES, 0)
add("rate", "Rate", 0, -24, 24, "st", "int", dec=0)
add("vard", "Var D", 48, 0, 255, "", "int", dec=0)
add("recurs", "Recurs", 0.0, 0.0, 100.0, "%", "float", dec=1)

slots = engine_slots
choice("core", "Core", CORES, 2)
add("bits", "Bits", 8, 1, 16, "bit", "int", dec=0)
add("smooth", "Smooth", 24.0, 0.0, 100.0, "%", "float", dec=1)
# Reorder BYTEZ columns: FORMULA, CLOCK, ENGINE (with Volume at bottom of ENGINE)
pages["BYTEZ"] = [pages["BYTEZ"][1], pages["BYTEZ"][2], ("ENGINE", engine_slots[1:] + engine_slots[:1])]

# Page 2: COMPOSE (F2 sub 0) - Visual 3-stage 1-line Formula Builder + Loop Window
page("COMPOSE")
col("TERM 1")
choice("op1", "Op 1", OPS1, 0)
add("s1", "Shift 1", 8, 0, 16, "sh", "int", dec=0)
add("m1", "Mult 1", 1, 1, 32, "x", "int", dec=0)
add("mask1", "Mask 1", 255, 0, 255, "", "int", dec=0)

col("TERM 2")
choice("op2", "Op 2", OPS2, 2)
add("s2", "Shift 2", 12, 0, 16, "sh", "int", dec=0)
choice("vlink", "Var Link", VLINKS, 0)
add("mask2", "Mask 2", 255, 0, 255, "", "int", dec=0)

col("COMBINE")
choice("joinop", "Join Op", JOINOPS, 2)
add("s3", "Shift 3", 6, 0, 16, "sh", "int", dec=0)
add("bitfold", "Bit Fold", 0.0, 0.0, 100.0, "%", "float", dec=1)
add("stereodt", "Stereo Dt", 22.0, 0.0, 100.0, "%", "float", dec=1)

col("LOOP")
choice("loopmode", "Loop Mode", LOOPMODES, 1)
add("loopst", "Loop Start", 0.0, 0.0, 100.0, "%", "float", dec=1)
choice("looplen", "Loop Len", LOOPLENS, 0)
choice("loopdir", "Direction", LOOPDIRS, 0)

# Page 3: LAYER B (F2 sub 1) - Dual Bytebeat layer + Slow ByteCV Modulator
page("LAYER B")
col("B FORM")
choice("bform", "B Formula", BFORMULAS, 0)
add("bvara", "B Var A", 96, 0, 255, "", "int", dec=0)
add("bvarb", "B Var B", 64, 0, 255, "", "int", dec=0)
add("blevel", "B Level", 45.0, 0.0, 100.0, "%", "float", dec=1)

col("B CLOCK")
choice("brole", "B Role", BROLES, 0)
add("bratio", "B Ratio", -12, -24, 24, "st", "int", dec=0)
add("bbits", "B Bits", 8, 1, 16, "bit", "int", dec=0)
add("bpan", "B Pan", 0.0, -100.0, 100.0, "%", "float", dec=0)

col("BYTE CV")
add("cvrate", "CV Rate", 2.0, 0.05, 24.0, "Hz", "log", dec=2)
choice("cvdst", "CV Target", CVDSTS, 0)
add("cvdepth", "CV Depth", 0.0, -100.0, 100.0, "%", "float", dec=1)
add("cvslew", "CV Slew", 18.0, 0.0, 100.0, "%", "float", dec=1)

# Page 4: FILTER (F3 sub 0) - Analog Resonant Filter, Shaper, Sub, Tone
page("FILTER")
col("FILTER")
choice("ftype", "Flt Type", FTYPES, 1)
add("cutoff", "Cutoff", 8500.0, 30.0, 20000.0, "Hz", "log", dec=0)
add("reso", "Reso", 18.0, 0.0, 100.0, "%", "float", dec=1)
add("fltenv", "Flt Env", 25.0, -100.0, 100.0, "%", "float", dec=1)

col("SHAPER")
add("keytrk", "Key Track", 45.0, 0.0, 100.0, "%", "float", dec=1)
add("velcut", "Vel Cut", 25.0, -100.0, 100.0, "%", "float", dec=1)
add("drive", "Drive", 15.0, 0.0, 100.0, "%", "float", dec=1)
add("fold", "Fold", 0.0, 0.0, 100.0, "%", "float", dec=1)

col("BOTTOM")
add("subosc", "Sub Osc", 22.0, 0.0, 100.0, "%", "float", dec=1)
choice("subwave", "Sub Wave", SUBWAVES, 0)
add("hicut", "Hi Cut", 15000.0, 1000.0, 20000.0, "Hz", "log", dec=0)
add("dchigh", "DC High", 28.0, 20.0, 160.0, "Hz", "log", dec=0)

col("TONE")
add("low", "Low", 1.5, -12.0, 12.0, "dB", "float", dec=1)
add("mid", "Mid", 0.0, -12.0, 12.0, "dB", "float", dec=1)
add("high", "High", 0.0, -12.0, 12.0, "dB", "float", dec=1)
add("width", "Width", 115.0, 0.0, 200.0, "%", "float", dec=0)

# Page 5: ENV (F4 sub 0) - Envelopes & Dual Synced LFOs
page("ENV")
col("AMP ENV")
adsr("a", "Amp", 4, 650, 82.0, 420)
col("MOD ENV")
adsr("m", "Mod", 8, 520, 15.0, 380)
for n in (1, 2):
    col("LFO %d" % n)
    add("l%drate" % n, "LFO %d Rate" % n, 1.2 if n == 1 else 0.35, 0.02, 30.0, "Hz", "log", dec=2)
    choice("l%dshape" % n, "LFO %d Shape" % n, LSHAPES, 0 if n == 1 else 4)
    choice("l%dsync" % n, "LFO %d Sync" % n, SYNC, 0)
    add("l%dfade" % n, "LFO %d Fade" % n, 0.0, 0.0, 5000.0, "ms", "float", dec=0)

# Page 6: MOD (F4 sub 1) - 4-Slot Bipolar Modulation Matrix
page("MOD")
mod_defaults = [
    (8, 1, 35.0),   # Wheel -> Var A
    (9, 9, 25.0),   # Pressure -> Cutoff
    (1, 2, 0.0),    # LFO 1 -> Var B
    (5, 9, 0.0),    # ByteCV -> Cutoff
]
for n, (s, d, a) in enumerate(mod_defaults, 1):
    col("SLOT %d" % n)
    choice("m%dsrc" % n, "Mod %d Source" % n, SRC, s)
    choice("m%ddst" % n, "Mod %d Target" % n, DST, d)
    add("m%damt" % n, "Mod %d Amount" % n, a, -100.0, 100.0, "%", "float", dec=1)

# Page 7: FX (F5 sub 0) - Chorus, Synced Delay, Shimmer Reverb, Play
page("FX")
col("CHORUS")
add("chorus", "Chorus", 18.0, 0.0, 100.0, "%", "float", dec=1)
add("chrate", "Ch Rate", 0.45, 0.05, 8.0, "Hz", "log", dec=2)
add("chdepth", "Ch Depth", 45.0, 0.0, 100.0, "%", "float", dec=1)
add("chspread", "Ch Spread", 75.0, 0.0, 100.0, "%", "float", dec=1)

col("DELAY")
add("dmix", "Delay Mix", 16.0, 0.0, 100.0, "%", "float", dec=1)
choice("dtime", "Delay Time", DTIMES, 5)
add("dfb", "Delay Fb", 36.0, 0.0, 92.0, "%", "float", dec=1)
add("dtone", "Delay Tone", 58.0, 0.0, 100.0, "%", "float", dec=1)

col("REVERB")
add("rmix", "Reverb", 22.0, 0.0, 100.0, "%", "float", dec=1)
add("rsize", "Rev Size", 64.0, 0.0, 100.0, "%", "float", dec=1)
add("rdamp", "Rev Damp", 42.0, 0.0, 100.0, "%", "float", dec=1)
add("rshim", "Shimmer", 12.0, 0.0, 100.0, "%", "float", dec=1)

col("PLAY")
choice("voices", "Voices", VOICES, 3)
add("glide", "Glide", 0.0, 0.0, 2000.0, "ms", "float", dec=0)
add("bend", "Bend", 2, 1, 24, "st", "int", dec=0)
add("vellevel", "Vel Level", 45.0, 0.0, 100.0, "%", "float", dec=1)

# Extra: MUTATE button & amount on BYTEZ page (outside Q-Links)
page("EXTRA")
col("MUTATE")
add("mutate", "Mutate", 0, 0, 1, "", "bool", dec=0)
add("mutateamt", "Mutate Amt", 65.0, 0.0, 100.0, "%", "float", dec=0)

# Live display parameters: 8 live phosphor CRT bit-bus / waveform energy bars (non-automatable, not on Q-Links)
LIVE = 8
page("LIVE")
col("LIVE")
for i in range(LIVE):
    add("bit%d" % i, "Bit %d" % i, 0.0, 0.0, 1.0, "", "float", dec=2)

# Page 8: BENT (F6 sub 0) - Last 8 user parameters (REV GC-98). Bend Off = bit-identical to stock.
page("BENT")
col("MOD A")
add("b_clock", "Xtal Sag", 0.0, 0.0, 100.0, "%", "float", dec=1)
add("b_flip", "Bit Flip", 0.0, 0.0, 100.0, "%", "float", dec=1)
add("b_bus", "Addr Short", 0.0, 0.0, 100.0, "%", "float", dec=1)
add("b_starve", "Rail Starve", 0.0, 0.0, 100.0, "%", "float", dec=1)

col("MOD B")
add("b_cross", "Bus Leak", 0.0, 0.0, 100.0, "%", "float", dec=1)
add("b_latch", "Glitch Hold", 0.0, 0.0, 100.0, "%", "float", dec=1)
choice("b_chip", "ALU Chip", CHIPS, 0)
add("b_bend", "Bend", 0, 0, 1, "", "bool", dec=0)

ID = {p[0]: i for i, p in enumerate(params)}
LIVE_START = ID["bit0"]
BENT_START = ID["b_clock"]
TABS = [
    ("BYTEZ", 0, 0),
    ("COMPOSE", 1, 0), ("LAYER B", 1, 1),
    ("FILTER", 2, 0),
    ("ENV", 3, 0), ("MOD", 3, 1),
    ("FX", 4, 0),
    ("BENT", 5, 0),
]


def generate():
    p = json.loads((root / "plugin.json").read_text(encoding="utf-8"))
    p.update(
        name="Bytez",
        manufacturer="GreasyCratez",
        kind="instrument",
        version=VERSION,
        uid=UID,
        url="https://greasy.wtf/cratez",
        description=DESCRIPTION,
    )
    (root / "plugin.json").write_text(json.dumps(p, indent=2) + "\n", encoding="utf-8")

    enum_str = ", ".join("k" + a[0] for a in params)
    counts = (
        "constexpr int kLiveStart = k%s, kLive = %d, kBentStart = k%s, "
        "kFormulas = %d, kBFormulas = %d, kModes = %d, kCores = %d, "
        "kOps1 = %d, kOps2 = %d, kJoinOps = %d, kVLinks = %d, "
        "kLoopModes = %d, kLoopLens = %d, kLoopDirs = %d, kBRoles = %d, "
        "kCvDsts = %d, kFTypes = %d, kSubWaves = %d, kLShapes = %d, "
        "kSyncs = %d, kSources = %d, kTargets = %d, kDTimes = %d, "
        "kVoices = %d, kChips = %d;"
        % (params[LIVE_START][0], LIVE, params[BENT_START][0],
           len(FORMULAS), len(BFORMULAS), len(MODES), len(CORES),
           len(OPS1), len(OPS2), len(JOINOPS), len(VLINKS),
           len(LOOPMODES), len(LOOPLENS), len(LOOPDIRS), len(BROLES),
           len(CVDSTS), len(FTYPES), len(SUBWAVES), len(LSHAPES),
           len(SYNC), len(SRC), len(DST), len(DTIMES),
           len(VOICES), len(CHIPS))
    )
    src = [
        "// Written by tools/panel.py: do not edit. The order and the ids are permanent.",
        "#pragma once",
        '#include "mpc_plugin.h"',
        "namespace bz {",
        "enum Param { " + enum_str + ", Count };",
        counts,
        "inline mpc::Param descriptor(int i) {",
        "    switch (i) {",
    ]
    for i, (pid, name, v, lo, hi, u, k, c, dec) in enumerate(params):
        if k == "choice":
            a = "{" + ",".join(json.dumps(t) for t in c) + "}," + str(v)
            src.append('    case %d: return mpc::choiceParam("%s","%s",%s);' % (i, pid, name, a))
        elif k == "bool":
            src.append('    case %d: return mpc::boolParam("%s","%s",false);' % (i, pid, name))
        elif k == "int":
            src.append('    case %d: return mpc::intParam("%s","%s",%d,%d,%d,"%s");' % (i, pid, name, int(lo), int(hi), int(v), u))
        elif k == "log":
            src.append('    case %d: return mpc::logParam("%s","%s",%.6ff,%.6ff,%.6ff,"%s",%d);' % (i, pid, name, float(lo), float(hi), float(v), u, dec))
        else:
            src.append('    case %d: return mpc::floatParam("%s","%s",%.6ff,%.6ff,%.6ff,"%s",%d);' % (i, pid, name, float(lo), float(hi), float(v), u, dec))
    src += ["    default: return {};", "    }", "}", "}"]
    (root / "src/bz_params.h").write_text("\n".join(src) + "\n", encoding="utf-8")
    print("panel: %d parameters (%d sound/bent + %d display), %d tabs on 6 keys" % (
        len(params), len(params) - LIVE, LIVE, len(TABS)))


if __name__ == "__main__":
    generate()
