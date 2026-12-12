#pragma once

#include "Parameters.h"
#include "WavetableBank.h"

#include <array>

namespace deepbass {

struct StereoSample {
    float left  = 0.0f;
    float right = 0.0f;
};

// Phase-locked mono sine sub oscillator (phase = 0 on fresh note-on, rand = 0).
class SubOsc {
public:
    void prepare(double internalSampleRate) noexcept;
    void resetPhase() noexcept;

    [[nodiscard]] float processSample(float baseFreqHz, int octaveOffset) noexcept;

private:
    double invSampleRate_ = 1.0 / 96000.0;
    double phase_         = 0.0;
};

// Osc A: mipmapped wavetable oscillator with None, FM (From B), PD, and Hard Sync warps at 2x rate.
class BassOscA {
public:
    void prepare(double internalSampleRate) noexcept;
    void resetPhase() noexcept;

    [[nodiscard]] float processSample(
        const WavetableBank& bank,
        Waveform wave,
        float baseFreqHz,
        int octaveOffset,
        WarpMode warpMode,
        float warpAmt,
        float oscBVoice0Sample
    ) noexcept;

private:
    double invSampleRate_ = 1.0 / 96000.0;
    double masterPhase_   = 0.0;
    double slavePhase_    = 0.0;
};

// Osc B: 1..16-voice stereo unison mipmapped wavetable oscillator with Bin-1 strip,
// golden-ratio initial phase spread, constant-power pan, 1/sqrt(N) gain, +7 st fifth,
// and pre-level voice-0 modulator tap.
class UnisonOscB {
public:
    static constexpr int kMaxVoices = 16;

    struct Output {
        StereoSample stereo{};
        float voice0PreLevel = 0.0f;
    };

    void prepare(double internalSampleRate) noexcept;
    void resetPhases() noexcept;

    [[nodiscard]] Output processSample(
        const WavetableBank& bank,
        Waveform wave,
        bool stripBin1,
        float baseFreqHz,
        int octaveOffset,
        bool fifthEnable,
        int numVoices,
        float detuneCents,
        float stereoWidth
    ) noexcept;

private:
    double invSampleRate_ = 1.0 / 96000.0;
    std::array<double, kMaxVoices> phases_{};
};

} // namespace deepbass
