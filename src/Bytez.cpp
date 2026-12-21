// GreasyCratez Bytez: Algorithmic Bytebeat / Floatbeat / Recursive Math Synthesizer
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 GreasyCratez
//
// Signal flow:
//   MIDI (Mono / Legato / 2 / 4 / 6 voices)
//     -> Clock & Loop Timeline (Pitch concert-tuned, Song BPM-locked, Slice pad-chopped, Chord)
//     -> Layer A: 24 curated parametric Bytebeat/Floatbeat formulas OR live 3-stage COMPOSE builder
//        (Vars A-D, Recursive feedback, True Stereo Math offset, 6 Core engines, 1-16 bits, Smooth)
//     -> Layer B: Independent second formula (Audio Mix, Bitwise XOR, Ring Mod, or slow ByteCV modulator)
//     -> BENT stage (REV GC-98: Xtal Sag, Bit Flip, Addr Short, Rail Starve, Bus Leak, Glitch Hold, ALU Chip;
//        guaranteed bit-identical when Bend = Off)
//     -> Clean Sub-Oscillator -> Per-voice DC Blocker -> Alias Hi-Cut -> Drive -> Wavefolder -> Resonant SVF
//     -> Amp Env + Mod Env + 2x Tempo-Synced LFOs + 4-Slot Mod Matrix
//     -> Master Stereo FX: 3-Band EQ -> Chorus -> Tempo-Synced Delay -> 4-Line Shimmer Reverb -> Width -> Volume
//
// Parameter 0 is Volume (harmless on load). Ends in GC_PLUGIN_ENTRY so MPC knobs follow preset picks.

#include "bz_engine.h"
#include "bz_bank.h"
#include "gc_preset_report.h"

#include <atomic>
#include <cstdio>
#include <memory>

using namespace bz;

static inline uint32_t hash32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

class Bytez : public mpc::Plugin {
    // Heap-allocated once in constructor (zero allocations in prepare/process!)
    std::unique_ptr<Voice[]> voices;
    std::unique_ptr<Fx> fx;
    ByteCvGen byteCv;
    Ctl ctl;
    Controls ctrl[16]{};

    std::atomic<bool> needClear{true};
    float sr = 44100.0f;
    float lastPitch = -1.0f;
    unsigned sequence = 0;
    int stack[16]{}, stackCh[16]{}, stackN = 0;

    // Live 8-bit CRT bus display meters (bounded <= 12 Hz, quiet 2 s after load)
    static constexpr int kBitFrames = 17;
    int shownBit[kLive]{};
    float smoothBit[kLive]{};
    int liveClock = 0, liveQuiet = 0;

    // One-tap MUTATE button (invents fresh musical formulas while keeping Volume, Env, and FX intact)
    float mutateLast = 0.0f;
    bool mutateArmed = false;
    uint32_t mutSeed = 0x517cc1b7u;
    bool pendingReport[Count]{};
    int reportNext = 0, reportLeft = 0;

    static mpc::PluginInfo infoForHost() {
        mpc::PluginInfo i;
        i.name = "Bytez";
        i.vendor = "GreasyCratez";
        i.isInstrument = true;
        i.uniqueId = MPC_FOURCC('B', 'y', 't', 'z');
        i.version = 1000; // 0.1.0
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 441000;
        return i;
    }

    static int pick(float x, int n) {
        return std::min(n - 1, std::max(0, int(x + 0.5f)));
    }

    void initBank() {
        Patch seedPatch{};
        for (int j = 0; j < Count; ++j) {
            auto d = descriptor(j);
            if ((j >= kLiveStart && j < kLiveStart + kLive) || j == kmutate) {
                d.automatable = false;
            }
            addParam(d);
            seedPatch[j] = d.def;
        }
        for (int idx = 0; idx < kNumPrograms; ++idx) {
            const auto& prog = factoryBank[idx];
            Patch p = seedPatch;
            for (int j = 0; j < prog.count; ++j)
                p[prog.values[j].id] = prog.values[j].value;
            addProgram(prog.name, std::vector<float>(p.begin(), p.end()));
        }
    }

