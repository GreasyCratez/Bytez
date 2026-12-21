"""Factory preset bank for Bytez (32 programs, including 5 Bent: ... programs).

    python tools/bank.py             writes src/bz_bank.h
    python tools/bank.py --level     applies loudness trims from tools/bank_levels.json
"""
import json
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
import panel  # noqa: E402

ID = panel.ID

F = {k: i for i, k in enumerate(panel.FORMULAS)}
BF = {k: i for i, k in enumerate(panel.BFORMULAS)}
MD = {k: i for i, k in enumerate(panel.MODES)}
CR = {k: i for i, k in enumerate(panel.CORES)}
O1 = {k: i for i, k in enumerate(panel.OPS1)}
O2 = {k: i for i, k in enumerate(panel.OPS2)}
JO = {k: i for i, k in enumerate(panel.JOINOPS)}
VL = {k: i for i, k in enumerate(panel.VLINKS)}
LM = {k: i for i, k in enumerate(panel.LOOPMODES)}
LL = {k: i for i, k in enumerate(panel.LOOPLENS)}
LD = {k: i for i, k in enumerate(panel.LOOPDIRS)}
BR = {k: i for i, k in enumerate(panel.BROLES)}
CD = {k: i for i, k in enumerate(panel.CVDSTS)}
FT = {k: i for i, k in enumerate(panel.FTYPES)}
SW = {k: i for i, k in enumerate(panel.SUBWAVES)}
LS = {k: i for i, k in enumerate(panel.LSHAPES)}
SY = {k: i for i, k in enumerate(panel.SYNC)}
SR = {k: i for i, k in enumerate(panel.SRC)}
DS = {k: i for i, k in enumerate(panel.DST)}
DT = {k: i for i, k in enumerate(panel.DTIMES)}
VO = {k: i for i, k in enumerate(panel.VOICES)}
CH = {k: i for i, k in enumerate(panel.CHIPS)}


