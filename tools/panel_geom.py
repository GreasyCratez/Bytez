"""panel_geom.py - where everything sits on Bytez's eight pages, in final screen pixels (1280 x 628).

The print painter (panel_paint.py), the Blender bake (render_plates.py) and the skin (make_skin.py) all read this one
file, so the art, the hardware and the touch areas cannot drift apart. It needs only panel.py.
"""
import math
import panel

W, H = 1280, 628
PPU = 100.0
TILT = 15.0
CT = math.cos(math.radians(TILT))
PANEL_Z = 0.42
CHEEK = 36
KNOB = (0.33, 0.37)
CAP = 0.56
SWEEP = 270.0

HEADER_Y = 32
COL_TOP, COL_BOT = 64, 620
TAB_H = 26
ROW0, PITCH, CELL_H = 98, 129, 124
WIN_H = 42


def columns_x(page):
    """(x of the first column, column width, gap)."""
    if page == "BYTEZ":
        return (470, 250, 8)
    if page == "BENT":
        return (44, 292, 608)   # Left MOD A col + spacious exposed PCB center + Right MOD B col
    return (44, 292, 8)


def cell_rect(page, c, r):
    x0, w, gap = columns_x(page)
    x = x0 + (w + gap) * c
    return (x + 5, ROW0 + PITCH * r, x + w - 5, ROW0 + PITCH * r + CELL_H)


def parts(cell):
    x0, y0, x1, y1 = cell
    return dict(
        knob=(x0 + 50, y0 + 66),
        name=(x0 + 104, y0 + 36),
        window=(x0 + 100, y0 + 56, x1 - 5, y0 + 56 + WIN_H),
    )


# ---- BYTEZ page left centerpiece (Math Scope CRT + MUTATE lamp key) ---------------------------------------
SCOPE_FRAME = (44, COL_TOP, 462, 422)
SCOPE_GLASS = (58, 98, 448, 408)          # 390 x 310 dark recessed phosphor CRT glass
MUTATE_FRAME = (44, 430, 462, COL_BOT)
MUTATE_KEY = (60, 484, 212, 594)          # backlit warm-amber hardware lamp key
MUTATE_CELL = (222, 474, 457, 474 + CELL_H)

# ---- Pages & Subtitles ------------------------------------------------------------------------------------
PAGES = [t[0] for t in panel.TABS]

SUBTITLE = {
    "BYTEZ": "one-line math synthesis: 24 formulas, composer & recursion",
    "COMPOSE": "live 3-stage visual formula builder, stereo math & loop window",
    "LAYER B": "second bytebeat layer: mix, bitwise XOR, ring mod & ByteCV",
    "FILTER": "resonant analog filter, wavefolder, clean sub & tone",
    "ENV": "envelopes and tempo-synced LFOs",
    "MOD": "modulation: four bipolar routes with ByteCV source",
    "FX": "chorus, tempo-synced delay, shimmer reverb & voicing",
    "BENT": "exposed ALU mod board (REV GC-98) - Bend Off = stock",
}

NOTES = {
    "LAYER B": [
        (3, [
            "DUAL MATH ENGINE",
            "Pick any formula on B FORM",
            "to layer a second equation",
            "against Layer A.",
            "",
            "B ROLE MODES",
            "Mix: clean parallel blend.",
            "XOR: raw bitwise cross-logic",
            "directly on Layer A's word.",
            "Ring Mod: metallic multiply.",
            "ByteCV: slow clock steps",
            "any knob or Mod slot!",
            "",
            "Try ByteCV -> Cutoff or",
            "Var A for self-playing",
            "generative patterns.",
        ]),
    ],
    "MOD": [
        (0, ["Route Wheel or LFO to", "Var A / B / C to morph", "the equation live."]),
        (1, ["ByteCV turns Layer B", "into a slow algorithmic", "stepped modulator."]),
        (2, ["Modulate Loop St in", "256/1024 len mode to", "scan math wavetables."]),
        (3, ["Amount is bipolar (+/-).", "Try Recurs or Stereo Dt", "for wild stereo blooms."]),
    ],
}

PREFIX = (
    "Mod 1 ", "Mod 2 ", "Mod 3 ", "Mod 4 ",
    "LFO 1 ", "LFO 2 ",
    "Amp ", "Mod ",
    "Ch ", "Delay ", "Rev ",
    "B ", "CV ", "Flt ", "Loop ",
)

ICONS = {
    "ftype": "ftype",
    "subwave": "subwave",
    "l1shape": "lshape",
    "l2shape": "lshape",
    "core": "core",
    "loopdir": "loopdir",
}


def short(i):
    pid = panel.params[i][0]
    name = panel.params[i][1]
    if pid == "mutateamt":
        return "MUTATE AMT"
    if pid == "b_bend":
        return "BEND MASTER"
    if pid == "mode":
        return "MODE"
    if pid == "vlink":
        return "VAR LINK"
    if pid == "joinop":
        return "JOIN OP"
    if pid == "bitfold":
        return "BIT FOLD"
    if pid == "stereodt":
        return "STEREO DT"
    if pid == "bform":
        return "FORMULA"
    if pid == "bvara":
        return "VAR A"
    if pid == "bvarb":
        return "VAR B"
    if pid == "blevel":
        return "LEVEL"
    if pid == "brole":
        return "ROLE"
    if pid == "bratio":
        return "RATIO"
    if pid == "bbits":
        return "BITS"
    if pid == "bpan":
        return "PAN"
    if pid == "cvrate":
        return "RATE"
    if pid == "cvdst":
        return "TARGET"
    if pid == "cvdepth":
        return "DEPTH"
    if pid == "cvslew":
        return "SLEW"
    if pid == "dmix":
        return "MIX"
    if pid == "dtime":
        return "TIME"
    if pid == "dfb":
        return "FEEDBACK"
    if pid == "dtone":
        return "TONE"
    if pid == "rmix":
        return "MIX"
    if pid == "rsize":
        return "SIZE"
    if pid == "rdamp":
        return "DAMP"
    if pid == "rshim":
        return "SHIMMER"
    for pre in PREFIX:
        if name.startswith(pre):
            name = name[len(pre):]
            break
    return name.upper()


def columns(page):
    """Yield (caption, frame_box, [(param_index, cell_box), ...]) for page."""
    x0, w, gap = columns_x(page)
    for c, (caption, slots) in enumerate(panel.pages[page]):
        x = x0 + (w + gap) * c
        yield caption, (x, COL_TOP, x + w, COL_BOT), [(i, cell_rect(page, c, r)) for r, i in enumerate(slots)]


def cells(page):
    """Yield every (param_index, cell_box) with a knob + value window on page."""
    if page == "BYTEZ":
        yield panel.ID["mutateamt"], MUTATE_CELL
    for _, _, col in columns(page):
        yield from col


def notes(page):
    """Yield (frame_box_or_None, title, x, y, lines) for printed guide copy."""
    x0, w, gap = columns_x(page)
    for c, lines in NOTES.get(page, ()):
        x = x0 + (w + gap) * c
        if page == "MOD":
            yield None, "", x + 16, ROW0 + PITCH * 3 + 18, lines
        else:
            yield (x, COL_TOP, x + w, COL_BOT), "GUIDE", x + 18, ROW0 + 18, lines
