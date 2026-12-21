"""scope.py - Live Bytebeat CRT Math Scope art for Bytez Page 1 (390 x 310 glass).

Layers composited back-to-front inside G.SCOPE_GLASS:
  1. Static dark-phosphor CRT graticule, header labels, 8-bit bus labels (D7..D0), and status track
  2. 25-frame Formula Signature Waveform strip (bound to Formula parameter: instantly shows each equation's math!)
  3. 8 live glowing phosphor bit-bus bars (17 frames each, bound to live display params bit0..bit7)
  4. Animated phosphor scanline / math heartbeat indicator (24 frames, self-running animated=True)
  5. Live Bit-Depth / Recursion indicator bar (16 frames, bound to Bits)
  6. Curved CRT glass reflection sheen overlay
"""
import math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = Path(__file__).resolve().parent
W, H = 390, 310
MINT = (92, 242, 168)
AMBER = (255, 194, 92)
SOFT = (128, 178, 152)

WAVE_BOX = (14, 34, W - 14, 152)    # 362 x 118 formula signature oscilloscope window
BUS_Y0, BUS_Y1 = 166, 244           # 8 live D7..D0 phosphor bit-bus bars
BIT_FRAMES = 17
SCAN_FRAMES = 24


def _font(size, bold=True):
    name = "BarlowSemiCondensed-SemiBold.ttf" if bold else "BarlowSemiCondensed-Medium.ttf"
    return ImageFont.truetype(str(HERE / "fonts" / name), size)


