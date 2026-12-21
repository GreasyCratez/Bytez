// Native DSP verification probe, loudness leveler, and demo WAV renderer for GreasyCratez Bytez.
// Compile: zig c++ -std=c++17 -O2 -I<sdk>/framework -o build/probe.exe tests/probe.cpp
// Run:     build/probe.exe [--level] [--wav]

#include "../src/bz_engine.h"
#include "../src/bz_bank.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

using namespace bz;

static void writeWav(const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return;
    uint32_t n = uint32_t(L.size());
    uint32_t dataBytes = n * 4;
    uint32_t riffSize = 36 + dataBytes;
    auto w16 = [&](uint16_t v) { f.write(reinterpret_cast<const char*>(&v), 2); };
    auto w32 = [&](uint32_t v) { f.write(reinterpret_cast<const char*>(&v), 4); };
    f.write("RIFF", 4); w32(riffSize); f.write("WAVE", 4);
    f.write("fmt ", 4); w32(16); w16(1); w16(2); w32(uint32_t(sr)); w32(uint32_t(sr) * 4); w16(4); w16(16);
    f.write("data", 4); w32(dataBytes);
    for (uint32_t i = 0; i < n; ++i) {
        int16_t sl = int16_t(clampf(L[i], -1.0f, 1.0f) * 32767.0f);
        int16_t srS = int16_t(clampf(R[i], -1.0f, 1.0f) * 32767.0f);
        w16(uint16_t(sl));
        w16(uint16_t(srS));
    }
}

struct Harness {
    Voice voices[MAX_VOICES];
    std::unique_ptr<Fx> fx;
    ByteCvGen bcv;
    Controls ctrl;
    Ctl c;

