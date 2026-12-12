# DeepBassCore VST3 — Usage & Agent Handoff Guide

This document gives another coding/audio agent (or human producer) everything needed to load, automate, test, and use **`DeepBassCore.vst3`** inside **Ableton Live on macOS (`arm64`)**—including applying it directly to the **Shadows** track.

---

## 1. Installed Paths & Build Artifacts

- **Installed VST3 Bundle (auto-copied & ad-hoc codesigned):**
  `~/Library/Audio/Plug-Ins/VST3/DeepBassCore.vst3`
- **Source Repository (Open Source / GPLv3):**
  `/Users/edge/deep-bass-core`
- **Design Specification:**
  `/Users/edge/deep-bass-core/docs/designs/deep-bass-core.md`
- **6 Loudness-Normalized (`-14 LUFS`, 48 kHz / 24-bit) Ear-Test Benchmark WAVs:**
  - `/Users/edge/deep-bass-core/bench_wavs/01_LiquidDnBReese.wav`
  - `/Users/edge/deep-bass-core/bench_wavs/02_MinimalDeepBass.wav`
  - `/Users/edge/deep-bass-core/bench_wavs/03_DarkDubstepWub.wav`
  - `/Users/edge/deep-bass-core/bench_wavs/04_DeepHouseFMPluck.wav`
  - `/Users/edge/deep-bass-core/bench_wavs/05_DeepHouseResoSub.wav`
  - `/Users/edge/deep-bass-core/bench_wavs/06_NeuroNotchReese.wav`

---

## 2. Loading `DeepBassCore.vst3` in Ableton Live

1. Open Ableton Live → **Settings → Plug-Ins**.
2. Ensure **Use VST3 Plug-In System Folders** is enabled and click **Rescan**.
3. In Ableton's Browser, go to **Plug-Ins → VST3 → EdgeAudio → DeepBassCore**.
4. Drag **DeepBassCore** onto your bass MIDI track (e.g., **Shadows**).
5. **Recommended Downstream Ableton Stock Chain** (intentionally kept out of v1 C++ to avoid duplicating stock Ableton devices):
   - **Ableton `Multiband Dynamics` (`OTT` preset at `15–20%` Amount)** for club density
   - **Ableton `EQ Eight`** (optional gentle dip around `150 Hz` after OTT, or post-saturation filter moves)
   - **Ableton `Hybrid Reverb`** (Convo-only Plate at `15–20%` Wet on mid/dark dubstep hits; high-pass reverb return at `150 Hz`)
   - **Ableton `Utility`** (optional Bass Mono below `100 Hz` if adding stereo FX downstream)

---

## 3. Built-In Industry-Standard Factory Presets

Select presets via the top-right dropdown in the `DeepBassCore` UI **or** via Ableton's VST3 program bar (`0–5`):

| Index | Preset Name | Style / Reference | Sub Routing | Best MIDI Range & Automation Tips |
|---|---|---|---|---|
| `0` | **`LiquidDnBReese`** | Liquid DnB Reese (Calibre / MOONBOY / DNB Academy) | `Clean Sub Bypass` | `B1–B2` (MIDI 35–47) with overlapping legato octave jumps. Filter KeyTrack (`0.75`) automatically opens upper harmonics on octave jumps. |
| `1` | **`MinimalDeepBass`** | Minimal DnB Roller (Screamarts / DNB Academy) | `Joint Sub+Mid Glue` | `E1–G1` (MIDI 38–43) sustained notes. Automate `presat_lp_cutoff` on an 1/8 grid into `Tube` ADAA1 saturation. |
| `2` | **`DarkDubstepWub`** | Dark Dubstep Wub (Dripment / Serum 2) | `Joint Sub+Mid Glue` | Sustained `D1` (MIDI 38) + MIDI Pitch Bend (`±12 st`). Automate `lfo1_rate` across `1/8 t`, `1/4 t`, `1/4`. |
| `3` | **`DeepHouseFMPluck`** | Deep House FM Pluck (Sam Smyers / Vital) | `Clean Sub Bypass` | Short rhythmic stabs `F2–C3` (MIDI 51–60). Osc B runs as a silent pre-level FM modulator into Osc A. |
| `4` | **`DeepHouseResoSub`** | Resonant Deep House Sub (Vital / Serum) | `Joint Sub+Mid Glue` | Legato bassline `F2–C3` (MIDI 51–60). Uses bass-compensated ZDF 4-pole `Ladder LP24` at `0.65` resonance. |
| `5` | **`NeuroNotchReese`** | Neuro Talking Reese (Massive XL / `r/dnbproduction`) | `Clean Sub Bypass` | `B1–B2` sustained glides. 16-voice Bin-1-stripped unison saws into swept `SVF Notch` + `Erosion` + `Tube` drive. |

