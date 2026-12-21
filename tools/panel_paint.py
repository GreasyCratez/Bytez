"""panel_paint.py - silkscreen print on Bytez's smoked petrol-obsidian panel + exposed BENT PCB (3x screen pixels).

    python tools/panel_paint.py     writes tools/chassis/print_<page>.png and print_key.png

Crisp ivory & phosphor mint-emerald ink on deep petrol-slate metal, with warm amber accents on Layer B and the
MUTATE key. BENT page draws an authentic exposed petrol-emerald circuit board (REV GC-98, Sierpinski copper
mascot, IC chips, bodge wires, white paint-marker notes). Uses gc_mark.stamp for the Greasy.wtf logo (never text).
"""
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_mark  # noqa: E402
import panel  # noqa: E402
import panel_geom as G  # noqa: E402

S = 3
PANEL = (17, 22, 24)
PCB_MASK = (13, 46, 36)
PCB_COPPER = (22, 68, 52)
ENIG_GOLD = (214, 178, 92)
IVORY = (238, 236, 228)
SOFT = (152, 168, 164)
MINT = (92, 242, 168)
AMBER = (255, 194, 92)
RED = (232, 64, 58)
RULE = (48, 64, 62)
OUT = os.path.join(HERE, "chassis")


def font(size, kind="semi"):
    name = {
        "semi": "BarlowSemiCondensed-SemiBold.ttf",
        "medium": "BarlowSemiCondensed-Medium.ttf",
        "black": "TitilliumWeb-Black.ttf",
        "bold": "TitilliumWeb-Bold.ttf",
    }[kind]
    return ImageFont.truetype(os.path.join(HERE, "fonts", name), int(round(size * S)))


def text(d, x, y, s, size, fill=IVORY, anchor="lm", track=0.0, kind="semi"):
    f = font(size, kind)
    if not track:
        d.text((x * S, y * S), s, font=f, fill=fill, anchor=anchor)
        return f.getlength(s) / S
    w = sum(f.getlength(c) for c in s) / S + track * (len(s) - 1)
    cx = x - w / 2.0 if anchor[0] == "m" else x - w if anchor[0] == "r" else x
    for c in s:
        d.text((cx * S, y * S), c, font=f, fill=fill, anchor="l" + anchor[1])
        cx += f.getlength(c) / S + track
    return w


def frame(d, box, title, tab_fill=IVORY, border=SOFT, text_col=PANEL):
    x0, y0, x1, y1 = box
    d.rounded_rectangle([x0 * S, y0 * S, x1 * S, y1 * S], radius=9 * S, outline=border, width=int(1.4 * S))
    f = font(19)
    w = sum(f.getlength(c) for c in title) / S + 1.8 * (len(title) - 1)
    d.rounded_rectangle([x0 * S, y0 * S, (x0 + w + 30) * S, (y0 + G.TAB_H) * S], radius=9 * S, fill=tab_fill)
    d.rectangle([x0 * S, (y0 + 12) * S, (x0 + 12) * S, (y0 + G.TAB_H) * S], fill=tab_fill)
    d.rectangle([(x0 + w + 18) * S, y0 * S, (x0 + w + 30) * S, (y0 + 12) * S], fill=tab_fill)
    text(d, x0 + 15, y0 + G.TAB_H / 2.0 - 0.5, title, 19, text_col, "lm", 1.8)


def scale(d, x, y, bipolar, steps=0, accent=MINT):
    r = G.KNOB[0] * G.PPU
    n = steps if 2 <= steps <= 10 else 11
    mid = n // 2
    for i in range(n):
        a = math.radians(-G.SWEEP / 2.0 + G.SWEEP * i / (n - 1))
        major = i in (0, n - 1) or (n % 2 == 1 and i == mid) or (2 <= steps <= 10)
        r0, r1 = r + 5, r + (12 if major else 9.5)
        p = [(x + q * math.sin(a), y - q * math.cos(a)) for q in (r0, r1)]
        col = accent if (bipolar and n % 2 == 1 and i == mid) else (IVORY if major else SOFT)
        d.line([(p[0][0] * S, p[0][1] * S), (p[1][0] * S, p[1][1] * S)],
               fill=col, width=int((2.2 if major else 1.5) * S))


