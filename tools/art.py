"""Bytez artwork: crisp choice icons (filters, sub waves, LFO shapes, cores, loop dirs) and Sounds mode tile art."""
import math
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent


@lru_cache(None)
def font(size, kind="semi"):
    name = {
        "semi": "BarlowSemiCondensed-SemiBold.ttf",
        "medium": "BarlowSemiCondensed-Medium.ttf",
        "black": "TitilliumWeb-Black.ttf",
        "bold": "TitilliumWeb-Bold.ttf",
    }[kind]
    return ImageFont.truetype(str(HERE / "fonts" / name), size)


def strip(frames):
    w, h = frames[0].size
    im = Image.new("RGBA", (w, h * len(frames)))
    for i, f in enumerate(frames):
        im.paste(f, (0, i * h))
    return im


def _rand(i):
    x = (i * 2654435761 + 12345) & 0xffffffff
    x ^= x >> 16
    x = (x * 0x7feb352d) & 0xffffffff
    x ^= x >> 15
    return (x & 0xffff) / 32767.5 - 1.0


def _tile(size):
    s = 4
    im = Image.new("RGBA", (size * s, size * s))
    return im, ImageDraw.Draw(im), s


def curve_icon(ys, size, colour, steps=False):
    im, d, s = _tile(size)
    n = len(ys)
    lo, hi = min(min(ys), -1.0 if min(ys) < 0 else 0.0), max(max(ys), 1e-6)
    pad = 7 * s
    pts = [
        (pad + i * (size * s - 2 * pad) / max(1, n - 1),
         size * s - pad - (y - lo) / (hi - lo) * (size * s - 2 * pad))
        for i, y in enumerate(ys)
    ]
    if steps:
        pts = [q for a, b in zip(pts, pts[1:]) for q in (a, (b[0], a[1]))] + [pts[-1]]
    d.line(pts, fill=colour + (255,), width=int(2.2 * s), joint="curve")
    return im.resize((size, size), Image.Resampling.LANCZOS)