    void derive(const Patch& p, const mpc::ProcessContext& ctx) {
        Ctl& c = ctl;
        c.sr = sr;
        float bpm = float(ctx.transport.bpm);
        if (!ctx.transport.tempoValid || !(bpm >= 20.0f && bpm <= 400.0f)) bpm = 120.0f;
        c.bpm = bpm;
        c.ppq = ctx.transport.ppqPos;
        c.playing = ctx.transport.playing;

        // Page 1: BYTEZ
        c.volumeLin = dbToLin(clampf(p[kvolume], -40.0f, 6.0f));
        c.formula = pick(p[kformula], kFormulas);
        c.varA = clampf(p[kvara], 0.0f, 255.0f);
        c.varB = clampf(p[kvarb], 0.0f, 255.0f);
        c.varC = clampf(p[kvarc], 0.0f, 255.0f);
        c.mode = pick(p[kmode], kModes);
        c.rate = int(std::round(clampf(p[krate], -24.0f, 24.0f)));
        c.varD = clampf(p[kvard], 0.0f, 255.0f);
        c.recurs = clampf(p[krecurs] * 0.01f, 0.0f, 1.0f);
        c.core = pick(p[kcore], kCores);
        c.bits = int(std::round(clampf(p[kbits], 1.0f, 16.0f)));
        c.smooth = clampf(p[ksmooth] * 0.01f, 0.0f, 1.0f);

        // Page 2: COMPOSE
        c.op1 = pick(p[kop1], kOps1);
        c.s1 = int(std::round(clampf(p[ks1], 0.0f, 16.0f)));
        c.m1 = int(std::round(clampf(p[km1], 1.0f, 32.0f)));
        c.mask1 = int(std::round(clampf(p[kmask1], 0.0f, 255.0f)));
        c.op2 = pick(p[kop2], kOps2);
        c.s2 = int(std::round(clampf(p[ks2], 0.0f, 16.0f)));
        c.vlink = pick(p[kvlink], kVLinks);
        c.mask2 = int(std::round(clampf(p[kmask2], 0.0f, 255.0f)));
        c.joinop = pick(p[kjoinop], kJoinOps);
        c.s3 = int(std::round(clampf(p[ks3], 0.0f, 16.0f)));
        c.bitfold = clampf(p[kbitfold] * 0.01f, 0.0f, 1.0f);
        c.stereoDt = clampf(p[kstereodt] * 0.01f, 0.0f, 1.0f);
        c.loopMode = pick(p[kloopmode], kLoopModes);
        c.loopStart = clampf(p[kloopst] * 0.01f, 0.0f, 1.0f);
        c.loopLen = pick(p[klooplen], kLoopLens);
        c.loopDir = pick(p[kloopdir], kLoopDirs);

        // Page 3: LAYER B
        c.bForm = pick(p[kbform], kBFormulas);
        c.bVarA = clampf(p[kbvara], 0.0f, 255.0f);
        c.bVarB = clampf(p[kbvarb], 0.0f, 255.0f);
        c.bLevel = clampf(p[kblevel] * 0.01f, 0.0f, 1.0f);
        c.bRole = pick(p[kbrole], kBRoles);
        c.bRatio = int(std::round(clampf(p[kbratio], -24.0f, 24.0f)));
        c.bBits = int(std::round(clampf(p[kbbits], 1.0f, 16.0f)));
        c.bPan = clampf(p[kbpan] * 0.01f, -1.0f, 1.0f);
        c.cvRate = clampf(p[kcvrate], 0.05f, 24.0f);
        c.cvDst = pick(p[kcvdst], kCvDsts);
        c.cvDepth = clampf(p[kcvdepth] * 0.01f, -1.0f, 1.0f);
        c.cvSlew = clampf(p[kcvslew] * 0.01f, 0.0f, 1.0f);

        // Page 4: FILTER
        c.fType = pick(p[kftype], kFTypes);
        c.cutoff = clampf(p[kcutoff], 30.0f, 20000.0f);
        c.reso = clampf(p[kreso] * 0.01f, 0.0f, 1.0f);
        c.fltEnv = clampf(p[kfltenv] * 0.01f, -1.0f, 1.0f);
        c.keyTrk = clampf(p[kkeytrk] * 0.01f, 0.0f, 1.0f);
        c.velCut = clampf(p[kvelcut] * 0.01f, -1.0f, 1.0f);
        c.drive = clampf(p[kdrive] * 0.01f, 0.0f, 1.0f);
        c.fold = clampf(p[kfold] * 0.01f, 0.0f, 1.0f);
        c.subOsc = clampf(p[ksubosc] * 0.01f, 0.0f, 1.0f);
        c.subWave = pick(p[ksubwave], kSubWaves);
        c.hiCut = clampf(p[khicut], 1000.0f, 20000.0f);
        c.dcHigh = clampf(p[kdchigh], 20.0f, 160.0f);
        c.eqLow = clampf(p[klow], -12.0f, 12.0f);
        c.eqMid = clampf(p[kmid], -12.0f, 12.0f);
        c.eqHigh = clampf(p[khigh], -12.0f, 12.0f);
        c.width = clampf(p[kwidth] * 0.01f, 0.0f, 2.0f);

        // Page 5: ENV
        c.aAtk = clampf(p[kaatk], 1.0f, 8000.0f);
        c.aDec = clampf(p[kadec], 5.0f, 10000.0f);
        c.aSus = clampf(p[kasus] * 0.01f, 0.0f, 1.0f);
        c.aRel = clampf(p[karel], 5.0f, 12000.0f);
        c.mAtk = clampf(p[kmatk], 1.0f, 8000.0f);
        c.mDec = clampf(p[kmdec], 5.0f, 10000.0f);
        c.mSus = clampf(p[kmsus] * 0.01f, 0.0f, 1.0f);
        c.mRel = clampf(p[kmrel], 5.0f, 12000.0f);
        c.lfoRate[0] = clampf(p[kl1rate], 0.02f, 30.0f);
        c.lfoShape[0] = pick(p[kl1shape], kLShapes);
        c.lfoSync[0] = pick(p[kl1sync], kSyncs);
        c.lfoFade[0] = clampf(p[kl1fade], 0.0f, 5000.0f);
        c.lfoRate[1] = clampf(p[kl2rate], 0.02f, 30.0f);
        c.lfoShape[1] = pick(p[kl2shape], kLShapes);
        c.lfoSync[1] = pick(p[kl2sync], kSyncs);
        c.lfoFade[1] = clampf(p[kl2fade], 0.0f, 5000.0f);

        // Page 6: MOD
        static constexpr int mSrcIds[4] = {km1src, km2src, km3src, km4src};
        static constexpr int mDstIds[4] = {km1dst, km2dst, km3dst, km4dst};
        static constexpr int mAmtIds[4] = {km1amt, km2amt, km3amt, km4amt};
        for (int s = 0; s < 4; ++s) {
            c.modSrc[s] = pick(p[mSrcIds[s]], kSources);
            c.modDst[s] = pick(p[mDstIds[s]], kTargets);
            c.modAmt[s] = clampf(p[mAmtIds[s]] * 0.01f, -1.0f, 1.0f);
        }

        // Page 7: FX & PLAY
        c.chorus = clampf(p[kchorus] * 0.01f, 0.0f, 1.0f);
        c.chRate = clampf(p[kchrate], 0.05f, 8.0f);
        c.chDepth = clampf(p[kchdepth] * 0.01f, 0.0f, 1.0f);
        c.chSpread = clampf(p[kchspread] * 0.01f, 0.0f, 1.0f);
        c.dMix = clampf(p[kdmix] * 0.01f, 0.0f, 1.0f);
        c.dTime = pick(p[kdtime], kDTimes);
        c.dFb = clampf(p[kdfb] * 0.01f, 0.0f, 0.92f);
        c.dTone = clampf(p[kdtone] * 0.01f, 0.0f, 1.0f);
        c.rMix = clampf(p[krmix] * 0.01f, 0.0f, 1.0f);
        c.rSize = clampf(p[krsize] * 0.01f, 0.0f, 1.0f);
        c.rDamp = clampf(p[krdamp] * 0.01f, 0.0f, 1.0f);
        c.rShim = clampf(p[krshim] * 0.01f, 0.0f, 1.0f);
        c.voices = pick(p[kvoices], kVoices);
        c.glideMs = clampf(p[kglide], 0.0f, 2000.0f);
        c.bendSemi = int(std::round(clampf(p[kbend], 1.0f, 24.0f)));
        c.velLevel = clampf(p[kvellevel] * 0.01f, 0.0f, 1.0f);

        // Page 8: BENT (REV GC-98)
        c.bClock = clampf(p[kb_clock] * 0.01f, 0.0f, 1.0f);
        c.bFlip = clampf(p[kb_flip] * 0.01f, 0.0f, 1.0f);
        c.bBus = clampf(p[kb_bus] * 0.01f, 0.0f, 1.0f);
        c.bStarve = clampf(p[kb_starve] * 0.01f, 0.0f, 1.0f);
        c.bCross = clampf(p[kb_cross] * 0.01f, 0.0f, 1.0f);
        c.bLatch = clampf(p[kb_latch] * 0.01f, 0.0f, 1.0f);
        c.bChip = pick(p[kb_chip], kChips);
        c.bBend = p[kb_bend] >= 0.5f;
        c.prepareBlockCoeffs();
    }

