#pragma once

#include "ErosionAndSaturator.h"
#include "Filters.h"
#include "Modulation.h"
#include "Oscillators.h"
#include "Parameters.h"
#include "WavetableBank.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <memory>

namespace deepbass {

class DeepBassEngine {
public:
    static constexpr int kMaxChunkSamples = 512;

    DeepBassEngine() = default;

    void prepare(double hostSampleRate, int maxBlockSize);
    void reset();

    void handleNoteOn(int midiNote, float velocity, const ParameterSnapshot& params) noexcept;
    void handleNoteOff(int midiNote) noexcept;
    void handleSustainPedal(bool down) noexcept;
    void handleAllNotesOff() noexcept;
    void handlePitchBend(float normalizedMinus1To1) noexcept;

    void setTempoBpm(double bpm) noexcept;
    void syncFreeLfosToPpq(double ppqPosition, const ParameterSnapshot& params) noexcept;

    // Exact constant latency of the single 2x->1x linear-phase FIR downsampler (in host samples).
    [[nodiscard]] int getLatencySamples() const noexcept;

    // Real-time safe: zero allocations, zero locks, handles arbitrary numSamples via chunking.
    void process(float* left, float* right, int numSamples, const ParameterSnapshot& params) noexcept;

private:
    void processChunk(float* left, float* right, int numSamples, const ParameterSnapshot& params) noexcept;
    float processSafetyLimiter(float peakAbs) noexcept;

    double hostSampleRate_     = 48000.0;
    double internalSampleRate_ = 96000.0;
    double tempoBpm_           = 120.0;

    WavetableBank       wavetableBank_;
    SubOsc              subOsc_;
    BassOscA            oscA_;
    UnisonOscB          oscB_;
    StereoHp24Filter    oscBHp_;
    MainFilter          mainFilter_;
    ErosionDelay        erosion_;
    PreSatLp12Filter    presatLp_;
    AdaaSaturator       saturator_;
    MonoVoiceController voice_;
    AdsrEnvelope        ampEnv_;
    AdsrEnvelope        modEnv_;
    CurvedLfo           lfo1_;
    CurvedLfo           lfo2_;

    // Single 2x linear-phase FIR oversampler used exclusively for 2x -> 1x downsampling
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler_;
    juce::AudioBuffer<float> chunkBuffer_;

    // Half-sample (2x) ADAA1 delay match for Clean Sub Bypass
    float subPrev2x_ = 0.0f;

    // 5 ms crossfade for sub_route_mode (0.0 = Clean Sub Bypass, 1.0 = Joint Sub+Mid Glue)
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> routeMix_;

    // Smoothed continuous parameters (10 ms ramp at 2x internal rate)
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         subLevelSm_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         oscALevelSm_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         oscBLevelSm_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         warpAmtSm_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> filterCutoffSm_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         filterResSm_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         erosionAmtSm_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> presatCutoffSm_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         satDriveDbSm_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         outGainLinSm_;

    // Zero-latency peak-envelope safety limiter at -0.3 dBFS
    float limEnv_     = 0.0f;
    float limAttack_  = 0.0f;
    float limRelease_ = 0.0f;
};

} // namespace deepbass