def wordmark(d, x, y):
    # BYTE in crisp bone-ivory, final Z in glowing phosphor mint-emerald
    w1 = text(d, x, y, "BYTE", 31, IVORY, "lm", 5.5, "black")
    w2 = text(d, x + w1 + 5.5, y, "Z", 31, MINT, "lm", 0.0, "black")
    return x + w1 + 5.5 + w2


def header(im, d, page):
    gc_mark.stamp(im, 64 * S, int((G.HEADER_Y - 100 / gc_mark.ASPECT / 2) * S), 100 * S, IVORY)
    x = wordmark(d, 182, G.HEADER_Y - 1) + 22
    d.line([x * S, (G.HEADER_Y - 14) * S, x * S, (G.HEADER_Y + 14) * S], fill=SOFT, width=int(1.4 * S))
    text(d, x + 20, G.HEADER_Y, G.SUBTITLE[page], 21, SOFT, "lm", 0.3, "medium")
    w = text(d, G.W - 74, G.HEADER_Y, page, 22, IVORY, "rm", 3.2)
    pill_col = RED if page == "BENT" else (AMBER if page in ("LAYER B", "MOD") else MINT)
    d.rounded_rectangle([(G.W - 74 - w - 30) * S, (G.HEADER_Y - 5) * S,
                         (G.W - 74 - w - 14) * S, (G.HEADER_Y + 5) * S], radius=5 * S, fill=pill_col)
    d.line([44 * S, 57 * S, (G.W - 44) * S, 57 * S], fill=RULE, width=int(1.2 * S))


def _sierpinski(d, x, y, size, depth, fill, outline):
    if depth <= 0:
        pts = [
            (x * S, (y - size * 0.58) * S),
            ((x - size * 0.5) * S, (y + size * 0.42) * S),
            ((x + size * 0.5) * S, (y + size * 0.42) * S),
        ]
        d.polygon(pts, fill=fill, outline=outline)
        return
    h = size * 0.5
    _sierpinski(d, x, y - h * 0.29, h, depth - 1, fill, outline)
    _sierpinski(d, x - h * 0.25, y + h * 0.21, h, depth - 1, fill, outline)
    _sierpinski(d, x + h * 0.25, y + h * 0.21, h, depth - 1, fill, outline)