    int voiceLimit() const {
        static constexpr int lim[5] = {1, 1, 2, 4, 6};
        return lim[std::max(0, std::min(4, ctl.voices))];
    }

    void handleMidi(const mpc::MidiEvent& e) {
        int ch = e.channel();
        if (e.isNoteOn()) {
            int n = e.note();
            float v = float(e.velocity()) / 127.0f;
            int lim = voiceLimit();
            if (lim == 1) {
                bool leg = (ctl.voices == 1 && stackN > 0 && voices[0].active);
                if (stackN < 16) { stack[stackN] = n; stackCh[stackN] = ch; ++stackN; }
                voices[0].noteOn(n, ch, v, ++sequence, lastPitch, leg, ctl);
                lastPitch = float(n);
            } else {
                int slot = -1;
                for (int i = 0; i < lim; ++i) {
                    if (!voices[i].active) { slot = i; break; }
                }
                if (slot < 0) {
                    unsigned bestAge = 0xFFFFFFFFu;
                    for (int i = 0; i < lim; ++i) {
                        if (!voices[i].held && voices[i].age < bestAge) {
                            bestAge = voices[i].age; slot = i;
                        }
                    }
                    if (slot < 0) {
                        bestAge = 0xFFFFFFFFu;
                        for (int i = 0; i < lim; ++i) {
                            if (voices[i].age < bestAge) { bestAge = voices[i].age; slot = i; }
                        }
                    }
                }
                if (slot >= 0) {
                    voices[slot].noteOn(n, ch, v, ++sequence, lastPitch, false, ctl);
                    lastPitch = float(n);
                }
            }
        } else if (e.isNoteOff()) {
            int n = e.note();
            int lim = voiceLimit();
            if (lim == 1) {
                for (int i = 0; i < stackN; ++i) {
                    if (stack[i] == n && stackCh[i] == ch) {
                        for (int k = i; k + 1 < stackN; ++k) { stack[k] = stack[k + 1]; stackCh[k] = stackCh[k + 1]; }
                        --stackN;
                        break;
                    }
                }
                if (stackN > 0) {
                    voices[0].noteOn(stack[stackN - 1], stackCh[stackN - 1], voices[0].vel,
                                     ++sequence, lastPitch, ctl.voices == 1, ctl);
                    lastPitch = float(stack[stackN - 1]);
                } else if (!ctrl[ch].sustain) {
                    voices[0].noteOff();
                }
            } else {
                for (int i = 0; i < lim; ++i) {
                    if (voices[i].active && voices[i].held && voices[i].note == n && voices[i].channel == ch) {
                        if (!ctrl[ch].sustain) voices[i].noteOff();
                        else voices[i].held = false;
                    }
                }
            }
        } else if (e.isController()) {
            int cc = e.controller();
            int val = e.controllerValue();
            if (cc == 1) {
                ctrl[ch].wheel = float(val) / 127.0f;
            } else if (cc == 64) {
                bool on = val >= 64;
                if (ctrl[ch].sustain && !on) {
                    for (int i = 0; i < MAX_VOICES; ++i) {
                        if (voices[i].active && !voices[i].held && voices[i].channel == ch) {
                            voices[i].noteOff();
                        }
                    }
                }
                ctrl[ch].sustain = on;
            } else if (cc == 120 || cc == 123) {
                stackN = 0;
                for (int i = 0; i < MAX_VOICES; ++i) voices[i].noteOff();
            } else if (cc == 121) {
                ctrl[ch] = Controls{};
            }
        } else if (e.isAftertouch()) {
            ctrl[ch].pressure = float(e.data[1] & 0x7F) / 127.0f;
        } else if (e.isPitchBend()) {
            ctrl[ch].bend = clampf(float(e.pitchBend()) / 8192.0f, -1.0f, 1.0f);
        }
    }