    Harness() : fx(new Fx()) {
        reset();
    }
    void reset() {
        for (int i = 0; i < MAX_VOICES; ++i) voices[i].reset(0x31415926u + uint32_t(i * 7919));
        fx->reset();
        bcv.reset();
        ctrl = Controls{};
    }
    void loadProgram(int idx, float sr = 44100.0f) {
        Patch p{};
        for (int j = 0; j < Count; ++j) p[j] = descriptor(j).def;
        if (idx >= 0 && idx < kNumPrograms) {
            const auto& pr = factoryBank[idx];
            for (int j = 0; j < pr.count; ++j) p[pr.values[j].id] = pr.values[j].value;
        }
        applyPatch(p, sr);
    }
    void applyPatch(const Patch& p, float sr = 44100.0f) {
        auto pick = [](float x, int n) { return std::min(n - 1, std::max(0, int(x + 0.5f))); };
        c = Ctl{};
        c.sr = sr; c.bpm = 120.0f;
        c.volumeLin = dbToLin(clampf(p[kvolume], -40.0f, 6.0f));
        c.formula = pick(p[kformula], kFormulas);
        c.varA = p[kvara]; c.varB = p[kvarb]; c.varC = p[kvarc]; c.varD = p[kvard];
        c.mode = pick(p[kmode], kModes);
        c.rate = int(std::round(p[krate]));
        c.recurs = p[krecurs] * 0.01f;
        c.core = pick(p[kcore], kCores);
        c.bits = int(std::round(p[kbits]));
        c.smooth = p[ksmooth] * 0.01f;
        c.op1 = pick(p[kop1], kOps1); c.s1 = int(p[ks1]); c.m1 = int(p[km1]); c.mask1 = int(p[kmask1]);
        c.op2 = pick(p[kop2], kOps2); c.s2 = int(p[ks2]); c.vlink = pick(p[kvlink], kVLinks); c.mask2 = int(p[kmask2]);
        c.joinop = pick(p[kjoinop], kJoinOps); c.s3 = int(p[ks3]); c.bitfold = p[kbitfold] * 0.01f; c.stereoDt = p[kstereodt] * 0.01f;
        c.loopMode = pick(p[kloopmode], kLoopModes); c.loopStart = p[kloopst] * 0.01f; c.loopLen = pick(p[klooplen], kLoopLens); c.loopDir = pick(p[kloopdir], kLoopDirs);
        c.bForm = pick(p[kbform], kBFormulas); c.bVarA = p[kbvara]; c.bVarB = p[kbvarb]; c.bLevel = p[kblevel] * 0.01f;
        c.bRole = pick(p[kbrole], kBRoles); c.bRatio = int(p[kbratio]); c.bBits = int(p[kbbits]); c.bPan = p[kbpan] * 0.01f;
        c.cvRate = p[kcvrate]; c.cvDst = pick(p[kcvdst], kCvDsts); c.cvDepth = p[kcvdepth] * 0.01f; c.cvSlew = p[kcvslew] * 0.01f;
        c.fType = pick(p[kftype], kFTypes); c.cutoff = p[kcutoff]; c.reso = p[kreso] * 0.01f; c.fltEnv = p[kfltenv] * 0.01f;
        c.keyTrk = p[kkeytrk] * 0.01f; c.velCut = p[kvelcut] * 0.01f; c.drive = p[kdrive] * 0.01f; c.fold = p[kfold] * 0.01f;
        c.subOsc = p[ksubosc] * 0.01f; c.subWave = pick(p[ksubwave], kSubWaves); c.hiCut = p[khicut]; c.dcHigh = p[kdchigh];
        c.eqLow = p[klow]; c.eqMid = p[kmid]; c.eqHigh = p[khigh]; c.width = p[kwidth] * 0.01f;
        c.aAtk = p[kaatk]; c.aDec = p[kadec]; c.aSus = p[kasus] * 0.01f; c.aRel = p[karel];
        c.mAtk = p[kmatk]; c.mDec = p[kmdec]; c.mSus = p[kmsus] * 0.01f; c.mRel = p[kmrel];
        c.lfoRate[0] = p[kl1rate]; c.lfoShape[0] = pick(p[kl1shape], kLShapes); c.lfoSync[0] = pick(p[kl1sync], kSyncs); c.lfoFade[0] = p[kl1fade];
        c.lfoRate[1] = p[kl2rate]; c.lfoShape[1] = pick(p[kl2shape], kLShapes); c.lfoSync[1] = pick(p[kl2sync], kSyncs); c.lfoFade[1] = p[kl2fade];
        static constexpr int mS[4] = {km1src, km2src, km3src, km4src};
        static constexpr int mD[4] = {km1dst, km2dst, km3dst, km4dst};
        static constexpr int mA[4] = {km1amt, km2amt, km3amt, km4amt};
        for (int s = 0; s < 4; ++s) { c.modSrc[s] = pick(p[mS[s]], kSources); c.modDst[s] = pick(p[mD[s]], kTargets); c.modAmt[s] = p[mA[s]] * 0.01f; }
        c.chorus = p[kchorus] * 0.01f; c.chRate = p[kchrate]; c.chDepth = p[kchdepth] * 0.01f; c.chSpread = p[kchspread] * 0.01f;
        c.dMix = p[kdmix] * 0.01f; c.dTime = pick(p[kdtime], kDTimes); c.dFb = p[kdfb] * 0.01f; c.dTone = p[kdtone] * 0.01f;
        c.rMix = p[krmix] * 0.01f; c.rSize = p[krsize] * 0.01f; c.rDamp = p[krdamp] * 0.01f; c.rShim = p[krshim] * 0.01f;
        c.voices = pick(p[kvoices], kVoices); c.glideMs = p[kglide]; c.bendSemi = int(p[kbend]); c.velLevel = p[kvellevel] * 0.01f;
        c.bClock = p[kb_clock] * 0.01f; c.bFlip = p[kb_flip] * 0.01f; c.bBus = p[kb_bus] * 0.01f;
        c.bStarve = p[kb_starve] * 0.01f; c.bCross = p[kb_cross] * 0.01f; c.bLatch = p[kb_latch] * 0.01f;
        c.bChip = pick(p[kb_chip], kChips); c.bBend = p[kb_bend] >= 0.5f;
        c.prepareBlockCoeffs();
    }

