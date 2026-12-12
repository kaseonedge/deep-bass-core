#pragma once

#include "Oscillators.h"
#include "Parameters.h"

#include <juce_dsp/juce_dsp.h>

namespace deepbass {

// Cascaded stereo 24 dB/oct high-pass filter for Osc B (strictly bypassed when cutoff <= 20.5 Hz).
class StereoHp24Filter {
public:
    void prepare(double internalSampleRate);
    void reset();
    [[nodiscard]] StereoSample processSample(StereoSample in, float cutoffHz) noexcept;

private:
    juce::dsp::StateVariableTPTFilter<float> stage1_;
    juce::dsp::StateVariableTPTFilter<float> stage2_;
    double sampleRate_ = 96000.0;
};

// Dedicated stereo 12 dB/oct ZDF low-pass placed immediately before saturation.
class PreSatLp12Filter {
public:
    void prepare(double internalSampleRate);
    void reset();
    [[nodiscard]] StereoSample processSample(StereoSample in, float cutoffHz) noexcept;

private:
    juce::dsp::StateVariableTPTFilter<float> filter_;
    double sampleRate_ = 96000.0;
};

// Main Filter 1: TPT SVF (LP12/LP24/HP12/BP12/Notch) + Bass-Compensated ZDF 4-Pole Ladder (LP24).
class MainFilter {
public:
    void prepare(double internalSampleRate);
    void reset();
    [[nodiscard]] StereoSample processSample(
        StereoSample in,
        FilterType type,
        float cutoffHz,
        float resonance
    ) noexcept;

private:
    // Custom 4-pole ZDF Ladder per channel with explicit bass-loss feedback compensation:
    // u = input - k * (y4 - 0.5f * input)
    struct LadderChannel {
        float s[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        void reset() noexcept { s[0] = s[1] = s[2] = s[3] = 0.0f; }
        float process(float input, float g, float k) noexcept;
    };

    juce::dsp::StateVariableTPTFilter<float> svf1_;
    juce::dsp::StateVariableTPTFilter<float> svf2_;
    LadderChannel ladderL_;
    LadderChannel ladderR_;
    double sampleRate_ = 96000.0;
};

} // namespace deepbass