PROGRAMS = [
    # 1-5: Signature Bytebeat Classics & Generative Songs
    ("Classic 42", dict(
        formula=F["Classic 42"], vara=128, varb=96, varc=48, vard=64,
        mode=MD["Song"], rate=0, core=CR["Liquid"], bits=8, smooth=24,
        stereodt=32, cutoff=9500, reso=18, subosc=22, chorus=18, dmix=20, dtime=DT["1/8 D"], rmix=24,
        aatk=4, adec=700, asus=88, arel=450,
    )),
    ("Sierpinski Loom", dict(
        formula=F["Sierpinski"], vara=110, varb=140, varc=84, vard=92,
        mode=MD["Pitch"], rate=-12, core=CR["Liquid"], bits=10, smooth=38,
        stereodt=45, cutoff=7800, reso=22, fltenv=32, subosc=26, chorus=28, dmix=22, rmix=34, rshim=22,
        aatk=18, adec=900, asus=82, arel=900,
    )),
    ("Arcade Symphony", dict(
        formula=F["Lost Arcade"], vara=96, varb=120, varc=150, vard=72,
        mode=MD["Song"], rate=0, core=CR["8-Bit"], bits=8, smooth=10,
        stereodt=28, cutoff=12000, reso=12, subosc=18, chorus=12, dmix=18, dtime=DT["1/8"], rmix=18,
    )),
    ("Byte Rave Song", dict(
        formula=F["Byte Rave"], vara=160, varb=108, varc=92, vard=128,
        mode=MD["Song"], rate=0, core=CR["Dual"], bits=8, smooth=18,
        stereodt=40, cutoff=10500, reso=20, drive=22, subosc=30, dmix=22, dtime=DT["1/16 D"], rmix=22,
    )),
    ("Arp Steps", dict(
        formula=F["Step Arp"], vara=84, varb=132, varc=44, vard=108,
        mode=MD["Song"], rate=0, core=CR["Liquid"], bits=8, smooth=20,
        stereodt=35, loopmode=LM["Note Rst"], looplen=LL["1/2"],
        cutoff=9200, reso=24, fltenv=28, dmix=24, dtime=DT["1/8 D"], rmix=26,
    )),

    # 6-14: Concert-Pitched Playable Synths (Bass, Lead, Chords, Keys, Pads, Bells)
    ("XOR Sub Bass", dict(
        formula=F["XOR Bass"], vara=76, varb=112, varc=48, vard=96,
        mode=MD["Pitch"], rate=-12, core=CR["Dual"], bits=10, smooth=32,
        voices=VO["Mono"], glide=45, ftype=FT["LP 24"], cutoff=1400, reso=34, fltenv=52,
        drive=34, subosc=52, subwave=SW["Sine"], low=3.5, chorus=8, dmix=0, rmix=8,
        aatk=2, adec=320, asus=68, arel=180, mdec=240, msus=12,
    )),
    ("Acid Math Line", dict(
        formula=F["Acid Math"], vara=92, varb=164, varc=118, vard=64,
        mode=MD["Pitch"], rate=-12, core=CR["8-Bit"], bits=9, smooth=18,
        voices=VO["Legato"], glide=65, ftype=FT["LP 24"], cutoff=950, reso=68, fltenv=74,
        drive=44, subosc=28, subwave=SW["Square"], dmix=24, dtime=DT["1/16 D"], dfb=46, rmix=14,
        aatk=2, adec=280, asus=55, arel=160, mdec=210, msus=8,
    )),
    ("Liquid Swarm Lead", dict(
        formula=F["Swarm Lead"], vara=142, varb=156, varc=68, vard=84,
        mode=MD["Pitch"], rate=0, core=CR["Liquid"], bits=12, smooth=34,
        stereodt=48, voices=VO["Legato"], glide=55, ftype=FT["LP 12"], cutoff=6800, reso=26, fltenv=38,
        drive=28, fold=18, subosc=20, chorus=34, dmix=26, dtime=DT["1/8 D"], rmix=24,
    )),
    ("Fractal Silk Pad", dict(
        formula=F["Fractal Pad"], vara=118, varb=92, varc=104, vard=76,
        mode=MD["Chord"], rate=0, core=CR["Float"], bits=16, smooth=68,
        stereodt=62, ftype=FT["LP 12"], cutoff=4400, reso=16, fltenv=28,
        l1rate=0.22, l1shape=LS["Sine"], m3src=SR["LFO 1"], m3dst=DS["Var A"], m3amt=28,
        chorus=44, dmix=24, rmix=48, rsize=82, rshim=36,
        aatk=520, adec=1400, asus=86, arel=1600,
    )),
    ("Glass Ring Bells", dict(
        formula=F["Glass Ring"], vara=124, varb=88, varc=140, vard=112,
        mode=MD["Pitch"], rate=0, core=CR["Liquid"], bits=12, smooth=40,
        stereodt=55, ftype=FT["LP 12"], cutoff=11500, reso=14, fltenv=30,
        chorus=26, dmix=28, dtime=DT["1/8 D"], rmix=42, rsize=76, rshim=42,
        aatk=2, adec=920, asus=18, arel=1400,
    )),
    ("Dub Math Chords", dict(
        formula=F["Dub Chord"], vara=128, varb=80, varc=144, vard=52,
        mode=MD["Pitch"], rate=0, core=CR["Dual"], bits=10, smooth=36,
        stereodt=38, ftype=FT["LP 24"], cutoff=2400, reso=42, fltenv=56,
        drive=26, subosc=24, dmix=38, dtime=DT["1/8 D"], dfb=58, dtone=44, rmix=34, rsize=74,
        aatk=3, adec=420, asus=32, arel=520, mdec=280, msus=5,
    )),
    ("Cyber Choir", dict(
        formula=F["Cyber Choir"], vara=116, varb=148, varc=96, vard=132,
        mode=MD["Pitch"], rate=0, core=CR["Liquid"], bits=12, smooth=52,
        stereodt=58, ftype=FT["BP"], cutoff=1850, reso=44, fltenv=26,
        l1rate=0.35, m3src=SR["LFO 1"], m3dst=DS["Cutoff"], m3amt=24,
        chorus=48, dmix=20, rmix=46, rsize=80, rshim=28,
        aatk=340, adec=1000, asus=88, arel=1200,
    )),
    ("Pulse Organ", dict(
        formula=F["Pulse Organ"], vara=190, varb=144, varc=112, vard=120,
        mode=MD["Pitch"], rate=0, core=CR["Liquid"], bits=10, smooth=28,
        stereodt=32, ftype=FT["LP 12"], cutoff=5600, reso=14, drive=24,
        chorus=38, chrate=1.8, chdepth=55, dmix=14, rmix=30,
        aatk=4, adec=400, asus=94, arel=280,
    )),
    ("Bit Cathedral", dict(
        formula=F["Bit Cathedrl"], vara=96, varb=128, varc=84, vard=116,
        mode=MD["Chord"], rate=-12, core=CR["Float"], bits=14, smooth=58,
        stereodt=66, ftype=FT["LP 12"], cutoff=6200, reso=16, subosc=30,
        chorus=34, dmix=26, dtime=DT["1/4"], rmix=54, rsize=88, rshim=46,
        aatk=420, adec=1200, asus=90, arel=1800,
    )),

    # 15-17: Pure Floatbeat Continuous Harmonic Instruments
    ("Float Sine Keys", dict(
        formula=F["Float Sine"], vara=112, varb=84, varc=120, vard=64,
        mode=MD["Pitch"], rate=0, core=CR["Float"], bits=16, smooth=45,
        stereodt=36, ftype=FT["LP 12"], cutoff=7400, reso=12, fltenv=34,
        chorus=28, dmix=18, rmix=32, rshim=16,
        aatk=3, adec=840, asus=38, arel=680,
    )),
    ("Float Harp Arp", dict(
        formula=F["Float Harp"], vara=168, varb=124, varc=64, vard=148,
        mode=MD["Pitch"], rate=0, core=CR["Float"], bits=16, smooth=38,
        stereodt=52, ftype=FT["LP 12"], cutoff=10500, reso=14,
        chorus=22, dmix=32, dtime=DT["1/8 D"], dfb=44, rmix=38, rsize=76, rshim=34,
        aatk=2, adec=1200, asus=74, arel=1100,
    )),
    ("Float Space Drift", dict(
        formula=F["Float Drift"], vara=132, varb=148, varc=92, vard=118,
        mode=MD["Chord"], rate=0, core=CR["Float"], bits=16, smooth=72,
        stereodt=78, ftype=FT["LP 12"], cutoff=5200, reso=18,
        chorus=42, dmix=28, dtime=DT["1/4 D"], rmix=56, rsize=90, rshim=52,
        aatk=680, adec=1600, asus=92, arel=2200,
    )),

    # 18-22: Rhythmic, Polyrhythmic, Sliced & Micro-Loop Engines
    ("Polyrhythm Engine", dict(
        formula=F["Polyrhythm"], vara=112, varb=144, varc=96, vard=128,
        mode=MD["Song"], rate=0, core=CR["8-Bit"], bits=8, smooth=12,
        loopmode=LM["Bar Sync"], looplen=LL["1/1"], stereodt=36,
        cutoff=11000, reso=22, drive=18, subosc=22, dmix=22, dtime=DT["1/8"], rmix=18,
    )),
    ("Breakbeat Logic", dict(
        formula=F["Break Logic"], vara=140, varb=96, varc=164, vard=112,
        mode=MD["Song"], rate=0, core=CR["Dual"], bits=8, smooth=8,
        loopmode=LM["Note Rst"], looplen=LL["1/1"], stereodt=26,
        cutoff=13500, reso=16, drive=30, low=3.0, dmix=14, dtime=DT["1/16"], rmix=14,
    )),
    ("Pad Slice Machine", dict(
        formula=F["Byte Rave"], vara=136, varb=88, varc=124, vard=152,
        mode=MD["Slice"], rate=0, core=CR["8-Bit"], bits=8, smooth=14,
        loopmode=LM["Slice"], looplen=LL["1/4"], loopdir=LD["PingPong"], stereodt=34,
        cutoff=10200, reso=24, drive=22, dmix=20, dtime=DT["1/8 D"], rmix=20,
    )),
    ("Micro Glitch IDM", dict(
        formula=F["Micro Glitch"], vara=164, varb=120, varc=88, vard=148,
        mode=MD["Song"], rate=0, core=CR["8-Bit"], bits=7, smooth=6,
        loopmode=LM["Note Rst"], looplen=LL["1/8"], loopdir=LD["Chaos"], stereodt=64,
        cutoff=14000, reso=28, fold=24, dmix=28, dtime=DT["1/16 D"], dfb=50, rmix=22,
    )),
    ("Wavetable Micro", dict(
        formula=F["FM Modulo"], vara=152, varb=96, varc=84, vard=108,
        mode=MD["Pitch"], rate=0, core=CR["Liquid"], bits=12, smooth=42,
        loopmode=LM["Note Rst"], loopst=24.0, looplen=LL["256"], loopdir=LD["PingPong"],
        stereodt=44, ftype=FT["LP 12"], cutoff=6400, reso=28, fltenv=42,
        l1rate=0.4, m3src=SR["LFO 1"], m3dst=DS["Loop St"], m3amt=35,
        chorus=32, dmix=20, rmix=30,
    )),

    # 23-27: Recursion, Layer B (XOR / Ring / ByteCV), Custom Composer & 1-Bit
    ("Alien Shortwave", dict(
        formula=F["Radio Alien"], vara=144, varb=112, varc=172, vard=96,
        mode=MD["Song"], rate=-5, recurs=58.0, core=CR["Dual"], bits=8, smooth=22,
        stereodt=72, ftype=FT["BP"], cutoff=2600, reso=48, fltenv=32,
        l1rate=0.28, m3src=SR["LFO 1"], m3dst=DS["Recurs"], m3amt=30,
        dmix=34, dtime=DT["1/8 D"], dfb=54, rmix=38, rsize=80,
    )),
    ("XOR Ring Monster", dict(
        formula=F["XOR Bass"], vara=104, varb=144, varc=76, vard=88,
        mode=MD["Pitch"], rate=-12, core=CR["8-Bit"], bits=8, smooth=16,
        bform=BF["FM Modulo"], bvara=136, bvarb=92, blevel=64.0, brole=BR["XOR"], bratio=7,
        ftype=FT["LP 24"], cutoff=3200, reso=36, fltenv=48, drive=38, fold=28, subosc=36,
        chorus=22, dmix=18, rmix=20,
    )),
    ("ByteCV Acid Filter", dict(
        formula=F["Sub Cavern"], vara=120, varb=88, varc=136, vard=64,
        mode=MD["Pitch"], rate=-12, core=CR["Liquid"], bits=10, smooth=26,
        bform=BF["Classic 42"], bvara=128, bvarb=96, brole=BR["ByteCV"],
        cvrate=3.2, cvdst=CD["Cutoff"], cvdepth=52.0, cvslew=22.0,
        ftype=FT["LP 24"], cutoff=1800, reso=58, drive=32, subosc=40,
        dmix=24, dtime=DT["1/8 D"], rmix=22,
    )),
    ("Custom Bit Composer", dict(
        formula=F["Custom"], vara=148, varb=96, varc=112, vard=80,
        mode=MD["Pitch"], rate=0, core=CR["Liquid"], bits=9, smooth=28,
        op1=O1["AND &"], s1=7, m1=3, mask1=224,
        op2=O2["XOR ^"], s2=10, vlink=VL["Var A"], mask2=192,
        joinop=JO["XOR ^"], s3=5, bitfold=34.0, stereodt=46.0,
        ftype=FT["LP 12"], cutoff=7200, reso=24, fltenv=36,
        chorus=26, dmix=22, rmix=28,
    )),
    ("One-Bit PWM Crunch", dict(
        formula=F["Chaos Engine"], vara=116, varb=92, varc=128, vard=144,
        mode=MD["Pitch"], rate=0, core=CR["1-Bit"], bits=1, smooth=14,
        stereodt=38, ftype=FT["LP 24"], cutoff=4200, reso=32, fltenv=44,
        drive=28, subosc=34, chorus=24, dmix=22, rmix=24,
    )),

    # 28-32: Five Circuit-Bent Programs (REV GC-98)
    ("Bent: Starved ROM", dict(
        formula=F["Classic 42"], vara=132, varb=104, varc=68, vard=84,
        mode=MD["Song"], rate=0, core=CR["8-Bit"], bits=8, smooth=16,
        stereodt=40, cutoff=8200, reso=22, dmix=24, rmix=26,
        b_clock=38.0, b_flip=42.0, b_starve=54.0, b_chip=CH["CMOS"], b_bend=1,
    )),
    ("Bent: Address Short", dict(
        formula=F["Sierpinski"], vara=118, varb=144, varc=96, vard=72,
        mode=MD["Pitch"], rate=-12, core=CR["Dual"], bits=8, smooth=22,
        stereodt=48, cutoff=6800, reso=28, fltenv=36, chorus=24, dmix=28, rmix=32,
        b_bus=66.0, b_flip=28.0, b_cross=44.0, b_chip=CH["Stock"], b_bend=1,
    )),
    ("Bent: CMOS Melt", dict(
        formula=F["Fractal Pad"], vara=108, varb=124, varc=92, vard=112,
        mode=MD["Chord"], rate=0, core=CR["Liquid"], bits=10, smooth=48,
        stereodt=56, cutoff=4800, reso=24, chorus=38, dmix=24, rmix=44, rsize=80, rshim=30,
        aatk=320, arel=1400,
        b_clock=46.0, b_starve=36.0, b_cross=52.0, b_chip=CH["CMOS"], b_bend=1,
    )),
    ("Bent: Glitch Latch", dict(
        formula=F["Break Logic"], vara=148, varb=108, varc=152, vard=96,
        mode=MD["Song"], rate=0, core=CR["8-Bit"], bits=8, smooth=10,
        stereodt=42, cutoff=11500, reso=20, drive=26, dmix=26, dtime=DT["1/16 D"], rmix=22,
        b_latch=68.0, b_flip=34.0, b_bus=40.0, b_chip=CH["Stock"], b_bend=1,
    )),
    ("Bent: Overclock Chaos", dict(
        formula=F["Radio Alien"], vara=156, varb=128, varc=144, vard=116,
        mode=MD["Pitch"], rate=0, recurs=44.0, core=CR["Dual"], bits=8, smooth=18,
        stereodt=62, ftype=FT["LP 24"], cutoff=5800, reso=38, fltenv=40,
        drive=30, subosc=28, dmix=28, rmix=34, rshim=24,
        b_clock=26.0, b_flip=48.0, b_bus=52.0, b_cross=46.0, b_latch=24.0, b_chip=CH["Overclk"], b_bend=1,
    )),
]