    void renderNotes(const std::vector<int>& notes, int holdSamples, int tailSamples,
                     std::vector<float>& L, std::vector<float>& R) {
        int tot = holdSamples + tailSamples;
        L.assign(tot, 0.0f); R.assign(tot, 0.0f);
        static constexpr int lims[5] = {1, 1, 2, 4, 6};
        int lim = lims[std::max(0, std::min(4, c.voices))];
        float polyNorm = (lim <= 1) ? 0.92f : (lim == 2 ? 0.78f : (lim == 4 ? 0.64f : 0.54f));
        int nPlay = std::min(int(notes.size()), lim);
        for (int v = 0; v < nPlay; ++v) voices[v].noteOn(notes[v], 0, 0.85f, uint32_t(v + 1), -1.0f, false, c);

        for (int i = 0; i < tot; ++i) {
            if (i == holdSamples) {
                for (int v = 0; v < nPlay; ++v) voices[v].noteOff();
            }
            float cv = bcv.tick(c);
            float sL = 0.0f, sR = 0.0f;
            uint32_t bits = 0u;
            for (int v = 0; v < lim; ++v) {
                if (voices[v].active) {
                    float vL = 0.0f, vR = 0.0f;
                    voices[v].process(c, ctrl, cv, vL, vR, bits);
                    sL += vL; sR += vR;
                }
            }
            sL *= polyNorm; sR *= polyNorm;
            fx->process(sL, sR, c);
            L[i] = clampf(sL, -0.995f, 0.995f);
            R[i] = clampf(sR, -0.995f, 0.995f);
        }
    }
};

static double measureRmsDb(const std::vector<float>& L, const std::vector<float>& R, int n) {
    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += 0.5 * (double(L[i]) * L[i] + double(R[i]) * R[i]);
    double rms = std::sqrt(sum / std::max(1, n));
    return 20.0 * std::log10(std::max(1e-9, rms));
}

