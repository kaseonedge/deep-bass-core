# Deep Bass Core (`DeepBassCore.vst3`)

Focused macOS (`arm64`) **C++20 / JUCE 8 VST3** deep-bass synthesizer built for Ableton Live, combining phase-locked mono sub-splitting, Bin-1-stripped mipmapped unison wavetables, audio-rate warps (`FM`, `PD`, `Hard Sync`), ZDF SVF/Notch & bass-compensated Ladder filtering, Erosion-style noise-delay modulation, and 2x-rate ADAA1 saturation.

Design specification: [docs/designs/deep-bass-core.md](docs/designs/deep-bass-core.md)

## Build & Verify (macOS `arm64`)

```bash
# 1. Configure & build Release (auto-copies & ad-hoc signs ~/Library/Audio/Plug-Ins/VST3/DeepBassCore.vst3)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel

# 2. Run Catch2 DSP invariant tests
ctest --test-dir build --output-on-failure

# 3. Render 6 industry-standard preset WAV benchmarks normalized to -14 LUFS
./build/deepbass_bench --out ./bench_wavs/raw
for f in ./bench_wavs/raw/*.wav; do
  ffmpeg -y -loglevel error -i "$f" -af loudnorm=I=-14:TP=-1.0:LRA=11 "./bench_wavs/$(basename "$f")"
done

# 4. Validate VST3 host stability with pluginval
/Applications/pluginval.app/Contents/MacOS/pluginval \
  --strictness-level 8 \
  --validate ~/Library/Audio/Plug-Ins/VST3/DeepBassCore.vst3
```

## Loading in Ableton Live
1. Open Ableton Live → **Settings → Plug-Ins → Rescan**.
2. Drag **Plug-Ins → VST3 → EdgeAudio → DeepBassCore** onto a MIDI track (e.g., **Shadows**).
3. Pick any of the 6 built-in presets (`LiquidDnBReese`, `MinimalDeepBass`, `DarkDubstepWub`, `DeepHouseFMPluck`, `DeepHouseResoSub`, `NeuroNotchReese`) and pair downstream with Ableton stock `Multiband Dynamics (OTT)`, `EQ Eight`, or `Hybrid Reverb`.
