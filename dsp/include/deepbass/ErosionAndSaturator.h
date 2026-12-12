#pragma once

#include "Oscillators.h"
#include "Parameters.h"

#include <juce_dsp/juce_dsp.h>

#include <cstdint>

namespace deepbass {

// Erosion-style band-limited noise modulating a Lagrange-interpolated fractional delay line.
// Strictly zero-latency bypassed when amount <= 0.001f.
class ErosionDelay {
public:
    void prepare(double internalSampleRate);
    void reset();

    [[nodiscard]] StereoSample processSample(
        StereoSample in,
        float amount,
        float freqHz,
        float widthQ,
        bool wideStereo
    ) noexcept;

private:
    float nextNoise(uint32_t& state) noexcept;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayL_{2048};
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayR_{2048};
    juce::dsp::StateVariableTPTFilter<float> noiseBp_;
    double sampleRate_  = 96000.0;
    uint32_t seedL_     = 0x12345678u;
    uint32_t seedR_     = 0x9E3779B9u;
};

// First-order Antiderivative Anti-Aliasing (ADAA1) saturator running at fixed 2x internal rate
// with overflow-safe F1(x), < 1e-5f midpoint singularity fallback, and 10 Hz 1-pole DC blocker.
class AdaaSaturator {
public:
    void prepare(double internalSampleRate);
    void reset() noexcept;

    [[nodiscard]] StereoSample processSample(
        StereoSample in,
        SatMode mode,
        float driveDb
    ) noexcept;

private:
    struct ChannelState {
        float xPrev  = 0.0f;
        float F1Prev = 0.0f;
        float dcX1   = 0.0f;
        float dcY1   = 0.0f;
        void reset() noexcept { xPrev = F1Prev = dcX1 = dcY1 = 0.0f; }
    };

    static float evalF(float x, SatMode mode) noexcept;
    static float evalF1(float x, SatMode mode) noexcept;
    float processChannel(ChannelState& st, float in, SatMode mode, float driveLin, float makeup) noexcept;

    ChannelState chL_{};
    ChannelState chR_{};
    float dcR_ = 0.99935f;
};

} // namespace deepbass