def draw_bent_pcb(im, d):
    """Exposed circuit-bent petrol-emerald PCB in the center bay of BENT (REV GC-98)."""
    bx0, by0, bx1, by1 = 356, G.COL_TOP, 924, G.COL_BOT
    # Solder mask board plate
    d.rounded_rectangle([bx0 * S, by0 * S, bx1 * S, by1 * S], radius=10 * S,
                        fill=PCB_MASK, outline=ENIG_GOLD, width=int(2.0 * S))
    # Subtle copper pour moats & via stitching
    for vx in range(bx0 + 18, bx1 - 14, 24):
        for vy in (by0 + 14, by1 - 14):
            d.ellipse([(vx - 3.5) * S, (vy - 3.5) * S, (vx + 3.5) * S, (vy + 3.5) * S],
                      fill=ENIG_GOLD, outline=PCB_MASK)
            d.ellipse([(vx - 1.5) * S, (vy - 1.5) * S, (vx + 1.5) * S, (vy + 1.5) * S], fill=(8, 18, 14))

    # ENIG gold signal traces from left/right mod columns into the ICs
    trace_ys = [155, 285, 415, 540]
    for ty in trace_ys:
        d.line([(bx0 * S, ty * S), ((bx0 + 52) * S, ty * S), ((bx0 + 82) * S, (ty + 18) * S)],
               fill=ENIG_GOLD, width=int(2.2 * S))
        d.line([(bx1 * S, ty * S), ((bx1 - 52) * S, ty * S), ((bx1 - 82) * S, (ty - 16) * S)],
               fill=ENIG_GOLD, width=int(2.2 * S))
        for px in (bx0 + 16, bx1 - 16):
            d.ellipse([(px - 4.5) * S, (ty - 4.5) * S, (px + 4.5) * S, (ty + 4.5) * S], fill=ENIG_GOLD)

    # Copper-etched Sierpinski fractal pyramid mascot (tone-on-tone copper + gold hairline)
    _sierpinski(d, 640, 316, 224, 3, PCB_COPPER, (84, 134, 102))

    # DIP IC silkscreen & dark epoxy bodies: U1 MATH ROM + U2 ALU + Y1 8.000 MHz Crystal
    def dip_ic(x0, y0, x1, y1, ref, label):
        d.rectangle([x0 * S, y0 * S, x1 * S, y1 * S], fill=(18, 20, 22), outline=IVORY, width=int(1.4 * S))
        # Gold pins top & bottom
        for px in range(x0 + 14, x1 - 10, 18):
            d.rectangle([(px - 3) * S, (y0 - 7) * S, (px + 3) * S, y0 * S], fill=ENIG_GOLD)
            d.rectangle([(px - 3) * S, y1 * S, (px + 3) * S, (y1 + 7) * S], fill=ENIG_GOLD)
        text(d, (x0 + x1) / 2.0, (y0 + y1) / 2.0 - 9, ref, 16, ENIG_GOLD, "mm", 1.2, "bold")
        text(d, (x0 + x1) / 2.0, (y0 + y1) / 2.0 + 11, label, 15, IVORY, "mm", 0.8, "semi")

    dip_ic(428, 108, 624, 174, "U1  27C256", "MATH ROM")
    dip_ic(656, 108, 852, 174, "U2  74HC181", "8-BIT ALU")

    # Crystal can Y1
    d.rounded_rectangle([580 * S, 412 * S, 700 * S, 456 * S], radius=12 * S,
                        fill=(164, 172, 170), outline=IVORY, width=int(1.5 * S))
    text(d, 640, 434, "Y1  8.000 MHz", 15, (20, 24, 24), "mm", 0.5, "bold")

    # Hand-wired bodge wires routed cleanly around the silkscreen notes (zero text overlap)
    wires = [
        ([(378, 155), (412, 132), (428, 132)], RED),
        ([(552, 174), (566, 206), (566, 396), (580, 428)], AMBER),
        ([(728, 174), (714, 206), (714, 396), (700, 428)], MINT),
        ([(902, 155), (874, 132), (852, 132)], RED),
        ([(378, 540), (496, 540), (546, 488), (580, 444)], MINT),
        ([(902, 540), (836, 492), (700, 444)], AMBER),
    ]
    for pts, col in wires:
        spts = [(x * S, y * S) for x, y in pts]
        d.line(spts, fill=(8, 12, 10), width=int(5.0 * S), joint="curve")
        d.line(spts, fill=col, width=int(3.0 * S), joint="curve")
        for px, py in (pts[0], pts[-1]):
            d.ellipse([(px - 5) * S, (py - 5) * S, (px + 5) * S, (py + 5) * S], fill=(214, 220, 218))

    # Red "WARRANTY VOID IF BENT" sticker badge
    d.rounded_rectangle([386 * S, 472 * S, 566 * S, 512 * S], radius=4 * S, fill=RED, outline=IVORY, width=int(1.2 * S))
    text(d, 476, 492, "WARRANTY VOID IF BENT", 14, IVORY, "mm", 0.6, "bold")

    # Plain-word circuit-bend notes printed cleanly in PCB white silkscreen
    notes_l = [
        ("XTAL SAG:", "clock droop & jitter"),
        ("BIT FLIP:", "random data-bus XOR"),
        ("ADDR SHORT:", "skips t address bits"),
        ("RAIL STARVE:", "sputter DAC sag"),
    ]
    notes_r = [
        ("BUS LEAK:", "L/R logic crosstalk"),
        ("GLITCH HOLD:", "bus latch freezes"),
        ("ALU CHIP:", "Stock / CMOS / Overclk"),
        ("BEND OFF:", "100% bit-identical"),
    ]
    y = 216
    for k, v in notes_l:
        text(d, 382, y, k, 15, MINT, "lm", 0.4, "bold")
        text(d, 382, y + 18, v, 15, IVORY, "lm", 0.2, "medium")
        y += 58
    y = 216
    for k, v in notes_r:
        text(d, 744, y, k, 15, AMBER, "lm", 0.4, "bold")
        text(d, 744, y + 18, v, 15, IVORY, "lm", 0.2, "medium")
        y += 58

    # Board legend centered cleanly inside bottom of PCB with Greasy.wtf mark
    gc_mark.stamp(im, 536 * S, 534 * S, 92 * S, IVORY)
    text(d, 640, 550, "BYTEZ  REV GC-98  + mods", 16, ENIG_GOLD, "lm", 0.8, "bold")
    text(d, 640, 594, "(c) GreasyCratez  *  HAND-WIRED IN THE CRATES", 15, SOFT, "mm", 0.8, "medium")