def generate():
    use_levels = "--level" in sys.argv
    levels = {}
    lvl_path = HERE / "bank_levels.json"
    if use_levels and lvl_path.exists():
        levels = json.loads(lvl_path.read_text(encoding="utf-8"))

    lines = [
        "// Written by tools/bank.py: do not edit directly.",
        "#pragma once",
        '#include "bz_params.h"',
        "namespace bz {",
        "struct Pair { int id; float value; };",
        "struct Program { const char* name; const Pair* values; int count; };",
    ]
    for idx, (name, vals) in enumerate(PROGRAMS):
        d = dict(vals)
        if name in levels:
            d["volume"] = round(float(levels[name]), 2)
        items = []
        for k, v in d.items():
            assert k in ID, "Unknown param %r in program %r" % (k, name)
            items.append("{k%s, %.6ff}" % (k, float(v)))
        lines.append("static constexpr Pair kProg%d[] = { %s };" % (idx, ", ".join(items)))

    lines.append("static constexpr Program factoryBank[] = {")
    for idx, (name, _) in enumerate(PROGRAMS):
        lines.append('    {%s, kProg%d, int(sizeof(kProg%d) / sizeof(Pair))},' % (json.dumps(name), idx, idx))
    lines.append("};")
    lines.append("constexpr int kNumPrograms = int(sizeof(factoryBank) / sizeof(Program));")
    lines.append("}")
    (ROOT / "src/bz_bank.h").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("bank: %d programs%s" % (len(PROGRAMS), " (leveled)" if levels else ""))


if __name__ == "__main__":
    generate()
