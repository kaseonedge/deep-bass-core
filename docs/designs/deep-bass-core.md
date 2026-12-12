# Deep Bass Core: Custom macOS C++20 JUCE VST3 Synthesizer

*   **Author:** edge
*   **Status:** Proposed
*   **Date:** 2026-12-12

--------------------------------------------------------------------------------

## Overview

**Deep Bass Core** is a focused, macOS (`arm64`) **C++20 / JUCE VST3** synthesizer built for Ableton Live. Its purpose is to deliver club-ready deep bass across four target styles—**Liquid DnB Reese**, **minimal deep bass**, **dark dubstep wubs**, and **deep house basslines**—without purchasing commercial synthesizers (Xfer Serum 2, Native Instruments Massive XL, Arturia Pigments 7).

Instead of rebuilding a general-purpose wavetable and multi-FX suite from scratch, v1 focuses exclusively on the core bass-generation and pre-saturation shaping stages distilled from 8 core deep-bass tutorials and 2 Liquid DnB guides, leaving generic mix/bus processing (multiband OTT, post-saturation EQ/filtering, convolution reverb, Mid/Side widening) to Ableton Live's built-in devices. Once validated, the plugin will be applied directly in Ableton Live to produce basslines for the user's **Shadows** track.

## The Problem

Producing deep, clean, club-ready basslines in Ableton Live currently forces a trade-off between three unsatisfactory options:

1. **Commercial spend ($99–$249):** Buying Serum 2, Massive XL, or Pigments 7 solves tutorial parity, but pays largely for broad general-purpose engines and preset libraries when only a specific set of deep-bass techniques is needed.
2. **Multi-plugin rack friction:** Recreating phase-locked sub-splitting (Bin-1-stripped stereo unison over a mono sine), pre-saturation noise modulation (`Erosion -> automated low-pass -> saturation`), and resonant filter movement requires wiring multiple plugins and custom routing racks per track, making phase cancellation and gain-staging errors easy to introduce.
3. **Lack of ownership and customization:** Relying on closed commercial synths or stitched-together third-party presets limits direct control over DSP behavior, parameter ranges, and automated audio-testing workflows.

**Proposed Solution:** Build a single, purpose-built macOS C++20 JUCE VST3 instrument that hard-wires the core deep-bass primitives—phase-locked sub-splitting, Bin-1-stripped mipmapped unison wavetables, audio-rate warps, ZDF filtering (including Notch and bass-compensated Ladder), and pre-saturation noise/LP/ADAA shaping—behind a tight, single-screen control set with industry-standard bass presets, validated through loudness-matched isolated-bass A/B ear tests and automated DSP checks.

## Goals

*   **Zero commercial VST spend:** Produce audible deep-bass parity across Liquid DnB Reese, minimal deep bass, dark dubstep wubs, and deep house basslines in Ableton Live on macOS (`arm64`) without purchasing paid synths (retaining a hard <= $300 commercial fallback only if a specific blocker would cost more than 2 days).
*   **Phase-safe low end by default:** Eliminate accidental sub-bass phase cancellation on wide unison patches via a phase-locked mono sine Sub oscillator and Bin-1-stripped harmonic layers, with a switchable `Clean Sub Bypass` vs. `Joint Sub+Mid Glue` routing toggle.
*   **Audible parity verified by ear:** Pass human listening approval on loudness-matched (±0.1 LUFS) isolated-bass A/B benchmark renders across all target sub-genres, and apply the synth directly to the **Shadows** track in Ableton Live.
*   **Clean host and DSP stability:** Pass `pluginval --strictness-level 8`, maintain zero audio-thread memory allocations, zero DC offset, clean aliasing suppression under warps and saturation, and low CPU overhead at a 128-sample buffer in Ableton Live.

## Non-Goals