def paint(page):
    im = Image.new("RGB", (G.W * S, G.H * S), PANEL)
    d = ImageDraw.Draw(im)
    header(im, d, page)
    if page == "BENT":
        draw_bent_pcb(im, d)
    for caption, box, col in G.columns(page):
        if page == "BENT":
            frame(d, box, caption, tab_fill=RED if caption == "MOD B" else ENIG_GOLD, border=ENIG_GOLD, text_col=PANEL)
        else:
            frame(d, box, caption)
    if page == "BYTEZ":
        frame(d, G.SCOPE_FRAME, "MATH SCOPE")
        text(d, 448, 77, "LIVE CRT", 18, MINT, "rm", 2.0)
        frame(d, G.MUTATE_FRAME, "MUTATE")
    for i, cell in G.cells(page):
        p = G.parts(cell)
        par = panel.params[i]
        pid = par[0]
        choices = len(par[7]) if par[6] == "choice" else 0
        acc = RED if pid == "b_bend" else (AMBER if page in ("LAYER B", "MOD", "BENT") else MINT)
        scale(d, p["knob"][0], p["knob"][1], par[3] < 0, choices, accent=acc)
        lbl = G.short(i)
        lbl_col = RED if pid == "b_bend" else (AMBER if pid == "mutateamt" else IVORY)
        text(d, p["name"][0], p["name"][1], lbl, 21, lbl_col, "lm", 1.2)
    for box, title, x, y, lines in G.notes(page):
        if box:
            frame(d, box, title)
        for line in lines:
            text(d, x, y, line, 20, SOFT, "lm", 0.2, "medium")
            y += 27
    im.save(os.path.join(OUT, "print_%s.png" % page.lower().replace(" ", "_")))


def key_print():
    """The backlit MUTATE lamp key cap: glowing warm-amber glass with crisp f(t) spark mark."""
    kx0, ky0, kx1, ky1 = G.MUTATE_KEY
    w, h = kx1 - kx0, ky1 - ky0
    im = Image.new("RGB", (w * S, h * S), (220, 146, 48))
    d = ImageDraw.Draw(im)
    for y in range(h * S):
        t = abs(y / (h * S - 1.0) - 0.5) * 2.0
        col = tuple(int(a + (b - a) * t * t) for a, b in zip((255, 204, 102), (186, 114, 36)))
        d.line([0, y, w * S, y], fill=col)
    ink = (28, 22, 12)
    cx, cy = w / 2.0, 38.0
    # Crisp bitwise square-wave + f(t) emblem
    pts = [
        (cx - 30, cy + 8), (cx - 18, cy + 8), (cx - 18, cy - 10),
        (cx - 4, cy - 10), (cx - 4, cy + 12), (cx + 10, cy + 12),
        (cx + 10, cy - 12), (cx + 22, cy - 12), (cx + 22, cy + 4), (cx + 30, cy + 4),
    ]
    d.line([(px * S, py * S) for px, py in pts], fill=ink, width=int(3.2 * S))
    text(d, cx, 78, "MUTATE", 26, ink, "mm", 2.0, "black")
    im.save(os.path.join(OUT, "print_key.png"))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    for page in G.PAGES:
        paint(page)
    key_print()
    print("print: %d pages + mutate key" % len(G.PAGES))
