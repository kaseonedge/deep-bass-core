#include "deepbass/Filters.h"

#include <algorithm>
#include <cmath>

namespace deepbass {

namespace {
constexpr float kPiF = 3.14159265358979323846f;
constexpr float kButterQ1 = 0.5411961f;
constexpr float kButterQ2 = 1.3065630f;

inline float clampCutoff(float hz, double sr) noexcept {
    const float maxHz = std::min(18000.0f, static_cast<float>(sr * 0.42));
    return std::clamp(hz, 20.0f, maxHz);
}
} // namespace

// ============================================================================
// StereoHp24Filter
// ============================================================================

void StereoHp24Filter::prepare(double internalSampleRate) {
    sampleRate_ = std::max(internalSampleRate, 16000.0);
    juce::dsp::ProcessSpec spec{sampleRate_, 512, 2};
    stage1_.prepare(spec);
    stage2_.prepare(spec);
    stage1_.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    stage2_.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    stage1_.setResonance(kButterQ1);
    stage2_.setResonance(kButterQ2);
    reset();
}

void StereoHp24Filter::reset() {
    stage1_.reset();
    stage2_.reset();
}

StereoSample StereoHp24Filter::processSample(StereoSample in, float cutoffHz) noexcept {
    if (cutoffHz <= 20.5f) {
        return in;
    }
    const float fc = clampCutoff(cutoffHz, sampleRate_);
    stage1_.setCutoffFrequency(fc);
    stage2_.setCutoffFrequency(fc);

    StereoSample out;
    out.left  = stage2_.processSample(0, stage1_.processSample(0, in.left));
    out.right = stage2_.processSample(1, stage1_.processSample(1, in.right));
    return out;
}

// ============================================================================
// PreSatLp12Filter
// ============================================================================

void PreSatLp12Filter::prepare(double internalSampleRate) {
    sampleRate_ = std::max(internalSampleRate, 16000.0);
    juce::dsp::ProcessSpec spec{sampleRate_, 512, 2};
    filter_.prepare(spec);
    filter_.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filter_.setResonance(0.70710678f);
    reset();
}

void PreSatLp12Filter::reset() {
    filter_.reset();
}

StereoSample PreSatLp12Filter::processSample(StereoSample in, float cutoffHz) noexcept {
    if (cutoffHz >= 17900.0f) {
        return in;
    }
    filter_.setCutoffFrequency(clampCutoff(cutoffHz, sampleRate_));
    return {
        filter_.processSample(0, in.left),
        filter_.processSample(1, in.right)
    };
}

// ============================================================================
// MainFilter
// ============================================================================

float MainFilter::LadderChannel::process(float input, float g, float k) noexcept {
    // 4-pole ZDF ladder closed-form linear solution with bass-loss feedback compensation:
    // u = input - k * (y4 - comp * input) = (1 + k * comp) * input - k * y4
    // where comp = 0.5 restores passband low-end gain as resonance k approaches 3.8.
    constexpr float comp = 0.5f;
    const float G  = g / (1.0f + g);
    const float G2 = G * G;
    const float G3 = G2 * G;
    const float G4 = G2 * G2;

    const float S = G3 * s[0] + G2 * s[1] + G * s[2] + s[3];
    const float u = ((1.0f + k * comp) * input - k * S) / (1.0f + k * G4);

    // Subtle soft saturation inside ladder input keeps self-oscillation musical and bounded
    float x = std::tanh(u);
    for (int i = 0; i < 4; ++i) {
        const float v = (x - s[i]) * G;
        const float y = v + s[i];
        s[i] = y + v;
        x = y;
    }
    return x;
}

void MainFilter::prepare(double internalSampleRate) {
    sampleRate_ = std::max(internalSampleRate, 16000.0);
    juce::dsp::ProcessSpec spec{sampleRate_, 512, 2};
    svf1_.prepare(spec);
    svf2_.prepare(spec);
    reset();
}

void MainFilter::reset() {
    svf1_.reset();
    svf2_.reset();
    ladderL_.reset();
    ladderR_.reset();
}

StereoSample MainFilter::processSample(
    StereoSample in,
    FilterType type,
    float cutoffHz,
    float resonance
) noexcept {
    const float fc  = clampCutoff(cutoffHz, sampleRate_);
    const float res = std::clamp(resonance, 0.0f, 0.90f);

    if (type == FilterType::LadderLp24) {
        const float g = std::tan(kPiF * fc / static_cast<float>(sampleRate_));
        const float k = res * 3.85f; // safely below 4.0 self-oscillation ceiling
        return {
            ladderL_.process(in.left, g, k),
            ladderR_.process(in.right, g, k)
        };
    }

    // Map resonance [0..0.90] to musical SVF Q [0.707 .. 10.0]
    const float q = 0.70710678f + res * res * 11.5f;

    switch (type) {
        case FilterType::SvfLp12:
            svf1_.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
            svf1_.setCutoffFrequency(fc);
            svf1_.setResonance(q);
            return {svf1_.processSample(0, in.left), svf1_.processSample(1, in.right)};

        case FilterType::SvfLp24:
            svf1_.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
            svf2_.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
            svf1_.setCutoffFrequency(fc);
            svf2_.setCutoffFrequency(fc);
            svf1_.setResonance(kButterQ1 + res * 2.5f);
            svf2_.setResonance(kButterQ2 + res * 5.0f);
            return {
                svf2_.processSample(0, svf1_.processSample(0, in.left)),
                svf2_.processSample(1, svf1_.processSample(1, in.right))
            };

        case FilterType::SvfHp12:
            svf1_.setType(juce::dsp::StateVariableTPTFilterType::highpass);
            svf1_.setCutoffFrequency(fc);
            svf1_.setResonance(q);
            return {svf1_.processSample(0, in.left), svf1_.processSample(1, in.right)};

        case FilterType::SvfBp12:
            svf1_.setType(juce::dsp::StateVariableTPTFilterType::bandpass);
            svf1_.setCutoffFrequency(fc);
            svf1_.setResonance(q);
            return {svf1_.processSample(0, in.left), svf1_.processSample(1, in.right)};

        case FilterType::SvfNotch: {
            // Notch = LP + HP = input - (BP / Q) on unity-gain TPT SVF bandpass
            svf1_.setType(juce::dsp::StateVariableTPTFilterType::bandpass);
            svf1_.setCutoffFrequency(fc);
            svf1_.setResonance(q);
            const float bpL = svf1_.processSample(0, in.left);
            const float bpR = svf1_.processSample(1, in.right);
            return {in.left - bpL, in.right - bpR};
        }

        case FilterType::LadderLp24:
        default:
            return in;
    }
}

} // namespace deepbass