---

## 4. Key APVTS Parameter IDs for Automation & Scripting

All 51 parameter IDs are frozen under `<DeepBassCoreState schemaVersion="1">`. Most useful automation targets:

- **Sub & Routing:** `sub_level` (`0..1`), `sub_octave` (`-1..+1`), `sub_route_mode` (`0 = Clean Sub Bypass`, `1 = Joint Sub+Mid Glue`, 5 ms clickless crossfade)
- **Oscillators & Warps:** `osca_wave`, `osca_octave` (`-3..+2`), `osca_level`, `osca_warp_mode` (`None`, `FM (From B)`, `PD`, `Hard Sync`), `osca_warp_amt` (`0..1`), `oscb_wave`, `oscb_bin1_strip` (`bool`), `oscb_fifth_enable` (`bool`), `oscb_unison_voices` (`1..16`), `oscb_unison_detune` (`0..50 cents`), `oscb_unison_width` (`0..1`), `oscb_hp_cutoff` (`20..500 Hz`, `<=20.5` bypass), `oscb_level`
- **Voicing & Filter:** `glide_mode` (`Off`, `Legato`, `Always`), `glide_ms` (`0..500 ms`), `pitch_bend_range` (`2..24 st`), `filter_type` (`SVF LP12`, `SVF LP24`, `SVF HP12`, `SVF BP12`, `SVF Notch`, `Ladder LP24`), `filter_cutoff` (`20..18000 Hz`), `filter_res` (`0..0.90`), `filter_keytrack` (`0..1`, anchored at Ableton `C2 = MIDI 48`)
- **Pre-Sat Movement & ADAA1 Saturation:** `erosion_amount` (`0..1`, `<=0.001` zero-latency bypass), `erosion_freq` (`200..12000 Hz`), `erosion_width` (`0.5..8.0 Q`), `erosion_wide` (`bool`), `presat_lp_cutoff` (`40..18000 Hz`), `sat_mode` (`Tanh`, `Tube`), `sat_drive_db` (`0..24 dB`)
- **Modulation & Output:** `lfo1_rate` / `lfo2_rate` (`1/16`, `1/8 t`, `1/8`, `1/4 t`, `1/4`, `1/2`, `1/1`, `2/1`, `4/1`), `lfo1_shape` / `lfo2_shape` (`-1..+1`), `lfo1_mode` / `lfo2_mode` (`Retrig`, `Free` PPQ-locked, `Envelope`), `mod_env_to_filter`, `lfo1_to_filter`, `lfo1_to_oscb_level`, `lfo2_to_presat_lp`, `lfo2_to_erosion`, `output_gain_db` (`-24..+12 dB`)

---

## 5. Rebuild, Test & Re-Validate Commands

```bash
cd /Users/edge/deep-bass-core

# Rebuild VST3 + tests + benchmark (auto-copies & ad-hoc codesigns VST3)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel

# Run all Catch2 DSP invariant tests (zero audio-thread allocs, aliasing, DC, phase)
ctest --test-dir build --output-on-failure

# Re-render 6 -14 LUFS benchmark WAVs
./build/deepbass_bench --out ./bench_wavs/raw
for f in ./bench_wavs/raw/*.wav; do
  ffmpeg -y -loglevel error -i "$f" -af loudnorm=I=-14:TP=-1.0:LRA=11 "./bench_wavs/$(basename "$f")"
done

# Validate VST3 host stability
/Applications/pluginval.app/Contents/MacOS/pluginval \
  --strictness-level 8 \
  --validate ~/Library/Audio/Plug-Ins/VST3/DeepBassCore.vst3
```
