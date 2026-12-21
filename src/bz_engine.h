// GreasyCratez Bytez — Algorithmic Bytebeat / Floatbeat / Recursive Synthesizer DSP Engine
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 GreasyCratez
//
// Realtime-safe: zero allocations, locks, logging, or I/O in audio path.
// All delay/reverb/chorus buffers are fixed-size (sized for up to 96 kHz) so prepare()/reset() never reallocate.
// Bend Off path is strictly bypassed (bit-identical to stock).

#pragma once

#include "bz_params.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace bz {

constexpr int MAX_VOICES = 6;
constexpr float PI = 3.14159265358979323846f;
constexpr float TWO_PI = 6.28318530717958647692f;
constexpr int SINE_N = 1024;

using Patch = std::array<float, Count>;

static inline float clampf(float x, float lo, float hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}

static inline float dbToLin(float db) {
    return std::pow(10.0f, db * 0.05f);
}

static inline float fastTanh(float x) {
    x = clampf(x, -4.5f, 4.5f);
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// Fast lookup sine table (allocated once statically, read-only)
struct SineTable {
    float tab[SINE_N + 1]{};
    SineTable() {
        for (int i = 0; i <= SINE_N; ++i)
            tab[i] = std::sin(TWO_PI * float(i) / float(SINE_N));
    }
    inline float lookup(float ph01) const {
        float p = ph01 - std::floor(ph01);
        float idx = p * float(SINE_N);
        int i0 = int(idx);
        float f = idx - float(i0);
        i0 &= (SINE_N - 1);
        return tab[i0] + f * (tab[i0 + 1] - tab[i0]);
    }
};

inline const SineTable& sineTab() {
    static const SineTable t;
    return t;
}

static inline uint32_t xorshift32(uint32_t& s) {
    if (s == 0) s = 0x6d2b79f5u;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

static inline float randBipolar(uint32_t& s) {
    return float(int32_t(xorshift32(s) >> 8) - 8388608) * (1.0f / 8388608.0f);
}

// ---- MIDI per-channel controllers -------------------------------------------------------------------------
struct Controls {
    float bend = 0.0f;      // -1..+1
    float wheel = 0.0f;     // 0..1
    float pressure = 0.0f;  // 0..1
    bool sustain = false;
};

// ---- Control snapshot derived once per block --------------------------------------------------------------
struct Ctl {
    float sr = 44100.0f;
    float bpm = 120.0f;

    // Page 1: BYTEZ
    int formula = 0;
    float varA = 128.0f, varB = 96.0f, varC = 64.0f, varD = 48.0f;
    int mode = 0;
    int rate = 0;
    float recurs = 0.0f;
    int core = 2;
    int bits = 8;
    float smooth = 0.24f;
    float volumeLin = 0.5f;

    // Page 2: COMPOSE
    int op1 = 0, s1 = 8, m1 = 1, mask1 = 255;
    int op2 = 2, s2 = 12, vlink = 0, mask2 = 255;
    int joinop = 2, s3 = 6;
    float bitfold = 0.0f;
    float stereoDt = 0.22f;
    int loopMode = 1;
    float loopStart = 0.0f;
    int loopLen = 0;
    int loopDir = 0;

    // Page 3: LAYER B
    int bForm = 0;
    float bVarA = 96.0f, bVarB = 64.0f;
    float bLevel = 0.45f;
    int bRole = 0;
    int bRatio = -12;
    int bBits = 8;
    float bPan = 0.0f;
    float cvRate = 2.0f;
    int cvDst = 0;
    float cvDepth = 0.0f;
    float cvSlew = 0.18f;

    // Page 4: FILTER
    int fType = 1;
    float cutoff = 8500.0f;
    float reso = 0.18f;
    float fltEnv = 0.25f;
    float keyTrk = 0.45f;
    float velCut = 0.25f;
    float drive = 0.15f;
    float fold = 0.0f;
    float subOsc = 0.22f;
    int subWave = 0;
    float hiCut = 15000.0f;
    float dcHigh = 28.0f;
    float eqLow = 1.5f, eqMid = 0.0f, eqHigh = 0.0f;
    float width = 1.15f;

    // Page 5: ENV
    float aAtk = 4.0f, aDec = 650.0f, aSus = 0.82f, aRel = 420.0f;
    float mAtk = 8.0f, mDec = 520.0f, mSus = 0.15f, mRel = 380.0f;
    float lfoRate[2]{1.2f, 0.35f};
    int lfoShape[2]{0, 4};
    int lfoSync[2]{0, 0};
    float lfoFade[2]{0.0f, 0.0f};

    // Page 6: MOD
    int modSrc[4]{8, 9, 1, 5};
    int modDst[4]{1, 9, 2, 9};
    float modAmt[4]{0.35f, 0.25f, 0.0f, 0.0f};

    // Page 7: FX & PLAY
    float chorus = 0.18f, chRate = 0.45f, chDepth = 0.45f, chSpread = 0.75f;
    float dMix = 0.16f; int dTime = 5; float dFb = 0.36f, dTone = 0.58f;
    float rMix = 0.22f, rSize = 0.64f, rDamp = 0.42f, rShim = 0.12f;
    int voices = 3; // 0=Mono,1=Legato,2=2,3=4,4=6
    float glideMs = 0.0f;
    int bendSemi = 2;
    float velLevel = 0.45f;

    // Page 8: BENT (REV GC-98)
    float bClock = 0.0f;
    float bFlip = 0.0f;
    float bBus = 0.0f;
    float bStarve = 0.0f;
    float bCross = 0.0f;
    float bLatch = 0.0f;
    int bChip = 0;
    bool bBend = false;

    // Transport beat info
    double ppq = 0.0;
    bool playing = false;

    // Precomputed per-block filter/EQ coefficients (zero per-sample exp/pow in FX & voice filters)
    float slewC = 0.0f;
    float dcC = 0.996f;
    float hiC = 0.0f;
    float eqLoC = 0.025f, eqHiC = 0.42f;
    float gLo = 1.0f, gMid = 1.0f, gHi = 1.0f;
    float dlLpC = 0.35f;
    float rvDampC = 0.45f;

    void prepareBlockCoeffs() {
        float safeSr = std::max(1000.0f, sr);
        slewC = (smooth > 0.005f)
            ? std::exp(-TWO_PI * (450.0f + (1.0f - smooth) * 14000.0f) / safeSr)
            : 0.0f;
        dcC = std::exp(-TWO_PI * clampf(dcHigh, 15.0f, 220.0f) / safeSr);
        hiC = (hiCut < 19500.0f)
            ? std::exp(-TWO_PI * clampf(hiCut, 800.0f, 19800.0f) / safeSr)
            : 0.0f;
        eqLoC = 1.0f - std::exp(-TWO_PI * 180.0f / safeSr);
        eqHiC = 1.0f - std::exp(-TWO_PI * 3800.0f / safeSr);
        gLo = dbToLin(eqLow);
        gMid = dbToLin(eqMid);
        gHi = dbToLin(eqHigh);
        dlLpC = std::exp(-TWO_PI * (900.0f + dTone * 11000.0f) / safeSr);
        rvDampC = std::exp(-TWO_PI * (1200.0f + (1.0f - rDamp) * 9500.0f) / safeSr);
    }
};

// ---- Simple ADSR Envelope ---------------------------------------------------------------------------------
struct Env {
    enum Stage { Idle, Atk, Dec, Sus, Rel };
    Stage st = Idle;
    float val = 0.0f;

    void reset() { st = Idle; val = 0.0f; }
    void gateOn() { st = Atk; }
    void gateOff() { if (st != Idle) st = Rel; }
    bool active() const { return st != Idle || val > 1e-5f; }

    inline float tick(float sr, float atkMs, float decMs, float sus, float relMs) {
        switch (st) {
        case Idle:
            val = 0.0f;
            break;
        case Atk: {
            float step = 1.0f / std::max(1.0f, sr * atkMs * 0.001f);
            val += step;
            if (val >= 1.0f) { val = 1.0f; st = Dec; }
            break;
        }
        case Dec: {
            float coeff = 1.0f - std::exp(-4.6f / std::max(1.0f, sr * decMs * 0.001f));
            val += (sus - val) * coeff;
            if (std::fabs(val - sus) < 1e-4f) { val = sus; st = Sus; }
            break;
        }
        case Sus:
            val += (sus - val) * 0.002f;
            break;
        case Rel: {
            float coeff = 1.0f - std::exp(-4.6f / std::max(1.0f, sr * relMs * 0.001f));
            val -= val * coeff;
            if (val < 1e-5f) { val = 0.0f; st = Idle; }
            break;
        }
        }
        return val;
    }
};

// ---- LFO --------------------------------------------------------------------------------------------------
struct Lfo {
    float ph = 0.0f;
    float fade = 0.0f;
    float hold = 0.0f;
    float driftCur = 0.0f;
    float driftDst = 0.0f;
    uint32_t rng = 0x13579bdfu;

    void reset(uint32_t seed) {
        ph = 0.0f; fade = 0.0f; hold = 0.0f; driftCur = 0.0f; driftDst = 0.0f;
        rng = seed ? seed : 0x13579bdfu;
    }

    static float syncHz(int syncIdx, float bpm) {
        // Free, 8 Bars, 4 Bars, 2 Bars, 1 Bar, 1/2, 1/4, 1/8, 1/16
        static constexpr float beats[9] = {0.0f, 32.0f, 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f};
        float b = beats[std::max(0, std::min(8, syncIdx))];
        return (bpm / 60.0f) / std::max(0.0625f, b);
    }

    inline float tick(float sr, float hz, int shape, int syncIdx, float fadeMs, float bpm) {
        float r = (syncIdx > 0) ? syncHz(syncIdx, bpm) : hz;
        float prev = ph;
        ph += r / std::max(1000.0f, sr);
        if (ph >= 1.0f) {
            ph -= std::floor(ph);
            hold = randBipolar(rng);
            driftDst = randBipolar(rng);
        }
        if (fadeMs <= 1.0f) {
            fade = 1.0f;
        } else {
            fade = std::min(1.0f, fade + 1.0f / std::max(1.0f, sr * fadeMs * 0.001f));
        }
        float out = 0.0f;
        switch (shape) {
        case 0: out = sineTab().lookup(ph); break;                                      // Sine
        case 1: out = 1.0f - 4.0f * std::fabs(ph - 0.5f); break;                        // Triangle
        case 2: out = 2.0f * ph - 1.0f; break;                                          // Saw
        case 3: out = (ph < 0.5f) ? 1.0f : -1.0f; break;                                // Square
        case 4: out = hold; break;                                                      // Steps
        case 5: {                                                                       // Drift
            float c = 1.0f - std::exp(-3.0f * r / std::max(1000.0f, sr));
            driftCur += (driftDst - driftCur) * clampf(c, 0.0001f, 0.1f);
            out = driftCur;
            break;
        }
        default: out = sineTab().lookup(ph); break;
        }
        (void)prev;
        return out * fade;
    }
};

// ---- Stereo ZDF State-Variable Filter (12 dB & cascaded 24 dB) --------------------------------------------
struct SvfStage {
    float ic1 = 0.0f, ic2 = 0.0f;
    void reset() { ic1 = 0.0f; ic2 = 0.0f; }

    inline float process(float x, float g, float k, int mode) {
        // mode: 1=LP, 3=BP, 4=HP, 5=Notch
        float a1 = 1.0f / (1.0f + g * (g + k));
        float a2 = g * a1;
        float a3 = g * a2;
        float v3 = x - ic2;
        float v1 = a1 * ic1 + a2 * v3;
        float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = clampf(2.0f * v1 - ic1, -8.0f, 8.0f);
        ic2 = clampf(2.0f * v2 - ic2, -8.0f, 8.0f);
        switch (mode) {
        case 1: return v2;               // LP
        case 3: return v1;               // BP
        case 4: return x - k * v1 - v2;  // HP
        case 5: return x - k * v1;       // Notch
        default: return x;
        }
    }
};

struct StereoSvf {
    SvfStage s1L, s1R, s2L, s2R;
    void reset() { s1L.reset(); s1R.reset(); s2L.reset(); s2R.reset(); }

    inline void process(float& L, float& R, float sr, int fType, float cutoffHz, float reso01) {
        if (fType <= 0) return;
        float fc = clampf(cutoffHz, 28.0f, std::min(19500.0f, sr * 0.44f));
        float g = std::tan(PI * fc / sr);
        float k = 2.0f - 1.92f * clampf(reso01, 0.0f, 0.98f);
        if (fType == 2) {
            // LP 24 dB: two cascaded LP12 stages with moderated resonance per stage
            float k2 = 2.0f - 1.72f * clampf(reso01, 0.0f, 0.98f);
            L = s2L.process(s1L.process(L, g, k2, 1), g, k2, 1);
            R = s2R.process(s1R.process(R, g, k2, 1), g, k2, 1);
        } else {
            int m = (fType == 1) ? 1 : fType;
            L = s1L.process(L, g, k, m);
            R = s1R.process(R, g, k, m);
        }
    }
};

// ---- Formula Evaluator (24 Curated + Custom Visual Composer) ----------------------------------------------
static inline uint32_t applyBitOp(int op, uint32_t x, uint32_t y) {
    switch (op) {
    case 0: return x & y;
    case 1: return x | y;
    case 2: return x ^ y;
    case 3: return x * (y | 1u);
    case 4: return x % ((y & 255u) + 1u);
    case 5: return x + y;
    case 6: return x - y;
    case 7: return x >> (y & 7u);
    default: return x ^ y;
    }
}

static inline uint32_t applyJoinOp(int op, uint32_t x, uint32_t y) {
    switch (op) {
    case 0: return x & y;
    case 1: return x | y;
    case 2: return x ^ y;
    case 3: return x + y;
    case 4: return x - y;
    case 5: return (x * (y | 1u)) >> 4;
    case 6: return (x + y) >> 1;
    case 7: return x < y ? x : y;
    default: return x ^ y;
    }
}

// Evaluates an integer bytebeat formula returning 0..255 (with floatOut optional for native Floatbeat formulas).
static inline uint32_t evalFormulaInt(
    int idx, uint32_t t, uint32_t a, uint32_t b, uint32_t c, uint32_t d,
    int32_t rec, const Ctl& ctl, float* floatOut = nullptr
) {
    // Recursive feedback perturbs t gently when recurs > 0
    uint32_t tr = t + uint32_t(rec);
    if (floatOut) *floatOut = 0.0f;

    switch (idx) {
    case 0: { // Classic 42 — iconic stepped melody
        uint32_t sh1 = 8u + (a >> 5);
        uint32_t sh2 = 10u + (b >> 5);
        uint32_t m = ((tr >> sh1) & (tr >> sh2)) | (c >> 4);
        return (tr * (m | 1u)) ^ (tr >> (5u + (d >> 5)));
    }
    case 1: { // Sierpinski — fractal harmony
        uint32_t sh1 = 7u + (a >> 6);
        uint32_t sh2 = 8u + (b >> 6);
        uint32_t mask = 38u + (c >> 2);
        return ((tr * ((tr >> sh1) | (tr >> sh2))) & mask) + ((tr >> (6u + (d >> 6))) & (tr >> 9));
    }
    case 2: { // Byte Rave — demo-scene multi-line rave
        uint32_t v1 = (tr * (5u + (a >> 5))) & (tr >> (6u + (b >> 6)));
        uint32_t v2 = (tr * (3u + (c >> 5))) & (tr >> (9u + (d >> 6)));
        return (v1 | v2) ^ (tr >> 7);
    }
    case 3: { // Step Arp — classic rhythmic arpeggio
        uint32_t sh1 = 10u + (a >> 6);
        uint32_t sh2 = 7u + (b >> 6);
        uint32_t lim = 63u - (c >> 2);
        return tr * (((tr >> sh1) | (tr >> sh2)) & (lim & (tr >> (4u + (d >> 6)))));
    }
    case 4: { // Lost Arcade — multi-voice game symphony
        uint32_t v1 = (tr >> (5u + (a >> 6))) * (tr & (tr >> (8u + (b >> 6))));
        uint32_t v2 = (tr * (2u + (c >> 6))) & (tr >> (6u + (d >> 6)));
        return (v1 ^ v2) + (tr & 127u);
    }
    case 5: { // XOR Bass — deep warm bitwise harmonic bass
        uint32_t m1 = 1u + (a >> 6);
        uint32_t m2 = 2u + (b >> 6);
        uint32_t sh = 1u + (c >> 6);
        return ((tr * m1) ^ ((tr * m2) >> sh)) + ((tr & (128u + (d >> 1))) >> 1);
    }
    case 6: { // Acid Math — resonant modulo acid bassline
        uint32_t step = 1u + ((tr >> (11u + (a >> 6))) & (7u + (b >> 5)));
        uint32_t modv = 96u + (c >> 1);
        return ((tr * step) % modv) * 2u ^ ((tr >> (4u + (d >> 6))) * 3u);
    }
    case 7: { // Polyrhythm — interlocking prime-shift groove
        uint32_t p1 = (tr & (tr >> (7u + (a >> 6)))) * (1u + ((tr >> (11u + (b >> 6))) & 7u));
        uint32_t p2 = ((tr * (3u + (c >> 5))) >> 7) & (tr >> (5u + (d >> 6)));
        return p1 + (p2 << 1);
    }
    case 8: { // Break Logic — algorithmic kick/snare/hat breakbeat
        uint32_t beat = tr & 4095u;
        uint32_t kick = (beat < (240u + (a << 2))) ? ((tr * ((tr >> 5) | 1u)) & 255u) : 0u;
        uint32_t snrGate = (tr >> (10u + (b >> 6))) & 1u;
        uint32_t snr = snrGate ? (((tr * (17u + (c >> 4))) ^ (tr >> 3)) & 191u) : 0u;
        uint32_t hat = ((tr >> (2u + (d >> 6))) & (tr >> 8) & 127u);
        return (kick + snr + hat) >> 1;
    }
    case 9: { // FM Modulo — metallic integer phase-mod bell
        uint32_t mod = ((tr * (1u + (b >> 4))) >> (3u + (c >> 5))) & 255u;
        uint32_t car = tr + ((mod * (a + 1u)) >> 5);
        return (car ^ ((tr >> (6u + (d >> 6))) * 5u));
    }
    case 10: { // Fractal Pad — lush self-similar chordal harmonic stream
        uint32_t w1 = tr & 255u;
        uint32_t w2 = ((tr * 3u) >> 1) & 255u;
        uint32_t w3 = ((tr * 5u) >> 2) & 255u;
        uint32_t sh = 1u + ((tr >> (11u + (a >> 6))) & (1u + (b >> 6)));
        uint32_t w4 = ((tr * sh) ^ (c & (tr >> (7u + (d >> 6))))) & 255u;
        return (w1 + w2 + w3 + w4) >> 2;
    }
    case 11: { // Glass Ring — shimmering chime harmonics
        uint32_t r1 = (tr * (1u + (a >> 5))) ^ ((tr * (3u + (b >> 5))) >> 1);
        uint32_t gate = (tr >> (4u + (c >> 6))) | (128u + (d >> 1));
        return r1 & gate;
    }
    case 12: { // Dub Chord — syncopated minor 7th integer chord stab
        uint32_t n1 = tr & 255u;
        uint32_t n2 = ((tr * 6u) / 5u) & 255u;
        uint32_t n3 = ((tr * 3u) >> 1) & 255u;
        uint32_t n4 = ((tr * 9u) / 5u) & 255u;
        uint32_t chord = (n1 + n2 + n3 + n4) >> 2;
        uint32_t env = 255u - ((tr >> (4u + (a >> 6))) & 255u);
        uint32_t accent = ((tr >> (10u + (b >> 6))) & 3u) == 0u ? 255u : (96u + (c >> 1));
        return ((chord * env) >> 8) ^ ((d >> 4) ? ((tr >> 6) & accent) : 0u);
    }
    case 13: { // Cyber Choir — dual-modulo vocal formant sweep
        uint32_t p1 = std::max(12u, 240u - (a * 3u / 4u));
        uint32_t p2 = std::max(12u, 196u - (b * 2u / 3u));
        uint32_t sweep = ((tr >> (9u + (c >> 6))) & 31u) * (1u + (d >> 5));
        uint32_t f1 = (tr % (p1 + (sweep & 31u)));
        uint32_t f2 = (tr % (p2 + ((sweep >> 1) & 31u)));
        return (f1 + f2) ^ (tr & 64u);
    }
    case 14: { // Sub Cavern — deep rolling sub-harmonic cavern pulse
        uint32_t sub = (tr >> 1) & 255u;
        uint32_t pulse = ((tr >> 2) & (tr >> (8u + (a >> 6)))) & 255u;
        uint32_t grit = ((tr >> (5u + (b >> 6))) & (c | 16u)) ^ (d >> 1);
        return (sub + ((pulse ^ grit) >> 1)) & 255u;
    }
    case 15: { // Pulse Organ — multi-drawbar square/pulse organ
        uint32_t o = ((tr & 128u) ? 72u : 0u);
        o += (((tr * 2u) & 128u) ? (a >> 2) : 0u);
        o += (((tr * 3u) & 128u) ? (b >> 2) : 0u);
        o += (((tr * 4u) & 128u) ? (c >> 2) : 0u);
        uint32_t rot = (d > 8u) ? (((tr >> 9) & 31u) * (d >> 5)) : 0u;
        return (o + (rot >> 2)) & 255u;
    }
    case 16: { // Micro Glitch — IDM micro-percussion & data ticks
        uint32_t g1 = tr * ((tr >> (9u + (a >> 6))) | 1u) * ((tr >> (12u + (b >> 6))) | 1u);
        uint32_t g2 = (tr >> (4u + (c >> 6))) | 31u;
        uint32_t g3 = d ? ((tr * (d + 1u)) >> 7) : 0u;
        return (g1 & g2) ^ g3;
    }
    case 17: { // Swarm Lead — detuned 3-voice integer supersaw
        uint32_t det1 = 256u + (a >> 4);
        uint32_t det2 = 256u - (b >> 4);
        uint32_t s1 = tr & 255u;
        uint32_t s2 = ((tr * det1) >> 8) & 255u;
        uint32_t s3 = ((tr * det2) >> 8) & 255u;
        uint32_t sum = (s1 + s2 + s3) / 3u;
        return (c > 8u) ? (sum ^ ((tr >> (6u + (d >> 6))) & (c >> 1))) : sum;
    }
    case 18: { // Float Sine — continuous Floatbeat FM/harmonic sine stack
        float ph = float(tr & 65535u) * (1.0f / 256.0f);
        float fa = float(a) * (1.0f / 255.0f);
        float fb = float(b) * (1.0f / 255.0f);
        float fc = float(c) * (1.0f / 255.0f);
        float fd = float(d) * (1.0f / 255.0f);
        float mod = sineTab().lookup(ph * (1.0f + std::floor(fb * 4.0f))) * fa * 0.65f;
        float w = sineTab().lookup(ph + mod)
                + fc * 0.55f * sineTab().lookup(ph * 2.0f + mod * 0.5f)
                + fd * 0.35f * sineTab().lookup(ph * (1.5f + 0.5f * float((tr >> 13) & 3u)));
        w = fastTanh(w * 0.72f);
        if (floatOut) *floatOut = w;
        return uint32_t(clampf((w + 1.0f) * 127.5f, 0.0f, 255.0f));
    }
    case 19: { // Float Harp — plucked harmonic Floatbeat arpeggiator
        static constexpr float ratios[8] = {1.0f, 1.2f, 1.5f, 1.8f, 2.0f, 2.4f, 3.0f, 1.5f};
        uint32_t period = 1024u + ((255u - d) << 4);
        uint32_t stepIdx = (tr / std::max(64u, period)) + (c >> 5);
        float rat = ratios[stepIdx & 7u];
        float pos = float(tr % std::max(64u, period)) / float(std::max(64u, period));
        float env = std::exp(-pos * (1.5f + float(b) * 0.025f));
        float ph = float(tr & 65535u) * (1.0f / 256.0f) * rat;
        float bright = float(a) * (1.0f / 255.0f);
        float w = (sineTab().lookup(ph) + bright * 0.5f * sineTab().lookup(ph * 2.0f)
                 + bright * 0.25f * sineTab().lookup(ph * 3.0f)) * env;
        w = fastTanh(w * 0.85f);
        if (floatOut) *floatOut = w;
        return uint32_t(clampf((w + 1.0f) * 127.5f, 0.0f, 255.0f));
    }
    case 20: { // Float Drift — ambient slowly beating space drone
        float ph = float(tr & 131071u) * (1.0f / 256.0f);
        float slow = float(tr & 262143u) * (1.0f / 65536.0f);
        float fa = float(a) * (1.0f / 255.0f);
        float fb = float(b) * (1.0f / 255.0f);
        float fc = float(c) * (1.0f / 255.0f);
        float fd = float(d) * (1.0f / 255.0f);
        float det = 1.003f + fa * 0.014f;
        float w = 0.45f * sineTab().lookup(ph)
                + 0.35f * sineTab().lookup(ph * det + fb * sineTab().lookup(slow))
                + 0.30f * sineTab().lookup(ph * (1.5f + fc * 0.5f))
                + 0.25f * sineTab().lookup(ph * 0.5f + fd * 0.4f * sineTab().lookup(slow * 0.5f));
        w = fastTanh(w * 0.85f);
        if (floatOut) *floatOut = w;
        return uint32_t(clampf((w + 1.0f) * 127.5f, 0.0f, 255.0f));
    }
    case 21: { // Radio Alien — recursive shortwave chaos transmission
        uint32_t h = (tr >> (8u + (a >> 6))) ^ (tr >> (11u + (b >> 6)));
        uint32_t fb = uint32_t(rec * int32_t(1 + (c >> 5)));
        return ((tr * (h | 1u)) + fb) ^ ((tr >> (4u + (d >> 6))) * 13u);
    }
    case 22: { // Bit Cathedral — 4-bar harmonic chord progression
        static constexpr uint32_t num[4] = {4, 5, 3, 6};
        static constexpr uint32_t den[4] = {4, 6, 4, 5};
        uint32_t bar = (tr >> (13u + (a >> 6))) & 3u;
        uint32_t root = (tr * num[bar]) / den[bar];
        uint32_t w1 = root & 255u;
        uint32_t w2 = ((root * 3u) >> 1) & 255u;
        uint32_t w3 = ((root * 5u) >> 2) & 255u;
        uint32_t shim = ((tr * (2u + (b >> 6))) ^ (tr >> (7u + (c >> 6)))) & (d | 15u);
        return ((w1 + w2 + w3) / 3u) ^ (shim >> 2);
    }
    case 23: { // Chaos Engine — wild nonlinear modular logic storm
        uint32_t p = (tr ^ (tr >> 3)) * ((tr >> (7u + (a >> 6))) | (b + 1u));
        uint32_t q = ((tr * (c + 1u)) >> (4u + (d >> 6)));
        return p ^ q ^ (tr >> 6);
    }
    case 24:
    default: { // Custom — Live 3-Stage Visual Formula Composer (COMPOSE page)
        uint32_t term1 = applyBitOp(ctl.op1, tr * uint32_t(std::max(1, ctl.m1)), tr >> uint32_t(ctl.s1));
        term1 &= uint32_t(ctl.mask1 | 1);
        uint32_t vval = (ctl.vlink == 0) ? a : (ctl.vlink == 1) ? b : (ctl.vlink == 2) ? c : (ctl.vlink == 3) ? d : (tr >> 8);
        uint32_t term2 = 0;
        if (ctl.op2 == 7) { // SIN ~
            float ph = float((tr >> uint32_t(ctl.s2)) + vval) * (1.0f / 64.0f);
            term2 = uint32_t(clampf((sineTab().lookup(ph) + 1.0f) * 127.5f, 0.0f, 255.0f));
        } else {
            term2 = applyBitOp(ctl.op2, tr >> uint32_t(ctl.s2), vval);
        }
        term2 &= uint32_t(ctl.mask2 | 1);
        uint32_t comb = applyJoinOp(ctl.joinop, term1, term2);
        comb ^= (tr >> uint32_t(ctl.s3));
        if (ctl.bitfold > 0.01f) {
            uint32_t bf = uint32_t(ctl.bitfold * 7.0f);
            comb = comb ^ ((comb << bf) & 255u);
        }
        return comb;
    }
    }
}

// Convert evaluated formula value into -1..+1 according to Core engine, Bit depth, and Float path
static inline float coreSample(
    int core, int bits, int formulaIdx, uint32_t v0, uint32_t v1, float frac,
    float f0, float f1, uint32_t dVar
) {
    bool nativeFloat = (formulaIdx >= 18 && formulaIdx <= 20);
    auto quant = [&](float x) -> float {
        if (bits >= 16) return clampf(x, -1.0f, 1.0f);
        float levels = float((1 << std::max(1, bits - 1)));
        return clampf(std::round(x * levels) / levels, -1.0f, 1.0f);
    };

    float s0 = float(v0 & 255u) * (1.0f / 127.5f) - 1.0f;
    float s1 = float(v1 & 255u) * (1.0f / 127.5f) - 1.0f;

    switch (core) {
    case 0: // 8-Bit (classic unsigned ZOH)
        return quant(s0);
    case 1: { // Signed (two's complement symmetric wrap + subtle grit)
        int8_t sg = int8_t(v0 & 255u);
        return quant(float(sg) * (1.0f / 128.0f));
    }
    case 2: { // Liquid (interpolated HD smooth bitwise)
        float lin = nativeFloat ? (f0 + frac * (f1 - f0)) : (s0 + frac * (s1 - s0));
        return quant(lin);
    }
    case 3: { // Float (cosine-interpolated continuous silky math)
        float mu = 0.5f * (1.0f - sineTab().lookup(frac * 0.5f + 0.25f));
        float val = nativeFloat ? (f0 + mu * (f1 - f0)) : (s0 + mu * (s1 - s0));
        return quant(fastTanh(val * 1.15f));
    }
    case 4: { // 1-Bit (savage PWM comparator)
        uint32_t thresh = 96u + (dVar >> 2);
        return ((v0 & 255u) >= thresh) ? 0.78f : -0.78f;
    }
    case 5: { // Dual (8-Bit crunch blended with Liquid smooth)
        float raw = quant(s0);
        float liq = nativeFloat ? (f0 + frac * (f1 - f0)) : (s0 + frac * (s1 - s0));
        return clampf(0.55f * raw + 0.45f * liq, -1.0f, 1.0f);
    }
    default:
        return quant(s0);
    }
}

// ---- Polyphonic Voice -------------------------------------------------------------------------------------
struct Voice {
    bool active = false;
    bool held = false;
    int note = 60;
    int channel = 0;
    float vel = 0.8f;
    unsigned age = 0;

    float curPitch = 60.0f;
    float targetPitch = 60.0f;

    // Accumulators (double precision for 32-bit t timelines with sub-sample interpolation)
    double tPhase = 0.0;
    double bPhase = 0.0;
    float subPhase = 0.0f;
    float randVal = 0.0f;

    // Recursion, smoothing, BENT latch & state
    float recL = 0.0f, recR = 0.0f;
    float slewL = 0.0f, slewR = 0.0f;
    float hiL = 0.0f, hiR = 0.0f;
    float dcX1L = 0.0f, dcY1L = 0.0f;
    float dcX1R = 0.0f, dcY1R = 0.0f;
    float cmosL = 0.0f, cmosR = 0.0f;
    float latchL = 0.0f, latchR = 0.0f;
    int latchCnt = 0;

    Env ampEnv, modEnv;
    Lfo lfo[2];
    StereoSvf svf;

    // Control-rate cache (updates pow/tan every 8 samples for low ARM CPU)
    int ctrlDiv = 0;
    float cachedFreqHz = 261.63f;
    float cachedSvfG = 0.5f;
    float cachedSvfK = 1.8f;
    float cachedSvfK2 = 1.8f;

    uint32_t stockRng = 0x2468ace1u;
    uint32_t bentRng = 0x9e3779b9u;

    void reset(uint32_t seed) {
        active = false; held = false;
        tPhase = 0.0; bPhase = 0.0; subPhase = 0.0f;
        recL = recR = slewL = slewR = hiL = hiR = 0.0f;
        dcX1L = dcY1L = dcX1R = dcY1R = cmosL = cmosR = latchL = latchR = 0.0f;
        latchCnt = 0;
        ctrlDiv = 0;
        cachedFreqHz = 261.63f; cachedSvfG = 0.5f; cachedSvfK = 1.8f; cachedSvfK2 = 1.8f;
        ampEnv.reset(); modEnv.reset();
        lfo[0].reset(seed ^ 0x1111u);
        lfo[1].reset(seed ^ 0x2222u);
        svf.reset();
        stockRng = seed ? seed : 0x2468ace1u;
        bentRng = (seed ^ 0xa5a55a5au) | 1u;
    }

    void noteOn(int n, int ch, float v, unsigned seq, float prevPitch, bool legato, const Ctl& c) {
        active = true; held = true;
        note = n; channel = ch; vel = v; age = seq;
        targetPitch = float(n);
        ctrlDiv = 0;
        if (!legato || prevPitch < 0.0f) {
            curPitch = targetPitch;
            ampEnv.gateOn();
            modEnv.gateOn();
            if (c.loopMode == 1 || c.loopMode == 3) { // Note Rst or Slice
                tPhase = 0.0;
                bPhase = 0.0;
            }
            subPhase = 0.0f;
            randVal = randBipolar(stockRng);
            lfo[0].fade = 0.0f;
            lfo[1].fade = 0.0f;
        }
    }

    void noteOff() {
        held = false;
        ampEnv.gateOff();
        modEnv.gateOff();
    }

    static double loopLengthTicks(int lenIdx, float bpm, double baseTickRate) {
        // Full, 1/1, 1/2, 1/4, 1/8, 1/16, 4096, 1024, 256
        switch (lenIdx) {
        case 0: return 0.0; // Full 32-bit
        case 1: return baseTickRate * (240.0 / std::max(20.0, double(bpm)));
        case 2: return baseTickRate * (120.0 / std::max(20.0, double(bpm)));
        case 3: return baseTickRate * (60.0 / std::max(20.0, double(bpm)));
        case 4: return baseTickRate * (30.0 / std::max(20.0, double(bpm)));
        case 5: return baseTickRate * (15.0 / std::max(20.0, double(bpm)));
        case 6: return 4096.0;
        case 7: return 1024.0;
        case 8: return 256.0;
        default: return 0.0;
        }
    }

    inline void process(
        const Ctl& c, const Controls& chCtrl, float byteCvVal,
        float& outL, float& outR, uint32_t& busBitsOut
    ) {
        if (!active) { outL = 0.0f; outR = 0.0f; return; }

        // Pitch glide
        if (c.glideMs > 0.5f) {
            float gc = 1.0f - std::exp(-1.0f / std::max(1.0f, c.sr * c.glideMs * 0.001f));
            curPitch += (targetPitch - curPitch) * gc;
        } else {
            curPitch = targetPitch;
        }

        float aEnv = ampEnv.tick(c.sr, c.aAtk, c.aDec, c.aSus, c.aRel);
        float mEnv = modEnv.tick(c.sr, c.mAtk, c.mDec, c.mSus, c.mRel);
        if (!ampEnv.active()) {
            active = false;
            outL = 0.0f; outR = 0.0f;
            return;
        }

        float l1 = lfo[0].tick(c.sr, c.lfoRate[0], c.lfoShape[0], c.lfoSync[0], c.lfoFade[0], c.bpm);
        float l2 = lfo[1].tick(c.sr, c.lfoRate[1], c.lfoShape[1], c.lfoSync[1], c.lfoFade[1], c.bpm);

        // Evaluate 4-slot Modulation Matrix
        float modVal[kTargets]{};
        auto srcVal = [&](int s) -> float {
            switch (s) {
            case 1: return l1;
            case 2: return l2;
            case 3: return mEnv;
            case 4: return aEnv;
            case 5: return byteCvVal;
            case 6: return vel;
            case 7: return clampf((curPitch - 60.0f) / 36.0f, -1.0f, 1.0f);
            case 8: return chCtrl.wheel;
            case 9: return chCtrl.pressure;
            case 10: return randVal;
            default: return 0.0f;
            }
        };
        for (int s = 0; s < 4; ++s) {
            int dst = c.modDst[s];
            if (c.modSrc[s] > 0 && dst > 0 && dst < kTargets) {
                modVal[dst] += srcVal(c.modSrc[s]) * c.modAmt[s];
            }
        }

        // Dedicated Layer B ByteCV destination
        if (c.cvDst > 0 && std::fabs(c.cvDepth) > 1e-4f) {
            float cv = byteCvVal * c.cvDepth;
            switch (c.cvDst) {
            case 1: modVal[1] += cv; break; // Var A
            case 2: modVal[2] += cv; break; // Var B
            case 3: modVal[3] += cv; break; // Var C
            case 4: modVal[9] += cv; break; // Cutoff
            case 5: modVal[6] += cv; break; // Loop St
            case 6: modVal[13] += cv; break; // Pitch
            case 7: modVal[8] += cv; break; // Bits
            default: break;
            }
        }

        uint32_t vA = uint32_t(clampf(c.varA + modVal[1] * 128.0f, 0.0f, 255.0f));
        uint32_t vB = uint32_t(clampf(c.varB + modVal[2] * 128.0f, 0.0f, 255.0f));
        uint32_t vC = uint32_t(clampf(c.varC + modVal[3] * 128.0f, 0.0f, 255.0f));
        uint32_t vD = uint32_t(clampf(c.varD + modVal[4] * 128.0f, 0.0f, 255.0f));
        float recursAmt = clampf(c.recurs + modVal[7], 0.0f, 1.0f);
        int effBits = int(std::round(clampf(float(c.bits) + modVal[8] * 8.0f, 1.0f, 16.0f)));
        float effStereo = clampf(c.stereoDt + modVal[14], 0.0f, 1.0f);
        float effLoopSt = clampf(c.loopStart + modVal[6] * 0.5f, 0.0f, 1.0f);

        float pitchModSemi = chCtrl.bend * float(c.bendSemi) + modVal[13] * 12.0f + modVal[5] * 12.0f;
        bool updateCtrl = (ctrlDiv <= 0);
        if (updateCtrl) {
            ctrlDiv = 8;
            float midiPitch = curPitch + float(c.rate) + pitchModSemi;
            cachedFreqHz = clampf(440.0f * std::pow(2.0f, (midiPitch - 69.0f) / 12.0f), 8.0f, c.sr * 0.42f);
            if (c.fType > 0) {
                float octShift = c.fltEnv * mEnv * 4.5f
                               + c.keyTrk * ((curPitch - 60.0f) / 12.0f)
                               + c.velCut * (vel - 0.5f) * 3.0f
                               + modVal[9] * 4.5f;
                float cutHz = c.cutoff * std::pow(2.0f, clampf(octShift, -6.0f, 6.0f));
                float fc = clampf(cutHz, 28.0f, std::min(19500.0f, c.sr * 0.44f));
                cachedSvfG = std::tan(PI * fc / c.sr);
                float res01 = clampf(c.reso + modVal[10], 0.0f, 0.96f);
                cachedSvfK = 2.0f - 1.92f * res01;
                cachedSvfK2 = 2.0f - 1.72f * res01;
            }
        }
        --ctrlDiv;
        float freqHz = cachedFreqHz;

        // Compute tick increment per audio sample based on Clock Mode
        double tickRate = 8000.0;
        if (c.mode == 0 || c.mode == 3) { // Pitch or Chord: concert-tuned! (t wraps every 256 ticks -> f0 = freqHz)
            tickRate = double(freqHz) * 256.0;
        } else if (c.mode == 1) { // Song: BPM-locked classic 8kHz base rate, keys transpose harmonically
            double keyRatio = double(freqHz) / 261.625565; // C4 = 1.0x
            tickRate = 8000.0 * (double(c.bpm) / 120.0) * keyRatio;
        } else { // Slice: BPM-locked constant speed, MIDI key jumps loop start slice!
            double rateRatio = double(freqHz) / double(440.0f * std::pow(2.0f, (curPitch - 69.0f) / 12.0f));
            tickRate = 8000.0 * (double(c.bpm) / 120.0) * rateRatio;
        }

        // BENT: Xtal Sag (only when bBend is On!)
        if (c.bBend && c.bClock > 0.001f) {
            float jitter = randBipolar(bentRng) * c.bClock * 0.14f;
            float sag = 1.0f - c.bClock * 0.58f + jitter;
            tickRate *= std::max(0.08, double(sag));
        }

        double dt = tickRate / double(c.sr);
        double loopLen = loopLengthTicks(c.loopLen, c.bpm, tickRate);

        // Advance phase accumulator
        if (c.loopMode == 2 && c.playing && loopLen > 16.0) {
            // Bar Sync: derive phase from host PPQ
            double beatsPerSec = double(c.bpm) / 60.0;
            double secs = c.ppq / std::max(0.1, beatsPerSec);
            tPhase = std::fmod(secs * tickRate, loopLen);
            if (tPhase < 0.0) tPhase += loopLen;
        } else {
            tPhase += dt;
        }

        // Compute loop origin (Start offset + Slice offset)
        double origin = double(effLoopSt) * 65536.0;
        if (c.mode == 2 || c.loopMode == 3) { // Slice mode: each MIDI key selects a distinct 4096-tick slice
            int sliceIdx = std::max(0, note - 36);
            origin += double(sliceIdx) * 4096.0;
        }

        double evalPos = tPhase;
        if (loopLen > 16.0) {
            double wrapped = std::fmod(tPhase, loopLen);
            if (wrapped < 0.0) wrapped += loopLen;
            if (c.loopDir == 1) { // Reverse
                evalPos = loopLen - wrapped;
            } else if (c.loopDir == 2) { // PingPong
                double period2 = loopLen * 2.0;
                double w2 = std::fmod(tPhase, period2);
                if (w2 < 0.0) w2 += period2;
                evalPos = (w2 <= loopLen) ? w2 : (period2 - w2);
            } else if (c.loopDir == 3) { // Chaos: jump origin per loop wrap
                uint32_t cycle = uint32_t(tPhase / loopLen);
                uint32_t jump = ((cycle * 2654435761u) >> 16) & 65535u;
                evalPos = wrapped + double(jump);
            } else {
                evalPos = wrapped;
            }
        }
        double fullPos = origin + evalPos;
        uint32_t t0 = uint32_t(std::fmod(fullPos, 4294967296.0));
        float frac = float(fullPos - std::floor(fullPos));

        // BENT: Addr Short (corrupt/short address bits on t when bBend is On)
        if (c.bBend && c.bBus > 0.001f) {
            uint32_t mask = uint32_t(c.bBus * 255.0f);
            t0 ^= ((t0 >> 4) & (mask << 2));
        }

        // Recursive feedback integer term
        int32_t recIntL = int32_t(recL * recursAmt * 96.0f);
        int32_t recIntR = int32_t(recR * recursAmt * 96.0f);

        // True Stereo Math offset for Right channel
        uint32_t dtR = uint32_t(effStereo * 64.0f);
        uint32_t aR = (effStereo > 0.02f) ? ((vA + uint32_t(effStereo * 28.0f)) & 255u) : vA;

        float fL0 = 0.0f, fL1 = 0.0f, fR0 = 0.0f, fR1 = 0.0f;
        uint32_t vL0 = evalFormulaInt(c.formula, t0, vA, vB, vC, vD, recIntL, c, &fL0);
        uint32_t vL1 = (c.core == 2 || c.core == 3 || c.core == 5)
            ? evalFormulaInt(c.formula, t0 + 1u, vA, vB, vC, vD, recIntL, c, &fL1) : vL0;

        uint32_t vR0 = (effStereo > 0.005f || recursAmt > 0.005f)
            ? evalFormulaInt(c.formula, t0 + dtR, aR, vB, vC, vD, recIntR, c, &fR0) : vL0;
        uint32_t vR1 = (effStereo > 0.005f || recursAmt > 0.005f)
            ? ((c.core == 2 || c.core == 3 || c.core == 5)
                ? evalFormulaInt(c.formula, t0 + dtR + 1u, aR, vB, vC, vD, recIntR, c, &fR1) : vR0)
            : vL1;

        // Chord mode adds a musical 5th / octave companion stream into stereo!
        if (c.mode == 3) {
            uint32_t tFifth = uint32_t(std::fmod(fullPos * 1.498307, 4294967296.0));
            float fcL = 0.0f, fcR = 0.0f;
            uint32_t cL = evalFormulaInt(c.formula, tFifth, vA, vB, vC, vD, 0, c, &fcL);
            uint32_t cR = evalFormulaInt(c.formula, tFifth + dtR + 17u, aR, vB, vC, vD, 0, c, &fcR);
            vL0 = ((vL0 & 255u) * 3u + (cL & 255u) * 2u) / 5u;
            vL1 = ((vL1 & 255u) * 3u + (cL & 255u) * 2u) / 5u;
            vR0 = ((vR0 & 255u) * 3u + (cR & 255u) * 2u) / 5u;
            vR1 = ((vR1 & 255u) * 3u + (cR & 255u) * 2u) / 5u;
            fL0 = 0.62f * fL0 + 0.38f * fcL;
            fL1 = 0.62f * fL1 + 0.38f * fcL;
            fR0 = 0.62f * fR0 + 0.38f * fcR;
            fR1 = 0.62f * fR1 + 0.38f * fcR;
        }

        // Layer B audio-rate processing (Mix / XOR / Ring Mod)
        if (c.bForm > 0 && c.bRole != 3 && c.bLevel > 0.001f) {
            double bRatioMul = std::pow(2.0, double(c.bRatio) / 12.0);
            bPhase += dt * bRatioMul;
            uint32_t tb = uint32_t(std::fmod(origin + bPhase, 4294967296.0));
            float fb0 = 0.0f;
            uint32_t bv = evalFormulaInt(c.bForm - 1, tb, uint32_t(c.bVarA), uint32_t(c.bVarB), vC, vD, 0, c, &fb0);
            if (c.bRole == 1) { // Bitwise XOR into Layer A!
                uint32_t blendMask = uint32_t(c.bLevel * 255.0f);
                uint32_t bx = (bv & blendMask);
                vL0 ^= bx; vL1 ^= bx; vR0 ^= bx; vR1 ^= bx;
                fL0 = clampf(fL0 * (1.0f - 0.5f * c.bLevel) + (float(vL0 & 255u) / 127.5f - 1.0f) * 0.5f * c.bLevel, -1.0f, 1.0f);
                fR0 = clampf(fR0 * (1.0f - 0.5f * c.bLevel) + (float(vR0 & 255u) / 127.5f - 1.0f) * 0.5f * c.bLevel, -1.0f, 1.0f);
            }
            // Mix and Ring Mod applied in float domain right below
            if (c.bRole == 0 || c.bRole == 2) {
                float bSig = coreSample(c.core == 3 ? 3 : 0, c.bBits, c.bForm - 1, bv, bv, 0.0f, fb0, fb0, vD);
                float panL = clampf(1.0f - std::max(0.0f, c.bPan), 0.0f, 1.0f);
                float panR = clampf(1.0f + std::min(0.0f, c.bPan), 0.0f, 1.0f);
                float sL = coreSample(c.core, effBits, c.formula, vL0, vL1, frac, fL0, fL1, vD);
                float sR = coreSample(c.core, effBits, c.formula, vR0, vR1, frac, fR0, fR1, vD);
                if (c.bRole == 0) { // Mix
                    outL = sL * (1.0f - 0.45f * c.bLevel) + bSig * c.bLevel * panL * 0.75f;
                    outR = sR * (1.0f - 0.45f * c.bLevel) + bSig * c.bLevel * panR * 0.75f;
                } else { // Ring Mod
                    outL = sL * (1.0f - c.bLevel) + (sL * bSig) * c.bLevel * panL * 1.25f;
                    outR = sR * (1.0f - c.bLevel) + (sR * bSig) * c.bLevel * panR * 1.25f;
                }
            } else {
                outL = coreSample(c.core, effBits, c.formula, vL0, vL1, frac, fL0, fL1, vD);
                outR = coreSample(c.core, effBits, c.formula, vR0, vR1, frac, fR0, fR1, vD);
            }
        } else {
            outL = coreSample(c.core, effBits, c.formula, vL0, vL1, frac, fL0, fL1, vD);
            outR = coreSample(c.core, effBits, c.formula, vR0, vR1, frac, fR0, fR1, vD);
        }

        // BENT: Bit Flip, Bus Leak, Glitch Hold, Rail Starve, ALU Chip (ONLY when bBend is On!)
        if (c.bBend) {
            if (c.bFlip > 0.001f) {
                uint32_t r = xorshift32(bentRng);
                if ((r & 1023u) < uint32_t(c.bFlip * 420.0f)) {
                    uint32_t bMask = 1u << ((r >> 10) & 7u);
                    uint32_t qL = uint32_t(clampf((outL + 1.0f) * 127.5f, 0.0f, 255.0f)) ^ bMask;
                    uint32_t qR = uint32_t(clampf((outR + 1.0f) * 127.5f, 0.0f, 255.0f)) ^ bMask;
                    outL = float(qL) * (1.0f / 127.5f) - 1.0f;
                    outR = float(qR) * (1.0f / 127.5f) - 1.0f;
                }
            }
            if (c.bCross > 0.001f) {
                float k = c.bCross * 0.65f;
                float nL = outL * (1.0f - 0.35f * k) + fastTanh(outR * 2.2f) * k;
                float nR = outR * (1.0f - 0.35f * k) - fastTanh(outL * 2.2f) * k;
                outL = clampf(nL, -1.0f, 1.0f);
                outR = clampf(nR, -1.0f, 1.0f);
            }
            if (c.bLatch > 0.001f) {
                if (latchCnt > 0) {
                    --latchCnt;
                    outL = latchL;
                    outR = latchR;
                } else {
                    uint32_t r = xorshift32(bentRng);
                    if ((r & 4095u) < uint32_t(c.bLatch * 160.0f)) {
                        latchCnt = 8 + int((r >> 12) & 255u) * int(1 + c.bLatch * 4.0f);
                        latchL = outL;
                        latchR = outR;
                    }
                }
            }
            if (c.bStarve > 0.001f) {
                float thr = c.bStarve * 0.42f;
                auto starve = [&](float x) {
                    float ax = std::fabs(x);
                    if (ax < thr) return x * 0.12f;
                    return (x > 0.0f ? (ax - thr) : -(ax - thr)) / std::max(0.25f, 1.0f - thr);
                };
                outL = fastTanh(starve(outL) * (1.0f + c.bStarve * 0.9f) + c.bStarve * 0.12f);
                outR = fastTanh(starve(outR) * (1.0f + c.bStarve * 0.9f) + c.bStarve * 0.12f);
            }
            if (c.bChip == 1) { // CMOS: soft analog slew + warm asymmetrical clip
                cmosL += (outL - cmosL) * 0.32f;
                cmosR += (outR - cmosR) * 0.32f;
                outL = fastTanh(cmosL * 1.45f + 0.12f) - 0.10f;
                outR = fastTanh(cmosR * 1.45f + 0.12f) - 0.10f;
            } else if (c.bChip == 2) { // Overclk: harmonic foldover crunch
                outL = sineTab().lookup(outL * 0.65f + 0.25f);
                outR = sineTab().lookup(outR * 0.65f + 0.25f);
            }
        }

        // Capture live 8-bit bus state for CRT scope display
        busBitsOut |= (vL0 & 255u);

        // Save recursion memory (bounded & gentle LP to avoid runaway DC)
        recL = recL * 0.55f + clampf(outL, -1.0f, 1.0f) * 0.45f;
        recR = recR * 0.55f + clampf(outR, -1.0f, 1.0f) * 0.45f;

        // Smooth (interpolation slew)
        if (c.slewC > 0.0001f) {
            slewL = outL + (slewL - outL) * c.slewC;
            slewR = outR + (slewR - outR) * c.slewC;
            outL = slewL;
            outR = slewR;
        }

        // Clean Sub-Oscillator (an octave below MIDI pitch)
        if (c.subOsc > 0.001f) {
            float subHz = clampf(freqHz * 0.5f, 16.0f, 2000.0f);
            subPhase += subHz / c.sr;
            if (subPhase >= 1.0f) subPhase -= std::floor(subPhase);
            float subS = 0.0f;
            if (c.subWave == 0) subS = sineTab().lookup(subPhase);
            else if (c.subWave == 1) subS = 1.0f - 4.0f * std::fabs(subPhase - 0.5f);
            else subS = (subPhase < 0.5f) ? 0.85f : -0.85f;
            float sl = c.subOsc * 0.65f;
            outL += subS * sl;
            outR += subS * sl;
        }

        // Per-voice DC Blocker (high-pass at dchigh Hz)
        float yL = outL - dcX1L + c.dcC * dcY1L;
        dcX1L = outL; dcY1L = yL; outL = yL;
        float yR = outR - dcX1R + c.dcC * dcY1R;
        dcX1R = outR; dcY1R = yR; outR = yR;

        // Alias-taming Hi Cut
        if (c.hiC > 0.0001f) {
            hiL = outL + (hiL - outL) * c.hiC;
            hiR = outR + (hiR - outR) * c.hiC;
            outL = hiL;
            outR = hiR;
        }

        // Drive & West-Coast Wavefolder
        float effDrive = clampf(c.drive + modVal[11], 0.0f, 1.0f);
        float effFold = clampf(c.fold + modVal[12], 0.0f, 1.0f);
        if (effDrive > 0.005f) {
            float g = 1.0f + effDrive * 4.5f;
            float inv = 1.0f / std::sqrt(g * 0.65f + 0.35f);
            outL = fastTanh(outL * g) * inv;
            outR = fastTanh(outR * g) * inv;
        }
        if (effFold > 0.005f) {
            float fg = 1.0f + effFold * 3.8f;
            float fl = sineTab().lookup(outL * fg * 0.25f);
            float fr = sineTab().lookup(outR * fg * 0.25f);
            outL = outL * (1.0f - effFold * 0.75f) + fl * effFold * 0.95f;
            outR = outR * (1.0f - effFold * 0.75f) + fr * effFold * 0.95f;
        }

        // Resonant Analog-Modeled SVF Filter (cached g/k updated at control rate)
        if (c.fType == 2) {
            outL = svf.s2L.process(svf.s1L.process(outL, cachedSvfG, cachedSvfK2, 1), cachedSvfG, cachedSvfK2, 1);
            outR = svf.s2R.process(svf.s1R.process(outR, cachedSvfG, cachedSvfK2, 1), cachedSvfG, cachedSvfK2, 1);
        } else if (c.fType > 0) {
            int m = (c.fType == 1) ? 1 : c.fType;
            outL = svf.s1L.process(outL, cachedSvfG, cachedSvfK, m);
            outR = svf.s1R.process(outR, cachedSvfG, cachedSvfK, m);
        }

        // Amp Envelope + Velocity + Level mod
        float velGain = (1.0f - c.velLevel) + c.velLevel * vel;
        float lvlMod = clampf(1.0f + modVal[15] * 0.6f, 0.1f, 1.8f);
        float gOut = aEnv * velGain * lvlMod;
        outL *= gOut;
        outR *= gOut;
    }
};

// ---- Global Slow ByteCV Generator (Layer B slow algorithmic modulation) -----------------------------------
struct ByteCvGen {
    double phase = 0.0;
    float slew = 0.0f;

    void reset() { phase = 0.0; slew = 0.0f; }

    inline float tick(const Ctl& c) {
        if (c.bForm <= 0 && c.cvDst <= 0) return 0.0f;
        int fIdx = (c.bForm > 0) ? (c.bForm - 1) : c.formula;
        phase += double(c.cvRate) * 16.0 / double(c.sr);
        uint32_t t = uint32_t(std::fmod(phase, 4294967296.0));
        uint32_t v = evalFormulaInt(fIdx, t, uint32_t(c.bVarA), uint32_t(c.bVarB), uint32_t(c.varC), uint32_t(c.varD), 0, c);
        float raw = float(v & 255u) * (1.0f / 127.5f) - 1.0f;
        if (c.cvSlew > 0.005f) {
            float sc = std::exp(-TWO_PI * (2.0f + (1.0f - c.cvSlew) * 80.0f) / c.sr);
            slew = raw + (slew - raw) * sc;
            return slew;
        }
        slew = raw;
        return raw;
    }
};

// ---- Master Stereo FX (3-Band EQ, Chorus, Synced Delay, 4-Line Hadamard Shimmer Reverb) -------------------
struct Fx {
    // Fixed max-sized buffers (96 kHz safe: zero allocations in prepare/process!)
    static constexpr int CH_MAX = 4096;
    static constexpr int DL_MAX = 262144; // > 2.7 s at 96 kHz
    static constexpr int RV_MAX = 16384;

    float chBufL[CH_MAX]{}, chBufR[CH_MAX]{};
    int chIdx = 0;
    float chPh = 0.0f;

    float dlBufL[DL_MAX]{}, dlBufR[DL_MAX]{};
    int dlIdx = 0;
    float dlLpL = 0.0f, dlLpR = 0.0f;
    float dlDcXL = 0.0f, dlDcYL = 0.0f, dlDcXR = 0.0f, dlDcYR = 0.0f;

    float rvBuf[4][RV_MAX]{};
    int rvIdx[4]{};
    float rvLp[4]{};
    float rvDcX[4]{}, rvDcY[4]{};
    float shimPhase = 0.0f;
    float shimBuf[4096]{};
    int shimWr = 0;

    // 3-band EQ filter states (low shelf ~160 Hz, high shelf ~4.5 kHz)
    float eqLoL = 0.0f, eqLoR = 0.0f;
    float eqHiL = 0.0f, eqHiR = 0.0f;

    void reset() {
        std::memset(chBufL, 0, sizeof(chBufL));
        std::memset(chBufR, 0, sizeof(chBufR));
        chIdx = 0; chPh = 0.0f;
        std::memset(dlBufL, 0, sizeof(dlBufL));
        std::memset(dlBufR, 0, sizeof(dlBufR));
        dlIdx = 0; dlLpL = dlLpR = 0.0f;
        dlDcXL = dlDcYL = dlDcXR = dlDcYR = 0.0f;
        std::memset(rvBuf, 0, sizeof(rvBuf));
        std::memset(rvIdx, 0, sizeof(rvIdx));
        std::memset(rvLp, 0, sizeof(rvLp));
        std::memset(rvDcX, 0, sizeof(rvDcX));
        std::memset(rvDcY, 0, sizeof(rvDcY));
        std::memset(shimBuf, 0, sizeof(shimBuf));
        shimPhase = 0.0f; shimWr = 0;
        eqLoL = eqLoR = eqHiL = eqHiR = 0.0f;
    }

    static float delayBeats(int idx) {
        // 1/32, 1/16, 1/16 D, 1/8 T, 1/8, 1/8 D, 1/4, 1/4 D, 1/2
        static constexpr float b[9] = {0.125f, 0.25f, 0.375f, 0.333333f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f};
        return b[std::max(0, std::min(8, idx))];
    }

    inline void process(float& L, float& R, const Ctl& c) {
        // 1. 3-Band Tone Tilt/Shelf EQ (per-block cached coefficients)
        eqLoL += (L - eqLoL) * c.eqLoC;
        eqLoR += (R - eqLoR) * c.eqLoC;
        eqHiL += (L - eqHiL) * c.eqHiC;
        eqHiR += (R - eqHiR) * c.eqHiC;
        float loL = eqLoL, hiL = L - eqHiL, midL = eqHiL - eqLoL;
        float loR = eqLoR, hiR = R - eqHiR, midR = eqHiR - eqLoR;
        L = loL * c.gLo + midL * c.gMid + hiL * c.gHi;
        R = loR * c.gLo + midR * c.gMid + hiR * c.gHi;

        // 2. Stereo Dimension Chorus
        if (c.chorus > 0.001f) {
            chBufL[chIdx] = L;
            chBufR[chIdx] = R;
            chPh += c.chRate / c.sr;
            if (chPh >= 1.0f) chPh -= 1.0f;
            float lfoL = sineTab().lookup(chPh);
            float lfoR = sineTab().lookup(chPh + 0.25f * c.chSpread + 0.125f);
            float baseD = c.sr * 0.010f;
            float depthD = c.sr * 0.0055f * c.chDepth;
            auto readCh = [&](const float* buf, float dly) {
                float rp = float(chIdx) - clampf(dly, 2.0f, float(CH_MAX - 4));
                while (rp < 0.0f) rp += float(CH_MAX);
                int i0 = int(rp) & (CH_MAX - 1);
                int i1 = (i0 + 1) & (CH_MAX - 1);
                float f = rp - std::floor(rp);
                return buf[i0] + f * (buf[i1] - buf[i0]);
            };
            float wL = readCh(chBufL, baseD + lfoL * depthD);
            float wR = readCh(chBufR, baseD + lfoR * depthD);
            L = L * (1.0f - 0.35f * c.chorus) + wL * 0.65f * c.chorus;
            R = R * (1.0f - 0.35f * c.chorus) + wR * 0.65f * c.chorus;
            chIdx = (chIdx + 1) & (CH_MAX - 1);
        }

        // 3. Tempo-Synced Ping-Pong Stereo Delay
        if (c.dMix > 0.001f) {
            float sec = delayBeats(c.dTime) * (60.0f / std::max(20.0f, c.bpm));
            float dSampL = clampf(sec * c.sr, 64.0f, float(DL_MAX - 8));
            float dSampR = clampf(sec * c.sr * 0.992f, 64.0f, float(DL_MAX - 8));
            auto readDl = [&](const float* buf, float dly) {
                float rp = float(dlIdx) - dly;
                while (rp < 0.0f) rp += float(DL_MAX);
                int i0 = int(rp) & (DL_MAX - 1);
                int i1 = (i0 + 1) & (DL_MAX - 1);
                float f = rp - std::floor(rp);
                return buf[i0] + f * (buf[i1] - buf[i0]);
            };
            float tapL = readDl(dlBufL, dSampL);
            float tapR = readDl(dlBufR, dSampR);
            dlLpL = tapL + (dlLpL - tapL) * c.dlLpC;
            dlLpR = tapR + (dlLpR - tapR) * c.dlLpC;
            // DC block feedback
            float fL = dlLpL - dlDcXL + 0.996f * dlDcYL; dlDcXL = dlLpL; dlDcYL = fL;
            float fR = dlLpR - dlDcXR + 0.996f * dlDcYR; dlDcXR = dlLpR; dlDcYR = fR;
            float fb = clampf(c.dFb, 0.0f, 0.88f);
            dlBufL[dlIdx] = fastTanh(L + fR * fb);
            dlBufR[dlIdx] = fastTanh(R + fL * fb);
            dlIdx = (dlIdx + 1) & (DL_MAX - 1);
            L += tapL * c.dMix * 0.72f;
            R += tapR * c.dMix * 0.72f;
        }

        // 4. 4-Line Hadamard Space & Shimmer Reverb (DC-blocked feedback)
        if (c.rMix > 0.001f) {
            static constexpr int baseLen[4] = {1687, 2111, 2593, 3079};
            float srScale = c.sr / 44100.0f;
            float sizeScale = 0.55f + c.rSize * 0.95f;
            float rtGain = 0.42f + c.rSize * 0.46f;
            float dampC = c.rvDampC;

            float taps[4];
            for (int k = 0; k < 4; ++k) {
                int len = std::max(64, std::min(RV_MAX - 4, int(float(baseLen[k]) * srScale * sizeScale)));
                int rp = rvIdx[k] - len;
                if (rp < 0) rp += RV_MAX;
                taps[k] = rvBuf[k][rp & (RV_MAX - 1)];
            }

            // Simple octave-up granular dual-head pitch shifter inside reverb for Shimmer
            float shimSig = 0.0f;
            if (c.rShim > 0.005f) {
                float monoTap = 0.25f * (taps[0] + taps[1] + taps[2] + taps[3]);
                shimBuf[shimWr] = monoTap;
                shimPhase += 1.0f / 1024.0f;
                if (shimPhase >= 1.0f) shimPhase -= 1.0f;
                float p1 = shimPhase;
                float p2 = (shimPhase + 0.5f >= 1.0f) ? (shimPhase - 0.5f) : (shimPhase + 0.5f);
                float w1 = 0.5f * (1.0f - sineTab().lookup(p1 + 0.25f));
                float w2 = 0.5f * (1.0f - sineTab().lookup(p2 + 0.25f));
                auto readSh = [&](float p) {
                    float dly = (1.0f - p) * 1024.0f;
                    float rp = float(shimWr) - dly;
                    while (rp < 0.0f) rp += 4096.0f;
                    int i0 = int(rp) & 4095;
                    int i1 = (i0 + 1) & 4095;
                    float f = rp - std::floor(rp);
                    return shimBuf[i0] + f * (shimBuf[i1] - shimBuf[i0]);
                };
                shimSig = (readSh(p1) * w1 + readSh(p2) * w2) * c.rShim * 0.48f;
                shimWr = (shimWr + 1) & 4095;
            }

            // Orthogonal 4x4 Hadamard mix (0.5x norm preserves energy)
            float h0 = 0.5f * (taps[0] + taps[1] + taps[2] + taps[3]);
            float h1 = 0.5f * (taps[0] - taps[1] + taps[2] - taps[3]);
            float h2 = 0.5f * (taps[0] + taps[1] - taps[2] - taps[3]);
            float h3 = 0.5f * (taps[0] - taps[1] - taps[2] + taps[3]);
            float h[4] = {h0, h1, h2, h3};
            float inSig[4] = {L * 0.5f + shimSig, R * 0.5f + shimSig, L * 0.5f - shimSig, R * 0.5f - shimSig};

            for (int k = 0; k < 4; ++k) {
                float lp = h[k] + (rvLp[k] - h[k]) * dampC;
                rvLp[k] = lp;
                float dc = lp - rvDcX[k] + 0.995f * rvDcY[k];
                rvDcX[k] = lp; rvDcY[k] = dc;
                rvBuf[k][rvIdx[k]] = fastTanh(inSig[k] + dc * rtGain);
                rvIdx[k] = (rvIdx[k] + 1) & (RV_MAX - 1);
            }
            float revL = 0.5f * (taps[0] + taps[2]);
            float revR = 0.5f * (taps[1] + taps[3]);
            L = L * (1.0f - 0.3f * c.rMix) + revL * c.rMix * 0.85f;
            R = R * (1.0f - 0.3f * c.rMix) + revR * c.rMix * 0.85f;
        }

        // 5. Stereo Width (M/S) + Soft Safety Limiter + Volume
        float mid = 0.5f * (L + R);
        float side = 0.5f * (L - R) * c.width;
        L = mid + side;
        R = mid - side;
        L = fastTanh(L * c.volumeLin * 0.72f);
        R = fastTanh(R * c.volumeLin * 0.72f);
    }
};

} // namespace bz
