#include "deepbass/ErosionAndSaturator.h"

#include <algorithm>
#include <cmath>

namespace deepbass {

namespace {
constexpr float kTwoPiF     = 6.28318530717958647692f;
constexpr float kLn2F       = 0.69314718055994530942f;
constexpr float kTubeBias   = 0.25f;
constexpr float kTubeOffset = 0.24491866240370913f; // tanh(0.25)

inline float tanhF1OverflowSafe(float x) noexcept {
    // ln(cosh(x)) = |x| + log1p(exp(-2|x|)) - ln(2) — never overflows IEEE-754 float
    const float ax = std::abs(x);
    return ax + std::log1p(std::exp(-2.0f * ax)) - kLn2F;
}
} // namespace

// ============================================================================
// ErosionDelay
// ============================================================================

void ErosionDelay::prepare(double internalSampleRate) {
    sampleRate_ = std::max(internalSampleRate, 16000.0);
    const int maxDelaySamples = static_cast<int>(std::ceil(0.006 * sampleRate_)) + 16;

    delayL_.setMaximumDelayInSamples(maxDelaySamples);
    delayR_.setMaximumDelayInSamples(maxDelaySamples);

    juce::dsp::ProcessSpec monoSpec{sampleRate_, 512, 1};
    delayL_.prepare(monoSpec);
    delayR_.prepare(monoSpec);

    juce::dsp::ProcessSpec stereoSpec{sampleRate_, 512, 2};
    noiseBp_.prepare(stereoSpec);
    noiseBp_.setType(juce::dsp::StateVariableTPTFilterType::bandpass);
    reset();
}

void ErosionDelay::reset() {
    delayL_.reset();
    delayR_.reset();
    noiseBp_.reset();
    seedL_ = 0x12345678u;
    seedR_ = 0x9E3779B9u;
}

float ErosionDelay::nextNoise(uint32_t& state) noexcept {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    // Map uint32 to [-1.0, +1.0]
    return static_cast<float>(static_cast<int32_t>(state)) * 4.6566128730773926e-10f;
}

StereoSample ErosionDelay::processSample(
    StereoSample in,
    float amount,
    float freqHz,
    float widthQ,
    bool wideStereo
) noexcept {
    const float amt = std::clamp(amount, 0.0f, 1.0f);
    if (amt <= 0.001f) {
        return in; // Strict zero-latency bypass when Erosion is off
    }

    const float fc = std::clamp(freqHz, 200.0f, std::min(12000.0f, static_cast<float>(sampleRate_ * 0.42)));
    const float q  = std::clamp(widthQ, 0.5f, 8.0f);
    noiseBp_.setCutoffFrequency(fc);
    noiseBp_.setResonance(q);

    const float rawL = nextNoise(seedL_);
    const float rawR = wideStereo ? nextNoise(seedR_) : rawL;

    const float modL = std::clamp(noiseBp_.processSample(0, rawL), -1.0f, 1.0f);
    const float modR = wideStereo ? std::clamp(noiseBp_.processSample(1, rawR), -1.0f, 1.0f) : modL;

    // Modulate fractional delay around 1.0 ms center (+/- 0.9 ms * amt)
    const float centerSamples = 0.001f * static_cast<float>(sampleRate_);
    const float devSamples    = 0.0009f * static_cast<float>(sampleRate_) * amt;

    const float dL = std::max(1.0f, centerSamples + modL * devSamples);
    const float dR = std::max(1.0f, centerSamples + modR * devSamples);

    delayL_.pushSample(0, in.left);
    delayR_.pushSample(0, in.right);

    return {
        delayL_.popSample(0, dL),
        delayR_.popSample(0, dR)
    };
}

// ============================================================================
// AdaaSaturator
// ============================================================================

void AdaaSaturator::prepare(double internalSampleRate) {
    const double sr = std::max(internalSampleRate, 16000.0);
    // 10 Hz 1-pole DC blocker coefficient R = exp(-2*pi*10 / sr)
    dcR_ = static_cast<float>(std::exp(-static_cast<double>(kTwoPiF) * 10.0 / sr));
    reset();
}

void AdaaSaturator::reset() noexcept {
    chL_.reset();
    chR_.reset();
}

float AdaaSaturator::evalF(float x, SatMode mode) noexcept {
    if (mode == SatMode::Tube) {
        return std::tanh(x + kTubeBias) - kTubeOffset;
    }
    return std::tanh(x);
}

float AdaaSaturator::evalF1(float x, SatMode mode) noexcept {
    if (mode == SatMode::Tube) {
        return tanhF1OverflowSafe(x + kTubeBias) - x * kTubeOffset;
    }
    return tanhF1OverflowSafe(x);
}

float AdaaSaturator::processChannel(
    ChannelState& st,
    float in,
    SatMode mode,
    float driveLin,
    float makeup
) noexcept {
    const float x  = in * driveLin;
    const float F1 = evalF1(x, mode);
    const float dx = x - st.xPrev;

    float y = 0.0f;
    if (std::abs(dx) < 1e-5f) {
        // Midpoint singularity fallback avoids floating-point cancellation
        y = evalF(0.5f * (x + st.xPrev), mode);
    } else {
        y = (F1 - st.F1Prev) / dx;
    }

    st.xPrev  = x;
    st.F1Prev = F1;

    // 10 Hz 1-pole DC blocker
    const float dcOut = y - st.dcX1 + dcR_ * st.dcY1;
    st.dcX1 = y;
    st.dcY1 = dcOut;

    return dcOut * makeup;
}

StereoSample AdaaSaturator::processSample(StereoSample in, SatMode mode, float driveDb) noexcept {
    const float dDb      = std::clamp(driveDb, 0.0f, 24.0f);
    const float driveLin = std::pow(10.0f, dDb / 20.0f);
    // Gentle inverse makeup keeps high-drive patches controlled around nominal level
    const float makeup   = 1.0f / std::pow(driveLin, 0.35f);

    return {
        processChannel(chL_, in.left, mode, driveLin, makeup),
        processChannel(chR_, in.right, mode, driveLin, makeup)
    };
}

} // namespace deepbass
