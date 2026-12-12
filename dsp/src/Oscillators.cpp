#include "deepbass/Oscillators.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace deepbass {

namespace {

constexpr double kTwoPiD       = 6.283185307179586476925286766559;
constexpr double kGoldenRatio  = 0.618033988749894848204586834366;
constexpr float  kHalfPiF      = 1.57079632679489661923f;
constexpr float  kFifthRatio   = 1.4983070768766815f; // 2^(7/12)

inline float applyOctave(float freqHz, int octaveOffset) noexcept {
    return freqHz * std::ldexp(1.0f, octaveOffset);
}

inline double wrapPhase(double p) noexcept {
    p -= std::floor(p);
    return p;
}

} // namespace

// ============================================================================
// SubOsc
// ============================================================================

void SubOsc::prepare(double internalSampleRate) noexcept {
    invSampleRate_ = 1.0 / std::max(internalSampleRate, 16000.0);
    resetPhase();
}

void SubOsc::resetPhase() noexcept {
    phase_ = 0.0;
}

float SubOsc::processSample(float baseFreqHz, int octaveOffset) noexcept {
    const float freq = std::max(0.0f, applyOctave(baseFreqHz, octaveOffset));
    const float sample = static_cast<float>(std::sin(kTwoPiD * phase_));
    phase_ = wrapPhase(phase_ + static_cast<double>(freq) * invSampleRate_);
    return sample;
}

// ============================================================================
// BassOscA
// ============================================================================

void BassOscA::prepare(double internalSampleRate) noexcept {
    invSampleRate_ = 1.0 / std::max(internalSampleRate, 16000.0);
    resetPhase();
}

void BassOscA::resetPhase() noexcept {
    masterPhase_ = 0.0;
    slavePhase_  = 0.0;
}

float BassOscA::processSample(
    const WavetableBank& bank,
    Waveform wave,
    float baseFreqHz,
    int octaveOffset,
    WarpMode warpMode,
    float warpAmt,
    float oscBVoice0Sample
) noexcept {
    const float freq = std::max(0.0f, applyOctave(baseFreqHz, octaveOffset));
    const float amt  = std::clamp(warpAmt, 0.0f, 1.0f);
    const auto& table = bank.getTable(wave, false);

    float sample = 0.0f;
    const double baseInc = static_cast<double>(freq) * invSampleRate_;

    switch (warpMode) {
        case WarpMode::None: {
            sample = table.lookup(static_cast<float>(masterPhase_), freq);
            masterPhase_ = wrapPhase(masterPhase_ + baseInc);
            slavePhase_  = masterPhase_;
            break;
        }

        case WarpMode::FmFromB: {
            // Phase modulation up to +/- pi radians (0.5 cycles)
            const double modPhase = wrapPhase(masterPhase_ + static_cast<double>(amt * 0.5f * oscBVoice0Sample));
            sample = table.lookup(static_cast<float>(modPhase), freq);
            masterPhase_ = wrapPhase(masterPhase_ + baseInc);
            slavePhase_  = masterPhase_;
            break;
        }

        case WarpMode::PhaseDistortion: {
            // Piecewise-linear phase bend around knee k in [0.05, 0.5]
            const float p = static_cast<float>(masterPhase_);
            const float k = 0.5f - 0.45f * amt;
            float warpedPhase = 0.0f;
            if (p < k) {
                warpedPhase = (p / k) * 0.5f;
            } else {
                warpedPhase = 0.5f + ((p - k) / (1.0f - k)) * 0.5f;
            }
            sample = table.lookup(warpedPhase, freq);
            masterPhase_ = wrapPhase(masterPhase_ + baseInc);
            slavePhase_  = masterPhase_;
            break;
        }

        case WarpMode::HardSync: {
            const float syncRatio = 1.0f + 7.0f * amt;
            const float slaveFreq = freq * syncRatio;
            sample = table.lookup(static_cast<float>(slavePhase_), slaveFreq);

            const double nextMaster = masterPhase_ + baseInc;
            if (nextMaster >= 1.0) {
                masterPhase_ = nextMaster - std::floor(nextMaster);
                // Preserve fractional overshoot on slave phase to reduce sync jitter
                slavePhase_ = wrapPhase(masterPhase_ * static_cast<double>(syncRatio));
            } else {
                masterPhase_ = nextMaster;
                slavePhase_  = wrapPhase(slavePhase_ + static_cast<double>(slaveFreq) * invSampleRate_);
            }
            break;
        }
    }

    return sample;
}

// ============================================================================
// UnisonOscB
// ============================================================================

void UnisonOscB::prepare(double internalSampleRate) noexcept {
    invSampleRate_ = 1.0 / std::max(internalSampleRate, 16000.0);
    resetPhases();
}

void UnisonOscB::resetPhases() noexcept {
    phases_[0] = 0.0;
    for (int v = 1; v < kMaxVoices; ++v) {
        const double raw = static_cast<double>(v) * kGoldenRatio;
        phases_[static_cast<std::size_t>(v)] = raw - std::floor(raw);
    }
}

UnisonOscB::Output UnisonOscB::processSample(
    const WavetableBank& bank,
    Waveform wave,
    bool stripBin1,
    float baseFreqHz,
    int octaveOffset,
    bool fifthEnable,
    int numVoices,
    float detuneCents,
    float stereoWidth
) noexcept {
    const int voices = std::clamp(numVoices, 1, kMaxVoices);
    const float detune = std::clamp(detuneCents, 0.0f, 50.0f);
    const float width  = std::clamp(stereoWidth, 0.0f, 1.0f);

    float centerFreq = std::max(0.0f, applyOctave(baseFreqHz, octaveOffset));
    if (fifthEnable) {
        centerFreq *= kFifthRatio;
    }

    const auto& table = bank.getTable(wave, stripBin1);

    Output out{};
    if (voices == 1) {
        const float s = table.lookup(static_cast<float>(phases_[0]), centerFreq);
        phases_[0] = wrapPhase(phases_[0] + static_cast<double>(centerFreq) * invSampleRate_);
        out.voice0PreLevel = s;
        out.stereo.left    = s;
        out.stereo.right   = s;
        return out;
    }

    const float normGain = 1.0f / std::sqrt(static_cast<float>(voices));
    float sumL = 0.0f;
    float sumR = 0.0f;

    for (int v = 0; v < voices; ++v) {
        // Symmetric spread u in [-1.0, +1.0]
        const float u = (2.0f * static_cast<float>(v) / static_cast<float>(voices - 1)) - 1.0f;
        const float cents = u * detune;
        const float voiceFreq = centerFreq * std::pow(2.0f, cents / 1200.0f);

        auto& ph = phases_[static_cast<std::size_t>(v)];
        const float s = table.lookup(static_cast<float>(ph), voiceFreq);
        ph = wrapPhase(ph + static_cast<double>(voiceFreq) * invSampleRate_);

        if (v == 0) {
            out.voice0PreLevel = s;
        }

        // Constant-power pan spread scaled by width
        const float pan   = 0.5f + 0.5f * (u * width);
        const float gainL = std::cos(pan * kHalfPiF);
        const float gainR = std::sin(pan * kHalfPiF);

        sumL += s * gainL;
        sumR += s * gainR;
    }

    // Constant-power pan sums sqrt(2) on center; normalize so mono stays unit-scaled
    constexpr float kPanComp = 1.4142135623730951f;
    out.stereo.left  = sumL * normGain * kPanComp;
    out.stereo.right = sumR * normGain * kPanComp;
    return out;
}

} // namespace deepbass