    void putMut(int id, float v) {
        const mpc::Param& d = param(id);
        v = clampf(v, d.min, d.max);
        if (d.kind != mpc::Param::Kind::Float) v = std::round(v);
        if (get(id) == v) return;
        set(id, v);
        if (!pendingReport[id]) { pendingReport[id] = true; ++reportLeft; }
    }

    void runMutate(float amt01) {
        auto nextF = [&]() -> float {
            mutSeed = hash32(mutSeed + 0x9e3779b9u);
            return float(mutSeed >> 8) * (1.0f / 16777216.0f);
        };

        int curF = pick(get(kformula), kFormulas);
        if (amt01 > 0.35f) {
            int nf = int(nextF() * float(kFormulas)) % kFormulas;
            if (nf == curF) nf = (nf + 1) % kFormulas;
            putMut(kformula, float(nf));
        }

        auto nudgeInt = [&](int id, float lo, float hi) {
            float cur = get(id);
            float dst = lo + nextF() * (hi - lo);
            putMut(id, std::round(cur + (dst - cur) * amt01));
        };
        nudgeInt(kvara, 24.0f, 232.0f);
        nudgeInt(kvarb, 24.0f, 232.0f);
        nudgeInt(kvarc, 16.0f, 224.0f);
        nudgeInt(kvard, 16.0f, 224.0f);

        if (amt01 > 0.45f) {
            putMut(kop1, float(int(nextF() * float(kOps1)) % kOps1));
            putMut(kop2, float(int(nextF() * float(kOps2)) % kOps2));
            putMut(kjoinop, float(int(nextF() * float(kJoinOps)) % kJoinOps));
            nudgeInt(ks1, 2.0f, 13.0f);
            nudgeInt(ks2, 4.0f, 14.0f);
            nudgeInt(ks3, 2.0f, 12.0f);
            nudgeInt(km1, 1.0f, 16.0f);
            nudgeInt(kmask1, 96.0f, 255.0f);
            nudgeInt(kmask2, 96.0f, 255.0f);
        }

        if (amt01 > 0.55f) {
            putMut(kcore, float(int(nextF() * float(kCores)) % kCores));
            putMut(krecurs, std::round(nextF() * 48.0f * amt01));
            putMut(kstereodt, std::round(18.0f + nextF() * 58.0f));
            putMut(kcutoff, clampf(1600.0f + nextF() * 11000.0f, 600.0f, 16000.0f));
        }
    }