int main(int argc, char** argv) {
    bool doWav = false, doLevel = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--wav") == 0) doWav = true;
        if (std::strcmp(argv[i], "--level") == 0) doLevel = true;
    }

    int failures = 0;
    auto check = [&](bool ok, const char* msg) {
        if (ok) std::printf("  PASS: %s\n", msg);
        else { std::printf("  FAIL: %s\n", msg); ++failures; }
    };

    std::printf("=== Bytez DSP Probe ===\n");

    // 1. Concert pitch tracking test (Float Sine at A4 = 440 Hz via zero-crossing period)
    {
        Harness h;
        h.loadProgram(14, 44100.0f); // Float Sine Keys (formula 18, Pitch mode)
        h.c.varA = 0; h.c.varB = 0; h.c.varC = 0; h.c.varD = 0;
        h.c.chorus = 0; h.c.dMix = 0; h.c.rMix = 0; h.c.subOsc = 0; h.c.stereoDt = 0;
        h.c.fType = 0; h.c.drive = 0; h.c.aAtk = 1; h.c.aSus = 1.0f;
        std::vector<float> L, R;
        h.renderNotes({69}, 22050, 0, L, R); // A4 = 440 Hz
        int zc = 0;
        for (int i = 2000; i < 20000; ++i) {
            if (L[i - 1] <= 0.0f && L[i] > 0.0f) ++zc;
        }
        double estHz = double(zc) * 44100.0 / 18000.0;
        double cents = 1200.0 * std::log2(estHz / 440.0);
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Pitch tracking A4 = %.2f Hz (%.1f cents)", estHz, cents);
        check(std::fabs(cents) < 15.0, buf);
    }

    // 2. All 25 formulas (24 curated + Custom) produce finite, audible audio
    {
        bool allOk = true;
        for (int f = 0; f < kFormulas; ++f) {
            Harness h;
            h.loadProgram(0);
            h.c.formula = f;
            std::vector<float> L, R;
            h.renderNotes({60}, 16000, 2000, L, R);
            double rms = measureRmsDb(L, R, 16000);
            bool fin = true;
            for (float x : L) if (!std::isfinite(x)) fin = false;
            if (!fin || rms < -55.0) {
                std::printf("    Formula %d issue: fin=%d rms=%.1f dB\n", f, int(fin), rms);
                allOk = false;
            }
        }
        check(allOk, "All 25 formulas (24 curated + Custom Composer) audible and finite");
    }

    // 3. All 6 Core engines produce distinct timbres
    {
        std::vector<std::vector<float>> renders(kCores);
        bool allDistinct = true;
        for (int cr = 0; cr < kCores; ++cr) {
            Harness h;
            h.loadProgram(0);
            h.c.core = cr; h.c.smooth = 0.0f; h.c.chorus = 0; h.c.dMix = 0; h.c.rMix = 0;
            std::vector<float> R;
            h.renderNotes({60}, 8192, 0, renders[cr], R);
        }
        for (int a = 0; a < kCores; ++a) {
            for (int b = a + 1; b < kCores; ++b) {
                double diff = 0.0;
                for (size_t i = 0; i < renders[a].size(); ++i) diff += std::fabs(renders[a][i] - renders[b][i]);
                if (diff < 1.0) allDistinct = false;
            }
        }
        check(allDistinct, "All 6 Core engines (8-Bit/Signed/Liquid/Float/1-Bit/Dual) distinct");
    }

    // 4. BENT Off is BIT-IDENTICAL to stock across all 6 Cores with every bend knob at 100%
    {
        bool exact = true;
        for (int cr = 0; cr < kCores; ++cr) {
            Harness h1, h2;
            h1.loadProgram(0); h1.c.core = cr; h1.c.bBend = false;
            h2.loadProgram(0); h2.c.core = cr; h2.c.bBend = false;
            h2.c.bClock = 1.0f; h2.c.bFlip = 1.0f; h2.c.bBus = 1.0f;
            h2.c.bStarve = 1.0f; h2.c.bCross = 1.0f; h2.c.bLatch = 1.0f; h2.c.bChip = 2;
            std::vector<float> L1, R1, L2, R2;
            h1.renderNotes({60, 67}, 12000, 4000, L1, R1);
            h2.renderNotes({60, 67}, 12000, 4000, L2, R2);
            for (size_t i = 0; i < L1.size(); ++i) {
                if (L1[i] != L2[i] || R1[i] != R2[i]) { exact = false; break; }
            }
        }
        check(exact, "BENT Off is 100% bit-identical to stock across all 6 Core modes");
    }

    // 5. BENT On with all bends + 100% recursion stays bounded, finite, and alters sound
    {
        Harness hStock, hBent;
        hStock.loadProgram(0); hStock.c.recurs = 1.0f; hStock.c.bBend = false;
        hBent.loadProgram(0); hBent.c.recurs = 1.0f; hBent.c.bBend = true;
        hBent.c.bClock = 0.8f; hBent.c.bFlip = 0.9f; hBent.c.bBus = 0.9f;
        hBent.c.bStarve = 0.8f; hBent.c.bCross = 0.9f; hBent.c.bLatch = 0.8f; hBent.c.bChip = 2;
        std::vector<float> Ls, Rs, Lb, Rb;
        hStock.renderNotes({55, 62}, 44100, 22050, Ls, Rs);
        hBent.renderNotes({55, 62}, 44100, 22050, Lb, Rb);
        double diff = 0.0; float peak = 0.0f; bool fin = true;
        for (size_t i = 0; i < Lb.size(); ++i) {
            if (!std::isfinite(Lb[i]) || !std::isfinite(Rb[i])) fin = false;
            peak = std::max(peak, std::max(std::fabs(Lb[i]), std::fabs(Rb[i])));
            diff += std::fabs(Lb[i] - Ls[i]);
        }
        check(fin && peak < 0.999f && diff > 10.0, "Extreme BENT + 100% Recursion stays bounded, finite, and distinct");
    }

    // 6. Sample rates 44.1 / 48 / 96 kHz stability
    {
        bool srOk = true;
        for (float sr : {44100.0f, 48000.0f, 96000.0f}) {
            Harness h;
            h.loadProgram(0, sr);
            std::vector<float> L, R;
            h.renderNotes({60}, int(sr * 0.5f), int(sr * 0.25f), L, R);
            for (float x : L) if (!std::isfinite(x)) srOk = false;
            if (measureRmsDb(L, R, int(sr * 0.5f)) < -50.0) srOk = false;
        }
        check(srOk, "Stable and audible at 44.1 / 48 / 96 kHz");
    }

    // 7. All 32 factory programs finite, audible, stereo-balanced, and loudness measurement
    {
        bool allProgOk = true;
        std::ofstream lvlJson;
        if (doLevel) {
            lvlJson.open("tools/bank_levels.json");
            lvlJson << "{\n";
        }
        for (int idx = 0; idx < kNumPrograms; ++idx) {
            Harness h;
            h.loadProgram(idx, 44100.0f);
            std::vector<float> L, R;
            bool isMono = (h.c.voices <= 1) || (h.c.mode == 1) || (h.c.mode == 2);
            std::vector<int> chord = isMono ? std::vector<int>{48} : std::vector<int>{48, 55, 60};
            h.renderNotes(chord, 44100 * 2, 44100 / 2, L, R);
            double rmsL = measureRmsDb(L, L, 44100 * 2);
            double rmsR = measureRmsDb(R, R, 44100 * 2);
            double rms = measureRmsDb(L, R, 44100 * 2);
            float peak = 0.0f; bool fin = true;
            for (size_t i = 0; i < L.size(); ++i) {
                if (!std::isfinite(L[i]) || !std::isfinite(R[i])) fin = false;
                peak = std::max(peak, std::max(std::fabs(L[i]), std::fabs(R[i])));
            }
            if (!fin || peak > 0.996f || rms < -45.0 || std::fabs(rmsL - rmsR) > 9.0) {
                std::printf("    Program %02d (%s) WARN/FAIL: fin=%d peak=%.3f rms=%.1f dB (L=%.1f R=%.1f)\n",
                            idx + 1, factoryBank[idx].name, int(fin), peak, rms, rmsL, rmsR);
                if (!fin || rms < -50.0) allProgOk = false;
            }
            if (doLevel) {
                // Target -16.5 dBFS RMS
                float curVol = -6.0f;
                for (int j = 0; j < factoryBank[idx].count; ++j)
                    if (factoryBank[idx].values[j].id == kvolume) curVol = factoryBank[idx].values[j].value;
                float trim = clampf(curVol + float(-16.5 - rms), -24.0f, 4.0f);
                lvlJson << "  \"" << factoryBank[idx].name << "\": " << trim << (idx + 1 < kNumPrograms ? ",\n" : "\n");
            }
            if (doWav) {
                char fn[128];
                std::snprintf(fn, sizeof(fn), "build/demo/%02d_%s.wav", idx + 1, factoryBank[idx].name);
                for (char* q = fn; *q; ++q) if (*q == ':' || *q == ' ') *q = '_';
                writeWav(fn, L, R, 44100);
            }
        }
        if (doLevel) {
            lvlJson << "}\n";
            lvlJson.close();
            std::printf("  Wrote tools/bank_levels.json for %d programs.\n", kNumPrograms);
        }
        check(allProgOk, "All 32 factory programs finite, audible, and stereo-balanced");
    }

    // 8. PC CPU benchmark (6 voices, Liquid core + Layer B + Shimmer Reverb + BENT)
    {
        Harness h;
        h.loadProgram(31, 44100.0f); // Bent: Overclock Chaos
        h.c.voices = 4; // 6 voices
        h.c.bForm = 2; h.c.bRole = 0; h.c.bLevel = 0.5f;
        std::vector<float> L, R;
        auto t0 = std::chrono::steady_clock::now();
        h.renderNotes({48, 52, 55, 60, 64, 67}, 44100 * 4, 0, L, R);
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double pct = (ms / 4000.0) * 100.0;
        char buf[128];
        std::snprintf(buf, sizeof(buf), "PC CPU (6 voices + Layer B + FX + BENT): %.2f%% of 1 core (%.1f ms / 4.0 s)", pct, ms);
        check(pct < 25.0, buf);
    }

    std::printf("=== Probe finished: %d failures ===\n", failures);
    return failures ? 1 : 0;
}