*   **General-purpose synth parity:** Rebuilding the full feature set of Serum 2, Massive XL, Vital, or Pigments 7 (arbitrary modular routing, granular/spectral engines, preset browsers with thousands of patches).
*   **Duplicating Ableton Live stock mix FX in v1:** Re-implementing 3-band OTT multiband compression, post-saturation filtering/EQ, partitioned convolution IR reverb, or Mid/Side stereo widening inside v1 C++ (Ableton's `Multiband Dynamics`, `EQ Eight`, `Auto Filter`, `Hybrid Reverb`, and `Utility` handle these cleanly).
*   **Multi-format or cross-platform distribution in v1:** Shipping AU alongside VST3, or building for Windows/Linux, MPE, or a custom 64-bin live FFT drawing editor in v1.
*   **Mastered full-mix MP3 comparisons:** Validating raw synth output against lossy, mastered full-mix commercial tracks instead of loudness-matched isolated bass references.

## Open Questions

None. (Repository root resolved to `/Users/edge/deep-bass-core`; v1 UI resolved to a minimal 800×520 single-screen JUCE APVTS editor with 6 industry-standard factory presets.)

## Critical User Journeys (CUJs)

### CUJ 1: Load and Dial a Phase-Safe Liquid DnB Reese in Ableton Live

*   **Given**: The compiled `DeepBassCore.vst3` is installed in `~/Library/Audio/Plug-Ins/VST3` on macOS (`arm64`) and Ableton Live is open on the **Shadows** track at 174 BPM.
*   **When**: The producer loads `DeepBassCore` onto a MIDI track, selects the `LiquidDnBReese` preset (Mono + Legato + Always glide, 7-voice Bin-1-stripped unison, Filter Key Tracking enabled, `Clean Sub Bypass` mode), and plays a bassline with octave jumps.
*   **Then**: The sub stays mono and phase-locked with consistent level across every note, upper octave jumps open the ZDF low-pass filter smoothly without zipper noise or aliasing, and CPU stays well within real-time bounds at a 128-sample buffer.

### CUJ 2: Shape a Minimal / Dark Bass with Pre-Saturation Movement

*   **Given**: `DeepBassCore` is loaded on a MIDI track playing a sustained bass note (D0/E1) with Ableton automation lanes armed.
*   **When**: The producer selects `MinimalDeepBass` or `DarkDubstepWub`, enables the Erosion-style noise-delay stage, automates the pre-saturation 12 dB/oct low-pass cutoff (or ZDF Notch filter) on an 1/8-note grid, switches routing to `Joint Sub+Mid Glue`, and drives the ADAA1 saturator (`Tube`).
*   **Then**: The bass breathes organically with harmonic grit that tracks the moving filter without harsh aliasing foldback, DC offset, or clicks, and pairs cleanly with Ableton stock `Multiband Dynamics` / `Hybrid Reverb` downstream.

### CUJ 3: Automated DSP Verification & Human Ear-Test Benchmark

*   **Given**: The Catch2 unit test binary (`deepbass_tests`) and headless render CLI (`deepbass_bench`) are built alongside `DeepBassCore.vst3`.
*   **When**: The developer runs `ctest`, renders benchmark WAVs with `deepbass_bench` + `ffmpeg -af loudnorm=I=-14`, and runs `pluginval --strictness-level 8` on `DeepBassCore.vst3`.
*   **Then**: All automated checks pass (zero audio-thread allocations, zero NaN/Inf, DC offset < `-60 dBFS`, aliasing below per-stage thresholds, exact reported latency matching measured impulse group delay, `pluginval` passes), and the loudness-matched WAV renders are ready for human A/B ear-test approval against isolated tutorial bass clips.

## Technical Plan (Architecture)

### 1. High-Level System Architecture

`DeepBassCore` is split into two clean layers so the DSP engine compiles and runs headlessly without a DAW or GUI while reusing battle-tested headless JUCE DSP primitives:

1. **`dsp/` (`deepbass_dsp` Static Library — Headless, Zero GUI Dependency):** Links only `juce::juce_audio_basics` and `juce::juce_dsp` (zero `juce_gui_*` or DAW dependencies). Owns the monophonic bass voice, static precomputed mipmapped wavetables, oscillators, filters (`juce::dsp::StateVariableTPTFilter` + `juce::dsp::LadderFilter`), Erosion noise-delay (`juce::dsp::DelayLine<float, Lagrange3rd>`), ADAA1 saturator, modulation sources, and single-rate 2x output downsampler (`juce::dsp::Oversampling`). Compiles cleanly into `DeepBassCore.vst3`, `deepbass_tests`, and `deepbass_bench`.
2. **`plugin/` (`DeepBassCore` JUCE 8 VST3 Wrapper):** Owns `DeepBassProcessor` (`juce::AudioProcessor`), `juce::AudioProcessorValueTreeState` (APVTS) parameter layout and XML state serialization, sample-accurate MIDI/pitch-bend/CC handling, `AudioPlayHead` tempo/PPQ sync, and `DeepBassEditor` (single-screen 800×520 control panel).

### 2. Signal Flow & Single Fixed-2x Internal Rate Topology

Because the instrument is **strictly monophonic (1 voice)** on Apple Silicon, the entire synthesis and shaping graph runs at a **single fixed 2x internal sample rate** (`2 * hostSampleRate`) with **one linear-phase FIR half-band downsampler** at the master output. This eliminates dual conditional oversamplers, eliminates variable latency when automating warp parameters, improves ZDF filter accuracy under fast modulation, and produces one constant latency for `setLatencySamples()`.

```text
MIDI (Note, Velocity, Pitch Bend, CC64/123) ──► [MonoVoiceController + Amp Env + Mod Env + LFO 1/2]
                                                        │
        ┌───────────────────────────────────────────────┴───────────────────────────────┐
        ▼ (All DSP below runs at fixed 2x internal sample rate)                         ▼
  [Sub Osc: Phase-Locked Sine, 0°, Mono]                                    [Osc A: Mipmapped WT + FM/PD/Sync]
        │                                                                   [Osc B: Bin-1-Strip WT + 1-16v Unison + 5th]
        ▼                                                                               │
  [Amp Env (Sub)]                                                         ┌─────────────┴─────────────┐
        │                                                                 ▼                           ▼
        ├── Mode A (Clean Sub Bypass) ──► [0.5-Sample (2x) Match] ──┐  [Osc A]               [Osc B -> Opt HP24]
        │                                                           │     └───────────┬───────────────┘
        │                                                           │                 ▼
        │                                                           │      [Filter 1: TPT SVF / Ladder]
        │                                                           │      (LP12/24, HP, BP, Notch, KeyTrack)
        │                                                           │                 │
        │                                                           │                 ▼
        │                                                           │           [Amp Env (Mid)]
        │                                                           │                 │
        │                                                           │                 ▼
        │                                                           │      [Erosion: Noise -> Frac Delay]
        │                                                           │      (zero-latency bypass at 0%)
        │                                                           │                 │
        │                                                           │                 ▼
        │                                                           │      [Pre-Sat LP: 12 dB ZDF LP]
        │                                                           │                 │
        └── Mode B (Joint Sub+Mid Glue) ────────────────────────────┼────────────────►(+)
                                                                    │                 ▼
                                                                    │      [ADAA1 Saturator: Tanh / Tube]
                                                                    │                 │
                                                                    │                 ▼
                                                                    │      [DC Blocker: 10 Hz 1-Pole HPF]
                                                                    │                 │
                                                                    └──► [5ms Crossfade Sum] ◄──┘
                                                                                  │
                                                                                  ▼
                                                                    [2x -> 1x Linear-Phase FIR Downsampler]
                                                                                  │
                                                                                  ▼
                                                                    [Output Trim + Zero-Latency -0.3 dBFS Peak Limiter]
```

### 3. Component Design & Mathematical Contracts

*   **Static Precomputed Mipmapped Wavetable Bank (`WavetableBank`):**
    *   Because live 64-bin FFT drawing is a Non-Goal for v1, all wavetable mipmaps are precomputed **once in `prepare()`** (~1.2 MB RAM total) and selected via a plain `const` index—eliminating runtime FFT rebuilding and lock-free pointer-reclamation races completely.
    *   Each table stores `10` octave bands (`[20 Hz .. 40 Hz]`, `[40 .. 80]`, ..., up to Nyquist) × `2048` samples plus `3` wraparound guard samples (`2051` floats per band) for branchless 4-point cubic Hermite interpolation. Each band zeros all harmonics `k` where `k * bandMaxFreq >= 0.45 * internalSampleRate` and peak-normalizes to `1.0`.
    *   Base tables built via `juce::dsp::FFT` (inverse FFT from exact additive harmonic bins):
        *   `Sine`: `A[1] = 1.0`.
        *   `Saw`: `A[k] = 1.0 / k` for `k = 1..maxH`.
        *   `Square`: `A[k] = 1.0 / k` for odd `k = 1, 3, 5..maxH`.
        *   `Analog_BD_Sin`: `A[1] = 1.0, A[2] = 0.18, A[3] = 0.08, A[4] = 0.03` (warm sub-heavy sine matching Serum's `Analog_BD_Sin`).
        *   `Bins2to6_Minimal`: `A[1] = 0` (when Bin-1 Strip on, else `1.0`), `A[2..6] = {0.85, 0.70, 0.55, 0.40, 0.25}` (Tutorial #4 minimal harmonic core).
        *   `Bins2to12_Reese`: `A[1] = 0` (when Bin-1 Strip on, else `1.0`), `A[k] = 1.0 / pow(k - 1, 0.85)` for `k = 2..12` (Tutorial #5 sub-split harmonic layer).
    *   Every base table has a precomputed **Bin-1 Stripped** twin (`A[1] = 0`) selectable cleanly on Osc B with zero audio-thread allocation.
*   **Oscillators, Warps & Unison (`BassOscA`, `UnisonOscB`, `SubOsc`):**
    *   `SubOsc`: Pure phase-locked sine (`phase = 0.0` on non-legato note-on, `rand = 0`, mono), selectable octave (`-1`, `0`, `+1` relative to played MIDI note).
    *   `Osc B Modulator Tap`: Always exposes its primary voice 0 (`phase_b0`), **pre-`oscb_level` and pre-`HP24`**, running at the shared 2x internal rate so silent modulator patches (Tutorial #6 FM pluck, Tutorial #3 dark wub) work cleanly even when `oscb_level = 0`.
    *   `BassOscA` Warps (running at fixed 2x internal rate):
        *   `None`: direct phase lookup `wt(p)`.
        *   `FM (From B)`: phase modulation `wt(wrap(p + warpAmt * 0.5f * oscB_voice0))` (max deviation `±π` rad).
        *   `PD (Phase Distortion)`: piecewise-linear phase bend around knee `k = 0.5f - 0.45f * warpAmt` mapping `[0, k] -> [0, 0.5]` and `[k, 1] -> [0.5, 1.0]`.
        *   `Hard Sync`: slave phase increments at `(1.0f + 7.0f * warpAmt) * baseInc` and resets to `0` on master cycle wrap.
    *   `UnisonOscB`: `1` to `16` voices; symmetric detune across `[-detuneCents, +detuneCents]` (`0–50 cents` max); deterministic golden-ratio initial phase offsets (`frac(v * 0.61803398875)`) on `v >= 1` so 16-voice note-on never produces a DC/phase-aligned spike; constant-power stereo pan spread scaled by `oscb_unison_width`; gain normalized by `1.0f / sqrt(numVoices)`; optional `+7 st` (perfect fifth) pitch toggle.
*   **Voicing, Glide & Key Tracking (`MonoVoiceController`):**
    *   Fixed-capacity 16-note last-note-priority stack (zero heap). Supports `glide_mode`: `Off`, `Legato` (glide only on overlapping notes; no envelope/sub-phase retrigger), and `Always` (always exponential semitone slew over `glide_ms`).
    *   Wide MIDI pitch bend (`±2` to `±24 st`).
    *   **Filter Key Tracking:** Anchored explicitly at **Ableton `C2 = MIDI 48`** (`130.81 Hz`): `cutoffEff = cutoffHz * pow(2.0f, keyTrack * (midiNote - 48.0f) / 12.0f)`.
*   **Zero-Delay Feedback Filters (`FilterStage`):**
    *   **Filter 1:** Selects between `juce::dsp::StateVariableTPTFilter<float>` (`LP12`, `LP24` via 2-stage cascade with Butterworth Q `0.5412`/`1.3066`, `HP12`, `BP12`, `Notch`) and `juce::dsp::LadderFilter<float>` (`Ladder LP24` with bass-loss feedback compensation `u = input - k * (y4 - 0.5f * input)` when resonance rises, preserving 40–80 Hz sub weight).
    *   **Osc B HP24:** Cascaded `StateVariableTPTFilter` high-pass (`20–500 Hz`), bypassed cleanly when `oscb_hp_cutoff <= 20.5 Hz`.
    *   **Pre-Sat LP12:** Dedicated 12 dB/oct `StateVariableTPTFilter` low-pass immediately before saturation.
*   **Pre-Saturation Erosion (`ErosionDelay`):**
    *   Uses `juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd>` sized for up to `5 ms` at `2 * 192 kHz`.
    *   Deterministic seeded PRNG noise filtered by a 2-pole `StateVariableTPTFilter` band-pass (`erosion_freq`, `erosion_width` as Q `0.5–8.0`) modulates fractional delay around `1.0 ms` center (`±0.9 ms * erosion_amount`); `erosion_wide` decorrelates L/R noise seeds.
    *   **Bypass Invariant:** When `erosion_amount <= 0.001f`, `ErosionDelay` is strictly bypassed (zero added delay) so `Clean Sub Bypass` stays phase-coherent when Erosion is off.
*   **ADAA1 Saturator (`AdaaSaturator`) & DC Blocker:**
    *   Runs at the fixed 2x internal sample rate with 2 distinct, non-overlapping curves (`sat_drive` `0–24 dB`, auto-makeup scaled down gently to prevent runaway gain):
        *   `Tanh` (symmetric soft/analog clip): `f(x) = tanh(x)`, overflow-safe antiderivative `F1(x) = |x| + log1p(exp(-2|x|)) - ln(2)`.
        *   `Tube` (asymmetric harmonic warmth): `f(x) = tanh(x + b) - tanh(b)` with `b = 0.25f`, `F1(x) = F1_tanh(x + b) - x * tanh(b)`.
    *   **Singularity Guard:** Whenever `|x[n] - x[n-1]| < 1e-5f`, evaluates `f(0.5f * (x[n] + x[n-1]))` to prevent floating-point cancellation.
    *   Followed by a 10 Hz 1-pole DC blocker (`y[n] = x[n] - x[n-1] + R * y[n-1]`).
*   **Sub Routing, Crossfade & Safety Limiter (`DeepBassEngine`):**
    *   `Clean Sub Bypass` applies a 1-line `0.5f * (sub[n] + sub[n-1])` half-sample match (matching ADAA1's 0.5-sample 2x delay) and sums after the Mid DC blocker; `Joint Sub+Mid Glue` sums Sub into the Mid bus immediately before `AdaaSaturator`. Switching `sub_route_mode` crossfades over `5 ms` to prevent clicks.
    *   After the single 2x → 1x linear-phase FIR downsampler (`juce::dsp::Oversampling`), applies `output_gain` and a **zero-latency peak-envelope safety limiter** at `-0.3 dBFS` (`0.1 ms` attack / `50 ms` release gain computer—zero lookahead latency and minimal harmonic distortion on clean sub).
*   **Modulation Sources (`AdsrEnvelope`, `CurvedLfo`):**
    *   `Amp Env` (applied cleanly to both Sub and Mid buses so saturation cleans up on release and idles silently) and `Mod Env`: exponential ADSR curves; non-legato note-on starts from current envelope value to prevent retrigger clicks.
    *   `LFO 1` and `LFO 2`: tempo-synced divisions (`1/16`, `1/8 t`, `1/8`, `1/4 t`, `1/4`, `1/2`, `1/1`, `2/1`, `4/1`), modes (`Retrig`, `Free` locked to `AudioPlayHead::ppqPosition`, `Envelope` one-shot holding end value), and tension/dome curve `y = pow(sin(pi * phase), exp(shape * 2))`.
    *   **5 Direct Modulation Depth Controls (replacing generic ModMatrix):** `mod_env_to_filter`, `lfo1_to_filter`, `lfo1_to_oscb_level` (unipolar `0..1` for Tutorial #5), `lfo2_to_presat_lp`, and `lfo2_to_erosion` (cutoff depths in `±6` octaves, clamped `[20 Hz, 18 kHz]`).
*   **Parameter Smoothing & Host Edge Cases:**
    *   All continuous parameters smoothed via `juce::SmoothedValue` (`10 ms` ramp). Supported sample rates: `44.1–192 kHz`. Defensive internal chunking handles `numSamples == 0` or `numSamples > maxBlockSize`. MIDI omni channel; CC 64 (sustain) and CC 123 (all notes off) handled cleanly; `AudioPlayHead` defaults to `120.0 BPM` if absent; `juce::ScopedNoDenormals` guards `processBlock`.

## Non-Functional Requirements

*   **Performance & Latency:**
    *   Target < **8% single-core CPU** on Apple Silicon (`arm64`) at `48 kHz`, `128-sample` buffer with 16-voice Osc B unison at the fixed 2x internal sample rate.
    *   Report exact constant downsampler latency from `juce::dsp::Oversampling::getLatencyInSamples()` to Ableton Live via `AudioProcessor::setLatencySamples()` (typically `~12–16` samples, `< 0.5 ms`).
*   **Host Stability & State Integrity:**
    *   Must pass `pluginval --strictness-level 8` on macOS (`arm64`) without crashes, automation glitches, or audio-thread violations.
    *   Stable APVTS parameter IDs and XML root `<DeepBassCoreState schemaVersion="1">` (gracefully ignoring unknown future fields / falling back to defaults on missing keys) so Ableton Live projects (including **Shadows**) recall identically across rebuilds.
*   **Licensing:**
    *   JUCE 8 under GPLv3 (zero cost for personal/open-source builds); no proprietary third-party SDK dependencies beyond JUCE's bundled VST3 SDK headers.

## Risks & Mitigations

| Risk / Failure Mode | Impact | Concrete Mitigation |
|---|---|---|
| **macOS Gatekeeper / unsigned VST3 load rejection** | Ableton Live refuses or quarantines freshly compiled `DeepBassCore.vst3`. | Ad-hoc codesign (`codesign --force --deep --sign - ~/Library/Audio/Plug-Ins/VST3/DeepBassCore.vst3`) as a post-build CMake step on macOS. |
| **CPU spike under 16-voice unison at fixed 2x rate** | Audio dropouts at 128-sample buffer in Ableton Live. | Monophonic (1-voice) architecture keeps worst-case voice count to `1 Sub + 1 Osc A + 16 Osc B = 18` table lookups at 2x (~2–4% of one M-series core); verify CPU time in `deepbass_bench`. |
| **Numerical instability / NaN under extreme drive & resonance** | Silent output or loud clicks in DAW. | Avoid `-ffast-math` (use `-O3 -fno-math-errno -fno-trapping-math`), enforce overflow-safe `F1(x)`, ADAA `< 1e-5f` midpoint fallback, `ScopedNoDenormals`, and Catch2 extreme-parameter fuzz tests. |
| **Sample-rate & block-size edge cases (`44.1–192 kHz`, sub-blocks)** | Buffer overruns or wrong filter/delay scaling. | Recompute mipmap octave cutoffs, delay buffer capacity, and smoother step counts in `prepare()`; chunk arbitrary `numSamples` inside `processBlock`. |
| **JUCE 8 GPLv3 licensing boundary** | Cannot distribute closed-source commercial binaries without a JUCE license. | Plugin is built for personal/open-source studio use; if commercial distribution is ever desired later, purchase a JUCE Indie license or keep source GPLv3. |
| **Schedule / parity stall** | Engineering effort exceeds value vs. buying a synth. | Enforce hard fallback rule: if any blocker costs > 2 days and cannot be resolved cleanly, fall back to a <= $300 commercial synth (Massive XL / Pigments 7 / Serum 2). |

## Alternatives Considered

### Alternative A: Ableton Instrument Rack + Free Vital ($0, ~1 Weekend)

*   **Pros:** Zero C++ development or maintenance overhead; Vital already includes an FFT harmonic bin editor, 3 oscillators, FM, 16-voice unison, filters, and multiband compression, and pairs directly with Ableton's stock `Erosion`, `EQ Eight`, `Saturator`, `Multiband Dynamics`, and `Hybrid Reverb`.
*   **Cons:** Relies on stitching together an external third-party synth and multi-device Ableton racks per track rather than owning a single custom DSP codebase; does not exercise or compound the team's agentic C++ engineering workflow.
*   **Reason for Rejection:** Rejected by author: prefers building a custom C++20 instrument from scratch to own the DSP codebase, tailor the deep-bass controls directly to the tutorial techniques, and leverage agentic coding capabilities.

### Alternative B: Full Commercial-Synth Monolith in C++ (Serum 2 / Pigments 7 Scope, 3–6+ Months)

*   **Pros:** Self-contained single plugin with built-in 3-band LR4 OTT, partitioned convolution IR reverb, Mid/Side stereo widening, dual VST3 + AU targets, and a custom 64-bin live FFT drawing editor.
*   **Cons:** Duplicates battle-tested mix FX already built into Ableton Live, doubles macOS host validation overhead (`auval` + VST3), and inflates implementation and UI work by ~70% with high risk of stalling before reaching a playable ear test.
*   **Reason for Rejection:** Rejected by author (recorded in `concepts_brief.md`): cutting non-core mix FX and AU from v1 delivers the exact deep-bass synthesis core much faster while keeping Ableton Live responsible for mix/bus effects.

### Alternative C: Purchase a Commercial Synthesizer (Massive XL $99 / Pigments 7 $199 / Serum 2 $249 or $9.99/mo Splice)

*   **Pros:** Immediate availability in 10 minutes, zero engineering or maintenance effort, and 1-to-1 tutorial/preset ecosystem match (especially Serum 2).
*   **Cons:** Requires ongoing or upfront spend ($99–$249) primarily for broad general-purpose engines and preset packs rather than a tailored deep-bass core, with no source-code ownership.
*   **Reason for Rejection:** Rejected by author as primary path: aims to achieve audible parity at zero commercial VST cost. Retained only as a hard-capped fallback (<= $300 only if a specific engineering blocker would cost more than 2 days).

### Alternative D: Rust (`nih-plug`) or Cycling '74 RNBO / `gen~`

*   **Pros:** Rust offers memory safety without C++ footguns; RNBO/`gen~` allow rapid visual DSP prototyping with C++ export.
*   **Cons:** `nih-plug` is effectively in maintenance mode and inherits GPLv3 copyleft friction via `vst3-sys`; RNBO cloud VST3 exports ship with rigid generic UIs unless wrapped inside JUCE anyway, while `gen~` cannot emit VST3 plugins standalone.
*   **Reason for Rejection:** Rejected by author: JUCE 8 (C++20) is the industry standard for Ableton Live VST3 host compatibility, sample-accurate automation, and custom UI extensibility.

--------------------------------------------------------------------------------

## Additional Resources

*   Local session artifact: [tutorial_analysis.md](file:///Users/edge/.gemini/antigravity/brain/6d69d1cf-23ed-432d-8835-aa61183454d3/tutorial_analysis.md) — Full transcripts, visually verified VST lists, and step-by-step recipes across the 8 core deep-bass tutorials.
*   Local session artifact: [dsp_synth_blueprint.md](file:///Users/edge/.gemini/antigravity/brain/6d69d1cf-23ed-432d-8835-aa61183454d3/dsp_synth_blueprint.md) — Reddit `r/AudioProgramming`, `r/DSP`, `r/dnbproduction`, and `r/ableton` synthesis incorporating the 2 additional Liquid DnB guides.
*   Local session artifact: [concepts_brief.md](file:///Users/edge/.gemini/antigravity/brain/6d69d1cf-23ed-432d-8835-aa61183454d3/concepts_brief.md) — 7-lens Goldfish brainstorm brief and locked architectural decisions.
*   Open-source C++/JUCE reference implementations (GPLv3, for DSP architecture study): [Vital](https://github.com/mtytel/vital), [Surge XT](https://github.com/surge-synthesizer/surge), [Odin 2](https://github.com/TheWaveWarden/odin2).

## Future Improvements

*   **Audio Unit (AU) target:** Enable `AU` alongside `VST3` in `CMakeLists.txt` and validate with `auval` if Logic Pro or AU-only hosting is ever needed.
*   **Phase 2 built-in mix FX:** Optionally add LR4 3-band OTT, Mid/Side stereo width, and zero-latency partitioned convolution IR loading if standalone operation outside Ableton's stock rack becomes desirable.
*   **Interactive 64-bin FFT wavetable editor UI:** Add a custom clickable harmonic-bar editor (backed by a triple-buffered lock-free reclamation queue) and live oscilloscope once v1 passes ear-test benchmarks.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

All files live in a new standalone CMake repository at `/Users/edge/deep-bass-core`. Work is partitioned into **3 incremental, buildable phases**.

### Incremental Implementation Phases

*   **Phase 1 (Core Build + Oscillators + Unit Tests):** `CMakeLists.txt`, `Parameters.h`, `WavetableBank`, `Oscillators`, and Phase 1 `DspUnitTests` (Bin-1 attenuation > 60 dB, static mipmap aliasing < `-80 dB`, unison gain/phase). *Checkpoint:* `cmake --build build && ctest` green.
*   **Phase 2 (Full DSP Graph + Presets + Headless Benchmark):** `Filters`, `ErosionAndSaturator`, `Modulation`, `DeepBassEngine`, `FactoryPresets`, full `DspUnitTests` (zero-allocation guard, ADAA continuity, DC offset, ladder bass retention, latency/phase alignment), and `BenchmarkRunner` + `ffmpeg` LUFS normalization. *Checkpoint:* `ctest` green + 6 normalized WAVs rendered for human ear-test.
*   **Phase 3 (JUCE VST3 Plugin + UI + Host Validation):** `PluginProcessor`, `PluginEditor`, `README.md`, ad-hoc codesign, `pluginval --strictness-level 8`, and Ableton Live smoke test on **Shadows**. *Checkpoint:* `pluginval` passes and VST3 loads cleanly in Ableton.

### Canonical APVTS Parameter Schema (`dsp/include/deepbass/Parameters.h`)

All IDs below are frozen for `schemaVersion="1"` XML state recall. Continuous floats smooth over `10 ms` (`Multiplicative` for Hz/gain, `Linear` for 0–1/cents/octaves); discrete `Choice`/`Int`/`Bool` parameters do not smooth (except `sub_route_mode`, which triggers a `5 ms` crossfade).

| Literal ID | Type | Range / Choices | Default | Unit / Skew |
|---|---|---|---|---|
| `sub_level` | Float | `0.0 .. 1.0` | `0.75` | Linear |
| `sub_octave` | Int | `-1 .. +1` | `0` | oct |
| `sub_route_mode` | Choice | `Clean Sub Bypass`, `Joint Sub+Mid Glue` | `0` | 5 ms xfade |
| `osca_wave` | Choice | `Sine`, `Saw`, `Square`, `Analog_BD_Sin`, `Bins2to6_Minimal`, `Bins2to12_Reese` | `1` (Saw) | — |
| `osca_octave` | Int | `-3 .. +2` | `-1` | oct |
| `osca_level` | Float | `0.0 .. 1.0` | `0.70` | Linear |
| `osca_warp_mode` | Choice | `None`, `FM (From B)`, `PD`, `Hard Sync` | `0` | — |
| `osca_warp_amt` | Float | `0.0 .. 1.0` | `0.0` | Linear |
| `oscb_wave` | Choice | `Sine`, `Saw`, `Square`, `Analog_BD_Sin`, `Bins2to6_Minimal`, `Bins2to12_Reese` | `5` (Bins2to12) | — |
| `oscb_octave` | Int | `-3 .. +2` | `0` | oct |
| `oscb_fifth_enable` | Bool | `false / true` | `false` | `+7 st` |
| `oscb_bin1_strip` | Bool | `false / true` | `true` | — |
| `oscb_unison_voices` | Int | `1 .. 16` | `7` | voices |
| `oscb_unison_detune` | Float | `0.0 .. 50.0` | `18.0` | cents |
| `oscb_unison_width` | Float | `0.0 .. 1.0` | `0.80` | Linear |
| `oscb_hp_cutoff` | Float | `20.0 .. 500.0` | `20.0` | Hz (log skew `0.35`, `<=20.5` bypass) |
| `oscb_level` | Float | `0.0 .. 1.0` | `0.65` | Linear |
| `glide_mode` | Choice | `Off`, `Legato`, `Always` | `1` (Legato) | — |
| `glide_ms` | Float | `0.0 .. 500.0` | `45.0` | ms (skew `0.4`) |
| `pitch_bend_range` | Int | `2 .. 24` | `12` | semitones |
| `filter_type` | Choice | `SVF LP12`, `SVF LP24`, `SVF HP12`, `SVF BP12`, `SVF Notch`, `Ladder LP24` | `1` (SVF LP24) | — |
| `filter_cutoff` | Float | `20.0 .. 18000.0` | `450.0` | Hz (log skew `0.25`) |
| `filter_res` | Float | `0.0 .. 0.90` | `0.15` | Linear |
| `filter_keytrack` | Float | `0.0 .. 1.0` | `0.50` | C2 = MIDI 48 |
| `erosion_amount` | Float | `0.0 .. 1.0` | `0.0` | `<=0.001` bypass |
| `erosion_freq` | Float | `200.0 .. 12000.0` | `2620.0` | Hz (log skew `0.3`) |
| `erosion_width` | Float | `0.5 .. 8.0` | `2.26` | Q |
| `erosion_wide` | Bool | `false / true` | `true` | L/R decorr |
| `presat_lp_cutoff` | Float | `40.0 .. 18000.0` | `18000.0` | Hz (log skew `0.25`) |
| `sat_mode` | Choice | `Tanh`, `Tube` | `1` (Tube) | ADAA1 @ 2x |
| `sat_drive_db` | Float | `0.0 .. 24.0` | `6.0` | dB |
| `amp_attack_ms` | Float | `0.5 .. 2000.0` | `5.0` | ms (skew `0.3`) |
| `amp_decay_ms` | Float | `5.0 .. 4000.0` | `250.0` | ms (skew `0.3`) |
| `amp_sustain` | Float | `0.0 .. 1.0` | `0.90` | Linear |
| `amp_release_ms` | Float | `5.0 .. 3000.0` | `60.0` | ms (skew `0.3`) |
| `mod_attack_ms` | Float | `0.5 .. 2000.0` | `2.0` | ms (skew `0.3`) |
| `mod_decay_ms` | Float | `5.0 .. 4000.0` | `220.0` | ms (skew `0.3`) |
| `mod_sustain` | Float | `0.0 .. 1.0` | `0.0` | Linear |
| `mod_release_ms` | Float | `5.0 .. 3000.0` | `80.0` | ms (skew `0.3`) |
| `lfo1_rate` | Choice | `1/16`, `1/8 t`, `1/8`, `1/4 t`, `1/4`, `1/2`, `1/1`, `2/1`, `4/1` | `5` (`1/2`) | Host BPM |
| `lfo1_shape` | Float | `-1.0 .. +1.0` | `0.0` | Dome/tension |
| `lfo1_mode` | Choice | `Retrig`, `Free`, `Envelope` | `0` (Retrig) | — |
| `lfo2_rate` | Choice | `1/16`, `1/8 t`, `1/8`, `1/4 t`, `1/4`, `1/2`, `1/1`, `2/1`, `4/1` | `2` (`1/8`) | Host BPM |
| `lfo2_shape` | Float | `-1.0 .. +1.0` | `0.0` | Dome/tension |
| `lfo2_mode` | Choice | `Retrig`, `Free`, `Envelope` | `0` (Retrig) | — |
| `mod_env_to_filter` | Float | `-6.0 .. +6.0` | `0.0` | octaves |
| `lfo1_to_filter` | Float | `-6.0 .. +6.0` | `0.0` | octaves |
| `lfo1_to_oscb_level` | Float | `0.0 .. 1.0` | `0.0` | unipolar |
| `lfo2_to_presat_lp` | Float | `-6.0 .. +6.0` | `0.0` | octaves |
| `lfo2_to_erosion` | Float | `0.0 .. 1.0` | `0.0` | unipolar |
| `output_gain_db` | Float | `-24.0 .. +12.0` | `0.0` | dB |

### Industry-Standard Factory Presets (`dsp/include/deepbass/FactoryPresets.h`)

6 presets mirroring the signature deep-bass archetypes of Serum 2, Massive XL, and Vital (non-default overrides shown):

| Preset | Industry Archetype | Key Non-Default Parameters |
|---|---|---|
| `LiquidDnBReese` | Serum / Liquid DnB Reese (Calibre / MOONBOY / DNB Academy) | `sub_route_mode=Clean Sub Bypass`, `osca_wave=Saw`, `oscb_wave=Bins2to12_Reese`, `oscb_bin1_strip=true`, `oscb_unison_voices=7`, `oscb_unison_detune=20`, `glide_mode=Always`, `glide_ms=75`, `filter_type=SVF LP24`, `filter_cutoff=320`, `filter_keytrack=0.75`, `sat_mode=Tanh`, `sat_drive_db=5` |
| `MinimalDeepBass` | Serum / Minimal DnB Roller (Screamarts / DNB Academy #4) | `sub_route_mode=Joint Sub+Mid Glue`, `osca_wave=Bins2to6_Minimal`, `osca_octave=-2`, `oscb_wave=Sine`, `oscb_fifth_enable=true`, `oscb_unison_voices=5`, `oscb_hp_cutoff=180`, `erosion_amount=0.36`, `erosion_freq=2620`, `erosion_width=2.26`, `presat_lp_cutoff=1200`, `lfo2_rate=1/8`, `lfo2_to_presat_lp=2.2`, `sat_mode=Tube`, `sat_drive_db=6.3` |
| `DarkDubstepWub` | Serum 2 / Dark Dubstep Wub (Dripment #3) | `sub_route_mode=Joint Sub+Mid Glue`, `osca_wave=Sine`, `osca_warp_mode=PD`, `osca_warp_amt=0.43`, `oscb_wave=Sine`, `oscb_level=0.35`, `filter_type=SVF LP12`, `filter_cutoff=65`, `lfo1_rate=1/8 t`, `lfo1_shape=-0.35`, `lfo1_to_filter=4.2`, `sat_mode=Tube`, `sat_drive_db=12` |
| `DeepHouseFMPluck` | Vital / Selected Deep House FM Pluck (Sam Smyers #6) | `sub_route_mode=Clean Sub Bypass`, `osca_wave=Sine`, `osca_octave=-2`, `osca_warp_mode=FM (From B)`, `osca_warp_amt=0.62`, `oscb_wave=Analog_BD_Sin`, `oscb_octave=0`, `oscb_level=0.0` (silent modulator), `filter_type=SVF LP24`, `filter_cutoff=140`, `mod_decay_ms=180`, `mod_env_to_filter=4.5`, `amp_sustain=0.35`, `sat_drive_db=3` |
| `DeepHouseResoSub` | Vital / Serum Resonant Sub (Sam Smyers #6) | `sub_route_mode=Joint Sub+Mid Glue`, `sub_level=0.4`, `osca_wave=Square`, `osca_octave=-2`, `oscb_wave=Saw`, `oscb_octave=-1`, `oscb_bin1_strip=false`, `oscb_unison_voices=1`, `filter_type=Ladder LP24`, `filter_cutoff=135`, `filter_res=0.65`, `sat_mode=Tanh`, `sat_drive_db=4` |
| `NeuroNotchReese` | Massive XL / Neuro Talking Reese (`r/dnbproduction`) | `sub_route_mode=Clean Sub Bypass`, `osca_wave=Saw`, `oscb_wave=Saw`, `oscb_bin1_strip=true`, `oscb_unison_voices=16`, `oscb_unison_detune=28`, `filter_type=SVF Notch`, `filter_cutoff=480`, `filter_res=0.55`, `lfo1_rate=1/2`, `lfo1_to_filter=2.8`, `erosion_amount=0.22`, `sat_mode=Tube`, `sat_drive_db=11` |

### Target Files to Create

#### 1. `CMakeLists.txt` (Create)
*   **Type / Scope:** Root CMake 3.22+ / Ninja build configuration (C++20, `CMAKE_OSX_ARCHITECTURES arm64`, `CMAKE_OSX_DEPLOYMENT_TARGET 13.0`).
*   **Proposed Changes:**
    *   Pin **JUCE `8.0.6`** and **Catch2 `v3.7.1`** via `FetchContent`.
    *   Compiler flags: `-O3 -fno-math-errno -fno-trapping-math -Wall -Wextra -Wpedantic` (explicitly omitting `-ffast-math` so IEEE-754 `std::isnan`/`std::isinf` and ADAA differences remain exact).
    *   Define **four** targets:
        1. `deepbass_dsp` (`STATIC`, linking `juce::juce_audio_basics` and `juce::juce_dsp` only — zero GUI dependency).
        2. `DeepBassCore` (`juce_add_plugin` with `FORMATS VST3 Standalone`, `COMPANY_NAME "EdgeAudio"`, `PRODUCT_NAME "DeepBassCore"`, `BUNDLE_ID "com.edgeaudio.deepbasscore"`, `PLUGIN_MANUFACTURER_CODE Edge`, `PLUGIN_CODE Dbcr`, `IS_SYNTH TRUE`, `NEEDS_MIDI_INPUT TRUE`, `COPY_PLUGIN_AFTER_BUILD TRUE`, plus post-build `codesign --force --deep --sign -` on macOS).
        3. `deepbass_tests` (Catch2 unit test executable registered with CTest).
        4. `deepbass_bench` (headless 48 kHz / 24-bit WAV benchmark CLI).

#### 2. `dsp/include/deepbass/Parameters.h` (Create)
*   **Type / Scope:** Frozen APVTS parameter IDs, ranges, enum tables, and `ParameterSnapshot` POD struct matching the table above.

#### 3. `dsp/include/deepbass/WavetableBank.h` & `dsp/src/WavetableBank.cpp` (Create)
*   **Type / Scope:** Static precomputed mipmapped wavetables (`10` octave bands × `2051` samples) built once in `prepare()` via `juce::dsp::FFT`, including Bin-1-stripped twins.

#### 4. `dsp/include/deepbass/Oscillators.h` & `dsp/src/Oscillators.cpp` (Create)
*   **Type / Scope:** `SubOsc` (phase-locked sine), `BassOscA` (`FM`/`PD`/`Hard Sync` warps at 2x), and `UnisonOscB` (`1–16` voices, golden-ratio phase spread, constant-power pan, `1/sqrt(N)` gain, `+7 st` fifth, pre-level voice-0 modulator tap).

#### 5. `dsp/include/deepbass/Filters.h` & `dsp/src/Filters.cpp` (Create)
*   **Type / Scope:** Thin wrappers around `juce::dsp::StateVariableTPTFilter` (`LP12/LP24/HP12/BP12/Notch`, Osc B `HP24`, `Pre-Sat LP12`) and `juce::dsp::LadderFilter` (bass-compensated `Ladder LP24`).

#### 6. `dsp/include/deepbass/ErosionAndSaturator.h` & `dsp/src/ErosionAndSaturator.cpp` (Create)
*   **Type / Scope:** `ErosionDelay` (`juce::dsp::DelayLine<float, Lagrange3rd>` with zero-latency bypass at `amount <= 0.001f`), `AdaaSaturator` (`Tanh` + `Tube` with overflow-safe `F1(x)` and `< 1e-5f` midpoint fallback), and 10 Hz DC blocker.

#### 7. `dsp/include/deepbass/Modulation.h` & `dsp/src/Modulation.cpp` (Create)
*   **Type / Scope:** `MonoVoiceController` (16-note last-note stack, `Off`/`Legato`/`Always` glide, pitch bend, C2=48 key tracking), `AdsrEnvelope`, and `CurvedLfo` (host BPM + `ppqPosition` sync).

#### 8. `dsp/include/deepbass/DeepBassEngine.h` & `dsp/src/DeepBassEngine.cpp` (Create)
*   **Type / Scope:** Fixed-2x monophonic DSP graph integrating all stages, 5 ms `sub_route_mode` crossfade, single `juce::dsp::Oversampling` 2x→1x linear-phase FIR downsampler, `getLatencySamples()`, and zero-latency `-0.3 dBFS` peak-envelope safety limiter.

#### 9. `dsp/include/deepbass/FactoryPresets.h` (Create)
*   **Type / Scope:** Concrete `ParameterSnapshot` definitions for all 6 industry-standard presets in the table above.

#### 10. `plugin/PluginProcessor.h` & `plugin/PluginProcessor.cpp` (Create)
*   **Type / Scope:** JUCE 8 VST3 `AudioProcessor` owning `APVTS`, `<DeepBassCoreState schemaVersion="1">` XML state, `AudioPlayHead` BPM/PPQ fallback (`120.0 BPM`), sample-accurate MIDI/CC64/CC123 splitting, `setLatencySamples()`, `getNumPrograms`/`setCurrentProgram` synced to the 6 factory presets via APVTS gesture notifications, and `juce::ScopedNoDenormals`.

#### 11. `plugin/PluginEditor.h` & `plugin/PluginEditor.cpp` (Create)
*   **Type / Scope:** Clean single-screen `800×520` JUCE UI organized into 4 horizontal strips (`Strip 1: Sub & Oscillators`, `Strip 2: Filter & Glide`, `Strip 3: Erosion & ADAA Saturation`, `Strip 4: Envelopes, LFOs & Preset Selector`) using standard `juce::Slider`/`ComboBox`/`ToggleButton` APVTS attachments.

#### 12. `tests/DspUnitTests.cpp` & `bench/BenchmarkRunner.cpp` (Create)
*   **Type / Scope:** Catch2 unit tests + headless 48 kHz / 24-bit WAV renderer (`juce::WavAudioFormat`).
*   **Unit Test Stimuli & Pass Criteria (`DspUnitTests.cpp`):**
    1. *Zero Audio-Thread Allocations:* Scoped global `operator new` counter around `engine.process()` over 100 blocks asserts `0` allocations.
    2. *Numerical Fuzz & ADAA Continuity:* Sweeping extreme drive (`24 dB`) + resonance (`0.9`) + identical consecutive samples (`x[n] == x[n-1]`) produces `0` NaN/Inf.
    3. *Bin-1 Strip Attenuation:* Osc B `Bins2to12_Reese` at `E1` (`41.2 Hz`, 48 kHz, 8192-pt Hann FFT) has fundamental bin `> 60 dB` below harmonic 2.
    4. *DC Offset:* `Tube` mode at `+18 dB` drive on `55 Hz` sine over 2 s settles to `|mean| < -60 dBFS`.
    5. *Per-Stage Aliasing Floor:* Static mipmap `Saw` at `1 kHz` has non-harmonic foldback `< -80 dB`; 2x ADAA1 `Tanh` at `+6 dB` drive on `1 kHz` sine has non-harmonic foldback `< -65 dB` below `10 kHz`.
    6. *Latency & Sub Phase Alignment:* Impulse-response peak of Mid bus equals `engine.getLatencySamples() ± 0.5` samples; `Clean Sub Bypass` L/R correlation below `100 Hz` is `> +0.95` and `Sub + Mid` fundamental sum shows no cancellation dip (`> +3 dB` over solo).
    7. *Voice & Filter Behavior:* Last-note-priority, legato no-retrigger, `Ladder LP24` at `0.75` resonance retains 55 Hz fundamental within `3 dB` of `0.0` resonance, and XML state round-trip matches all parameter values.
*   **Headless Benchmark (`BenchmarkRunner.cpp`):** Renders 6 deterministic 4-bar (`174 BPM` for DnB, `140 BPM` for Dubstep, `124 BPM` for Deep House) raw 48 kHz / 24-bit WAV clips with realistic MIDI octave jumps, legato glides, and automated cutoff/notch sweeps into `./bench_wavs/raw/`, then normalized to `-14 LUFS` via `ffmpeg -af loudnorm=I=-14` for ear-test A/B comparison.

#### 13. `README.md` (Create)
*   **Type / Scope:** Build, CTest, `deepbass_bench` + `ffmpeg` normalization, `pluginval`, and Ableton Live VST3 rescan instructions.

### Verification Plan

*   **Compilation / Build:**
    ```bash
    cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ```
*   **Unit Tests (All 7 DSP & Host Invariants):**
    ```bash
    ctest --test-dir build --output-on-failure
    ```
*   **Headless Ear-Test Benchmark Renders (48 kHz / 24-bit WAV normalized to `-14 LUFS`):**
    ```bash
    ./build/deepbass_bench --out ./bench_wavs/raw
    for f in ./bench_wavs/raw/*.wav; do
      ffmpeg -y -i "$f" -af loudnorm=I=-14:TP=-1.0:LRA=11 "./bench_wavs/$(basename "$f")"
    done
    ```
*   **Host & VST3 Stability Validation (`pluginval`):**
    ```bash
    /Applications/pluginval.app/Contents/MacOS/pluginval \
      --strictness-level 8 \
      --validate ~/Library/Audio/Plug-Ins/VST3/DeepBassCore.vst3
    ```
*   **Ableton Live Smoke Test:** Load `DeepBassCore.vst3` on the **Shadows** track at `48 kHz` / `128-sample` buffer, verify `< 8%` CPU, zero zipper noise on automated cutoff/notch sweeps, and identical preset recall after save/reopen.

--------------------------------------------------------------------------------

*Drafted with EGM*