    void flushMutateReports() {
        for (int sent = 0, n = 0; n < Count && sent < 8 && reportLeft > 0; ++n) {
            int j = (reportNext + n) % Count;
            if (!pendingReport[j]) continue;
            pendingReport[j] = false;
            --reportLeft;
            ++sent;
            notifyHostParameterChanged(j);
            if (sent == 8 || reportLeft == 0) reportNext = (j + 1) % Count;
        }
    }

public:
    Bytez() : mpc::Plugin(infoForHost()), voices(std::make_unique<Voice[]>(MAX_VOICES)), fx(std::make_unique<Fx>()) {
        for (int i = 0; i < MAX_VOICES; ++i)
            voices[i].reset(0x31415926u + uint32_t(i * 7919));
        fx->reset();
        byteCv.reset();
        initBank();
        std::fill(shownBit, shownBit + kLive, -1);
        std::fill(smoothBit, smoothBit + kLive, 0.0f);
    }

    bool formatValue(int index, float /*value*/, std::string& out) override {
        if ((index >= kLiveStart && index < kLiveStart + kLive) || index == kmutate) {
            out.clear();
            return true;
        }
        return false;
    }

    void prepare(double, int) override { reset(); }
    void reset() override { needClear.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numOutputs < 1 || ctx.numFrames <= 0) return;

        Patch p{};
        for (int j = 0; j < Count; ++j) {
            float x = get(j);
            p[j] = std::isfinite(x) ? x : param(j).def;
        }

        float rate = (ctx.sampleRate >= 16000.0 && ctx.sampleRate <= 192000.0) ? float(ctx.sampleRate) : 44100.0f;
        if (needClear.exchange(false, std::memory_order_acq_rel) || sr != rate) {
            sr = rate;
            for (int i = 0; i < MAX_VOICES; ++i)
                voices[i].reset(0x31415926u + uint32_t(i * 7919));
            fx->reset();
            byteCv.reset();
            stackN = 0;
            sequence = 0;
            lastPitch = -1.0f;
            for (int i = 0; i < 16; ++i) ctrl[i] = Controls{};
            std::fill(shownBit, shownBit + kLive, -1);
            std::fill(smoothBit, smoothBit + kLive, 0.0f);
            liveClock = 0;
            liveQuiet = int(sr * 2.0f);
            mutateLast = p[kmutate];
            mutateArmed = true;
            std::fill(pendingReport, pendingReport + Count, false);
            reportLeft = 0;
            reportNext = 0;
        }