def field():
    """Static CRT oscilloscope glass grid, 8-bit bus sockets, and Bit-Depth bar track."""
    im = Image.new("RGBA", (W, H), (6, 13, 11, 244))
    d = ImageDraw.Draw(im)

    # Subtle phosphor oscilloscope graticule inside wave area
    wx0, wy0, wx1, wy1 = WAVE_BOX
    for x in range(wx0 + 24, wx1, 30):
        d.line([(x, wy0), (x, wy1)], fill=(38, 92, 68, 48), width=1)
    for y in range(wy0 + 20, wy1, 24):
        d.line([(wx0, y), (wx1, y)], fill=(38, 92, 68, 48), width=1)
    ym = (wy0 + wy1) // 2
    d.line([(wx0, ym), (wx1, ym)], fill=(68, 148, 108, 78), width=1)
    d.rounded_rectangle([wx0, wy0, wx1, wy1], radius=4, outline=(52, 112, 84, 120), width=1)

    # Top legends
    fs = _font(12, True)
    d.text((16, 14), "f(t) MATH CRT", font=fs, fill=MINT + (215,), anchor="lt")
    d.text((W - 16, 14), "8-BIT DATA BUS", font=fs, fill=AMBER + (215,), anchor="rt")

    # 8-bit bus slots (D7 .. D0)
    col_w = 38
    gap = 7
    total_w = 8 * col_w + 7 * gap
    bx0 = (W - total_w) // 2
    fb = _font(12, True)
    for k in range(8):
        x = bx0 + k * (col_w + gap)
        d.rounded_rectangle([x, BUS_Y0, x + col_w, BUS_Y1], radius=4,
                            fill=(10, 20, 17, 235), outline=(46, 94, 72, 130), width=1)
        # Resting faint segment ticks
        for seg in range(6):
            sy = BUS_Y1 - 10 - seg * 11
            d.rectangle([x + 6, sy, x + col_w - 6, sy + 6], fill=(24, 52, 42, 130))
        d.text((x + col_w // 2, BUS_Y1 + 12), "D%d" % (7 - k), font=fb, fill=SOFT + (205,), anchor="mm")

    # Bottom Bit-Depth / Resolution bar
    d.line([(16, 266), (W - 16, 266)], fill=(48, 96, 76, 110), width=1)
    d.text((18, 286), "1-BIT", font=_font(13, True), fill=AMBER + (225,), anchor="lm")
    d.text((W - 18, 286), "16-BIT HD", font=_font(13, True), fill=MINT + (225,), anchor="rm")
    d.rounded_rectangle([64, 279, W - 82, 293], radius=7, fill=(10, 18, 16, 240), outline=(64, 118, 94, 150), width=1)
    return im


def _sample_formula_vis(idx, t):
    """Lightweight Python mirror of the 25 formulas for crisp CRT oscilloscope signature plots."""
    a, b, c, d = 128, 96, 64, 48
    if idx == 0:
        return ((t * (((t >> 12) & (t >> 13)) | 4)) ^ (t >> 6)) & 255
    if idx == 1:
        return ((t * ((t >> 9) | (t >> 10))) & 54) & 255
    if idx == 2:
        return (((t * 9) & (t >> 7)) | ((t * 5) & (t >> 10))) & 255
    if idx == 3:
        return (t * (((t >> 12) | (t >> 8)) & (63 & (t >> 5)))) & 255
    if idx == 4:
        return (((t >> 6) * (t & (t >> 9))) ^ ((t * 3) & (t >> 7))) & 255
    if idx == 5:
        return (((t * 3) ^ ((t * 4) >> 2)) + ((t & 192) >> 1)) & 255
    if idx == 6:
        return (((t * (1 + ((t >> 12) & 7))) % 160) * 2) & 255
    if idx == 7:
        return ((t & (t >> 8)) * (1 + ((t >> 11) & 7))) & 255
    if idx == 8:
        return (((t * (t >> 5)) if (t & 511) < 220 else ((t * 19) ^ (t >> 3)))) & 255
    if idx == 9:
        mod = ((t * 5) >> 5) & 255
        return (t + ((mod * 130) >> 5)) & 255
    if idx == 10:
        return (((t & 255) + ((t * 3 >> 1) & 255) + ((t * 5 >> 2) & 255)) // 3) & 255
    if idx == 11:
        return ((t * 5) ^ ((t * 7) >> 1)) & 255
    if idx == 12:
        env = 255 - ((t >> 4) & 255)
        return ((((t & 255) + ((t * 6 // 5) & 255)) >> 1) * env) >> 8
    if idx == 13:
        return ((t % 144) + (t % 112)) & 255
    if idx == 14:
        return ((t >> 1) + ((t >> 2) & (t >> 9))) & 255
    if idx == 15:
        return (72 if (t & 128) else 0) + (48 if ((t * 2) & 128) else 0) + (40 if ((t * 3) & 128) else 0)
    if idx == 16:
        return ((t * ((t >> 9) | 1)) & ((t >> 5) | 31)) & 255
    if idx == 17:
        return (((t & 255) + (((t * 264) >> 8) & 255) + (((t * 248) >> 8) & 255)) // 3) & 255
    if idx == 18:
        ph = (t % 256) / 256.0
        w = math.sin(2 * math.pi * ph + 0.55 * math.sin(4 * math.pi * ph))
        return int((w + 1.0) * 127.5)
    if idx == 19:
        pos = (t % 256) / 256.0
        w = math.exp(-pos * 3.0) * math.sin(2 * math.pi * pos * 5.0)
        return int((w + 1.0) * 127.5)
    if idx == 20:
        ph = t / 256.0
        w = 0.5 * math.sin(2 * math.pi * ph) + 0.45 * math.sin(2 * math.pi * ph * 1.52)
        return int((w + 1.0) * 127.5)
    if idx == 21:
        return ((t * (((t >> 9) ^ (t >> 12)) | 1)) ^ ((t >> 5) * 13)) & 255
    if idx == 22:
        return (((t & 255) + ((t * 3 >> 1) & 255) + ((t * 5 >> 2) & 255)) // 3) ^ ((t >> 7) & 31)
    if idx == 23:
        return (((t ^ (t >> 3)) * ((t >> 8) | 97)) ^ (t >> 6)) & 255
    # Custom
    return (((t * 3) & (t >> 7)) ^ ((t >> 10) ^ a)) & 255


def formula_wave_strip():
    """25-frame phosphor oscilloscope waveform strip bound to Formula parameter."""
    wx0, wy0, wx1, wy1 = WAVE_BOX
    bw, bh = wx1 - wx0, wy1 - wy0
    n_frames = 25
    strip = Image.new("RGBA", (bw, bh * n_frames), (0, 0, 0, 0))
    for fi in range(n_frames):
        glow = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        core = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        dg, dc = ImageDraw.Draw(glow), ImageDraw.Draw(core)
        pts = []
        step_mul = 3 if fi in (18, 19, 20) else 7
        for ix in range(8, bw - 8, 2):
            v = _sample_formula_vis(fi, ix * step_mul + fi * 137) / 255.0
            y = bh - 12 - v * (bh - 24)
            pts.append((ix, y))
        col = AMBER if fi == 24 else MINT
        dg.line(pts, fill=col + (185,), width=5)
        dc.line(pts, fill=(238, 255, 246, 240) if col == MINT else (255, 244, 214, 240), width=2)
        glow = glow.filter(ImageFilter.GaussianBlur(2.6))
        glow.alpha_composite(core)
        strip.paste(glow, (0, fi * bh))
    return strip, wx0, wy0, n_frames


def bit_bar_strip(idx):
    """17-frame glowing phosphor vertical LED meter for data bit idx (0..7, left=D7..right=D0)."""
    col_w = 38
    gap = 7
    total_w = 8 * col_w + 7 * gap
    bx0 = (W - total_w) // 2 + idx * (col_w + gap)
    bh = BUS_Y1 - BUS_Y0
    strip = Image.new("RGBA", (col_w, bh * BIT_FRAMES), (0, 0, 0, 0))
    col = AMBER if idx in (0, 1) else MINT
    for fi in range(BIT_FRAMES):
        t = fi / float(BIT_FRAMES - 1)
        if t < 0.03:
            continue
        frame = Image.new("RGBA", (col_w, bh), (0, 0, 0, 0))
        d = ImageDraw.Draw(frame)
        lit = int(round(t * 6.0))
        for seg in range(lit):
            sy = bh - 10 - seg * 11
            al = int(145 + 110 * (seg / 5.0))
            d.rectangle([5, sy, col_w - 5, sy + 6], fill=col + (al,))
            if seg == lit - 1:
                d.rectangle([7, sy + 1, col_w - 7, sy + 4], fill=(246, 255, 250, 235))
        glow = frame.filter(ImageFilter.GaussianBlur(2.2))
        glow.alpha_composite(frame)
        strip.paste(glow, (0, fi * bh))
    return strip, bx0, BUS_Y0, BIT_FRAMES


def bits_bar_strip():
    """16-frame Bit-Depth resolution indicator inside the bottom bar track (bound to Bits 1..16)."""
    bw = W - 82 - 64
    bh = 20
    n_frames = 16
    strip = Image.new("RGBA", (bw, bh * n_frames), (0, 0, 0, 0))
    for fi in range(n_frames):
        t = fi / float(n_frames - 1)
        frame = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        d = ImageDraw.Draw(frame)
        px = int(8 + t * (bw - 16))
        col = tuple(int(a + (b - a) * t) for a, b in zip(AMBER, MINT))
        d.rounded_rectangle([4, 6, px, 14], radius=4, fill=col + (210,))
        d.ellipse([px - 6, 4, px + 6, 16], fill=col + (245,))
        d.ellipse([px - 3, 7, px + 3, 13], fill=(252, 255, 252, 245))
        strip.paste(frame, (0, fi * bh))
    return strip, 64, 276, n_frames


def scan_loop():
    """24-frame subtle animated phosphor CRT sweep beam inside WAVE_BOX."""
    wx0, wy0, wx1, wy1 = WAVE_BOX
    bw, bh = wx1 - wx0, wy1 - wy0
    strip = Image.new("RGBA", (bw, bh * SCAN_FRAMES), (0, 0, 0, 0))
    for fi in range(SCAN_FRAMES):
        frame = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        d = ImageDraw.Draw(frame)
        x = int(10 + (fi / float(SCAN_FRAMES)) * (bw - 20))
        d.rectangle([x - 10, 4, x, bh - 4], fill=MINT + (16,))
        d.line([(x, 4), (x, bh - 4)], fill=MINT + (68,), width=2)
        strip.paste(frame, (0, fi * bh))
    return strip, wx0, wy0, SCAN_FRAMES


def glass_sheen():
    """Subtle top-left curved CRT glass reflection sheen."""
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for y in range(28):
        al = int(22 * (1.0 - y / 28.0) ** 2)
        d.line([(4, y + 2), (W - 4, y + 2)], fill=(215, 255, 240, al))
    # Faint CRT horizontal scanlines
    for y in range(4, H - 4, 4):
        d.line([(4, y), (W - 4, y)], fill=(0, 0, 0, 22))
    return im