def core_icon(k, size, colour):
    # 0: 8-Bit (stairstep), 1: Signed (bipolar steps), 2: Liquid (smooth wave),
    # 3: Float (pure sine), 4: 1-Bit (PWM square), 5: Dual (layered wave)
    if k == 0:
        return curve_icon([-0.9, -0.4, 0.2, 0.8, -0.6, 0.0, 0.5, 0.9], size, colour, steps=True)
    if k == 1:
        return curve_icon([0.8, 0.2, -0.8, -0.2, 0.9, 0.4, -0.9, -0.4], size, colour, steps=True)
    if k == 2:
        return curve_icon([math.sin(2 * math.pi * i / 32) * 0.75 + 0.25 * math.sin(6 * math.pi * i / 32) for i in range(33)], size, colour)
    if k == 3:
        return curve_icon([math.sin(2 * math.pi * i / 32) for i in range(33)], size, colour)
    if k == 4:
        return curve_icon([1, 1, -1, 1, -1, -1, 1, -1], size, colour, steps=True)
    return curve_icon([math.sin(2 * math.pi * i / 24) * 0.65 + (0.35 if (i // 3) % 2 == 0 else -0.35) for i in range(25)], size, colour)


def loopdir_icon(k, size, colour):
    # 0: Forward, 1: Reverse, 2: PingPong, 3: Chaos
    if k == 0:
        return curve_icon([i / 16.0 for i in range(17)], size, colour)
    if k == 1:
        return curve_icon([1.0 - i / 16.0 for i in range(17)], size, colour)
    if k == 2:
        return curve_icon([i / 8.0 if i <= 8 else (16 - i) / 8.0 for i in range(17)], size, colour)
    return curve_icon([_rand(i * 5 + 3) * 0.5 + 0.5 for i in range(9)], size, colour, steps=True)


def icons(kind, size, colour):
    m = 48
    if kind == "core":
        return strip([core_icon(k, size, colour) for k in range(6)])
    if kind == "loopdir":
        return strip([loopdir_icon(k, size, colour) for k in range(4)])
    if kind == "subwave":
        tri = lambda p: 4 * p if p < 0.25 else 2 - 4 * p if p < 0.75 else 4 * p - 4
        return strip([
            curve_icon([math.sin(2 * math.pi * i / m) for i in range(m + 1)], size, colour),
            curve_icon([tri(i / m) for i in range(m + 1)], size, colour),
            curve_icon([1.0 if (2 * i / m) % 1 < 0.5 else -1.0 for i in range(m + 1)], size, colour),
        ])
    if kind == "lshape":
        tri = lambda p: 4 * p if p < 0.25 else 2 - 4 * p if p < 0.75 else 4 * p - 4
        return strip([
            curve_icon([math.sin(2 * math.pi * i / m) for i in range(m + 1)], size, colour),
            curve_icon([tri(i / m) for i in range(m + 1)], size, colour),
            curve_icon([1 - 2 * ((2 * i / m) % 1) for i in range(m + 1)], size, colour),
            curve_icon([1.0 if (2 * i / m) % 1 < 0.5 else -1.0 for i in range(m + 1)], size, colour),
            curve_icon([_rand(k + 3) for k in range(7)], size, colour, steps=True),
            curve_icon([sum(math.sin(2 * math.pi * (a * i / m + b)) * c
                            for a, b, c in ((1, 0.1, 0.6), (2.3, 0.4, 0.3), (3.7, 0.7, 0.2)))
                        for i in range(m + 1)], size, colour),
        ])
    if kind == "ftype":
        lp = lambda u, order: 1.0 / math.sqrt(1.0 + (u / 0.55) ** (2 * order))
        dim = tuple(int(c * 0.45) for c in colour)
        return strip([
            curve_icon([0.5, 0.5], size, dim),
            curve_icon([lp(i / m, 2) for i in range(m + 1)], size, colour),
            curve_icon([lp(i / m, 4) for i in range(m + 1)], size, colour),
            curve_icon([math.exp(-((i / m - 0.5) / 0.13) ** 2) for i in range(m + 1)], size, colour),
            curve_icon([1.0 - lp(i / m, 2) for i in range(m + 1)], size, colour),
            curve_icon([1.0 - 0.95 * math.exp(-((i / m - 0.5) / 0.09) ** 2) for i in range(m + 1)], size, colour),
        ])
    return strip([curve_icon([0.0, 0.0], size, colour)])


def tile_art(w=810, h=330):
    """Phosphor emerald-mint & amber Sierpinski fractal math graphic for the MPC Sounds mode tile."""
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    u, v = xx / float(w), yy / float(h)
    c0 = np.array((8, 22, 24), np.float32)
    c1 = np.array((12, 46, 38), np.float32)
    c2 = np.array((46, 178, 124), np.float32)
    c3 = np.array((212, 146, 52), np.float32)
    rgb = c0 * (1 - u)[:, :, None] + c1 * u[:, :, None]
    glow1 = np.exp(-((u - 0.38) ** 2 * 4.5 + (v - 0.48) ** 2 * 4.0))
    glow2 = np.exp(-((u - 0.72) ** 2 * 6.0 + (v - 0.55) ** 2 * 5.0))
    rgb += c2 * glow1[:, :, None] * 0.65 + c3 * glow2[:, :, None] * 0.42
    im = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8), "RGB").convert("RGBA")

    ov = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(ov)

    # Subtle Sierpinski bitwise lattice in background
    cell = 10
    for gy in range(0, h // cell):
        for gx in range(0, w // cell):
            if (gx & gy) == 0:
                x0, y0 = gx * cell, gy * cell
                d.rectangle([x0 + 2, y0 + 2, x0 + cell - 2, y0 + cell - 2], fill=(92, 242, 168, 28))

    # Sweeping glowing bytebeat stepped oscilloscope trace across tile
    pts = []
    for ix in range(0, w, 6):
        t = ix * 3
        val = ((t * ((t >> 6) | (t >> 8))) & 255) / 127.5 - 1.0
        y = h * 0.52 - val * (h * 0.32) * (0.4 + 0.6 * math.sin(math.pi * ix / w))
        pts.append((ix, y))
    for wid, al in ((14, 24), (7, 78), (3, 210)):
        d.line(pts, fill=(92, 242, 168, al), width=wid)
    # Secondary amber harmonic trace
    pts2 = [(ix, h * 0.52 - math.sin(ix * 0.032) * math.cos(ix * 0.011) * h * 0.28) for ix in range(0, w, 6)]
    for wid, al in ((9, 22), (3, 145)):
        d.line(pts2, fill=(255, 192, 88, al), width=wid)

    im.alpha_composite(ov)
    return im.convert("RGB")