        if (!mutateArmed) { mutateLast = p[kmutate]; mutateArmed = true; }
        if (std::fabs(p[kmutate] - mutateLast) > 0.25f) {
            mutateLast = p[kmutate];
            mutSeed ^= hash32(uint32_t(sequence) * 2654435761u + uint32_t(ctx.numFrames) + uint32_t(p[kvara] * 977.0f));
            runMutate(clampf(p[kmutateamt] * 0.01f, 0.05f, 1.0f));
            for (int j = 0; j < Count; ++j) p[j] = get(j);
        }
        if (reportLeft > 0) flushMutateReports();

        derive(p, ctx);

        int nFrames = ctx.numFrames;
        float* outL = ctx.outputs[0];
        float* outR = (ctx.numOutputs > 1) ? ctx.outputs[1] : nullptr;

        int evIdx = 0;
        int nEv = ctx.numMidiEvents;
        int lim = voiceLimit();
        float polyNorm = (lim <= 1) ? 0.92f : (lim == 2 ? 0.78f : (lim == 4 ? 0.64f : 0.54f));

        uint32_t blockBits = 0u;
        float blockPeak = 0.0f;

        for (int i = 0; i < nFrames; ++i) {
            while (evIdx < nEv && ctx.midi[evIdx].sampleOffset <= i) {
                handleMidi(ctx.midi[evIdx++]);
            }

            float cv = byteCv.tick(ctl);
            float sumL = 0.0f, sumR = 0.0f;
            uint32_t busBits = 0u;

            for (int v = 0; v < lim; ++v) {
                if (voices[v].active) {
                    float vL = 0.0f, vR = 0.0f;
                    voices[v].process(ctl, ctrl[voices[v].channel], cv, vL, vR, busBits);
                    sumL += vL;
                    sumR += vR;
                }
            }
            blockBits |= busBits;

            sumL *= polyNorm;
            sumR *= polyNorm;
            fx->process(sumL, sumR, ctl);

            if (!std::isfinite(sumL)) sumL = 0.0f;
            if (!std::isfinite(sumR)) sumR = 0.0f;
            outL[i] = clampf(sumL, -0.995f, 0.995f);
            if (outR) outR[i] = clampf(sumR, -0.995f, 0.995f);
            blockPeak = std::max(blockPeak, std::max(std::fabs(outL[i]), std::fabs(sumR)));
        }
        while (evIdx < nEv) handleMidi(ctx.midi[evIdx++]);

        // Update 8 live CRT phosphor bit-bus meters (strictly throttled <= 12 Hz, silent 2 s after load)
        if (liveQuiet > 0) {
            liveQuiet -= nFrames;
        } else {
            float env = clampf(blockPeak * 1.45f, 0.0f, 1.0f);
            for (int b = 0; b < kLive; ++b) {
                float bitOn = ((blockBits >> b) & 1u) ? 1.0f : 0.15f;
                float target = env * (0.35f + 0.65f * bitOn);
                smoothBit[b] += (target - smoothBit[b]) * (target > smoothBit[b] ? 0.55f : 0.22f);
                if (smoothBit[b] < 0.01f) smoothBit[b] = 0.0f;
            }
            liveClock += nFrames;
            int step = std::max(1, int(sr / 12.0f));
            if (liveClock >= step) {
                liveClock = 0;
                int sent = 0;
                for (int b = 0; b < kLive && sent < 4; ++b) {
                    int frame = std::min(kBitFrames - 1, std::max(0, int(std::round(smoothBit[b] * float(kBitFrames - 1)))));
                    if (frame != shownBit[b]) {
                        shownBit[b] = frame;
                        set(kLiveStart + b, float(frame) / float(kBitFrames - 1));
                        notifyHostParameterChanged(kLiveStart + b);
                        ++sent;
                    }
                }
            }
        }
    }
};

GC_PLUGIN_ENTRY(Bytez)
