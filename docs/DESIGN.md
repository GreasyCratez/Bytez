# Bytez — Architecture & Design Notes

## 1. Bytebeat synthesis tradition

Bytebeat synthesis (a technique published in 2011) evaluates short integer/bitwise expressions of an
incrementing time counter `t` to synthesize entire rhythms, melodies, harmonies, and textures directly at audio rate.

Bytez takes ideas, never code, from five kinds of Bytebeat instrument and environment:

1. **Phone-app Bytebeat synths**: live variable control, MIDI pitch tracking, instant formula mutation,
   audio-reactive digital display.
2. **Eurorack equation modules**: curated banks of parametric equations controlled by hardware
   knobs without needing a typing keyboard.
3. **Software glitch instruments**: selectable HD bit-depths, smooth "Liquid" interpolation vs.
   raw "Solid" steps, native stereo math offset, and output-to-equation recursive feedback.
4. **Eurorack sequencer firmware with a Bytebeat mode**: loop windowing (`Start`, `Length`, reverse/ping-pong) and
   slow bytebeat as stepped CV modulation.
5. **Browser Bytebeat composers**: unified Bytebeat, Signed Bytebeat, and continuous Floatbeat expression engines.

## 2. DSP Engine (`src/bz_engine.h`)

- **Polyphony & Realtime Safety**: up to 6 voices (`Mono`, `Legato`, `2`, `4`, `6`). All voices and FX buffers
  (96 kHz max capacity for chorus, delay, 4-line Hadamard shimmer reverb) are heap-allocated once in `Bytez::Bytez()`.
  `prepare()` and `reset()` only set an atomic flag acted on by the audio thread. Zero allocations, locks, or I/O
  in `process()`.
- **Concert Pitch Tracking**: standard 8-bit bytebeat wraps every 256 ticks of `t`. In `Pitch` and `Chord` modes,
  `tickRate = freqHz * 256.0`, calibrating `A4 = 440 Hz` within ~4 cents so players can play chords, leads, and
  basslines in tune.
- **Song & Slice Modes**: `Song` locks the base tick clock (`8000 Hz * bpm/120`) to the MPC's tempo while keys
  transpose harmonically. `Slice` keeps the clock BPM-locked while each MIDI key offsets `Loop Start` by 4096 ticks,
  letting MPC pads chop across the 32-bit math timeline.
- **24 Curated Formulas + Visual 3-Stage Composer**: formulas 0–17 and 21–23 are pure integer/bitwise/modulo math
  with safe nonzero divisors; formulas 18–20 are continuous lookup-table Floatbeat generators (`Float Sine`,
  `Float Harp`, `Float Drift`); formula 24 (`Custom`) evaluates the live 3-stage expression built on `COMPOSE`.
- **Control-Rate Caching**: per-block filter/EQ coefficients (`prepareBlockCoeffs()`) and 8-sample voice control-rate
  updates keep `pow`/`tan`/`exp` out of the tight per-sample audio loop for low ARM CPU usage.
- **BENT Board (`REV GC-98`)**: six hardware-style digital/analog faults (`Xtal Sag`, `Bit Flip`, `Addr Short`,
  `Rail Starve`, `Bus Leak`, `Glitch Hold`) plus 3-way `ALU Chip` (`Stock` / `CMOS` / `Overclk`) using a dedicated
  `bentRng`. When `b_bend` is Off, all bend branches are skipped, making output bit-identical to stock.
- **Live CRT Scope Budget**: 8 live bit-bus display parameters (`bit0..bit7`, non-automatable, hidden value text)
  update at most at 12 Hz with at most 4 parameter notifications per tick, and stay completely silent for 2 seconds
  after plugin open or reset.

## 3. Skin & Q-Link Contract

- Single source of truth: `tools/panel.py` generates `src/bz_params.h` and updates `plugin.json`.
- Geometry shared by silkscreen (`tools/panel_paint.py`), Blender 5.1 Cycles plate baker (`tools/render_plates.py`),
  and skin composer (`tools/make_skin.py`) via `tools/panel_geom.py`.
- All 8 pages across 6 function keys use vertical Q-Link columns of 4 (`"Bank Direction": "Column"`).
- Official Greasy.wtf mark stamped via `tools/gc_mark.py` (never text; verified by `logo_check.py`).
- Ends in `GC_PLUGIN_ENTRY(Bytez)` (`src/gc_preset_report.h`) so MPC knobs follow preset picks.
