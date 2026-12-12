#include "deepbass/WavetableBank.h"

#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace deepbass {

namespace {

float harmonicAmplitude(Waveform wave, int k, bool stripBin1) noexcept {
    if (k < 1) {
        return 0.0f;
    }
    if (stripBin1 && k == 1) {
        return 0.0f;
    }

    switch (wave) {
        case Waveform::Sine:
            return (k == 1) ? 1.0f : 0.0f;

        case Waveform::Saw:
            return 1.0f / static_cast<float>(k);

        case Waveform::Square:
            return (k % 2 == 1) ? (1.0f / static_cast<float>(k)) : 0.0f;

        case Waveform::AnalogBdSin:
            switch (k) {
                case 1: return 1.00f;
                case 2: return 0.18f;
                case 3: return 0.08f;
                case 4: return 0.03f;
                default: return 0.0f;
            }

        case Waveform::Bins2to6Minimal:
            switch (k) {
                case 1: return 1.00f; // zeroed above when stripBin1 == true
                case 2: return 0.85f;
                case 3: return 0.70f;
                case 4: return 0.55f;
                case 5: return 0.40f;
                case 6: return 0.25f;
                default: return 0.0f;
            }

        case Waveform::Bins2to12Reese:
            if (k == 1) {
                return 1.0f; // zeroed above when stripBin1 == true
            }
            if (k >= 2 && k <= 12) {
                return 1.0f / std::pow(static_cast<float>(k - 1), 0.85f);
            }
            return 0.0f;

        case Waveform::Count:
        default:
            return 0.0f;
    }
}

} // namespace

float MipmapTable::lookup(float phase, float freqHz) const noexcept {
    // Select lowest octave band whose max frequency >= freqHz
    int bandIdx = kNumBands - 1;
    for (int b = 0; b < kNumBands; ++b) {
        if (freqHz <= bandMaxFreqHz[static_cast<std::size_t>(b)]) {
            bandIdx = b;
            break;
        }
    }

    // Wrap phase into [0, 1)
    phase -= std::floor(phase);
    const float pos = phase * static_cast<float>(kTableSize);
    const int idx0  = static_cast<int>(pos);
    const float f   = pos - static_cast<float>(idx0);

    const auto& data = bands[static_cast<std::size_t>(bandIdx)];

    // 4-point cubic Hermite interpolation (wraparound guard samples at end, idx0-1 wraps to kTableSize-1)
    const int idxPrev = (idx0 == 0) ? (kTableSize - 1) : (idx0 - 1);
    const float y0 = data[static_cast<std::size_t>(idxPrev)];
    const float y1 = data[static_cast<std::size_t>(idx0)];
    const float y2 = data[static_cast<std::size_t>(idx0 + 1)];
    const float y3 = data[static_cast<std::size_t>(idx0 + 2)];

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * f + c2) * f + c1) * f + c0;
}

void WavetableBank::prepare(double internalSampleRate) {
    internalSampleRate_ = std::max(internalSampleRate, 16000.0);

    for (int w = 0; w < kNumWaves; ++w) {
        const auto wave = static_cast<Waveform>(w);
        buildTable(tables_[static_cast<std::size_t>(w)][0], wave, false);
        buildTable(tables_[static_cast<std::size_t>(w)][1], wave, true);
    }
}

const MipmapTable& WavetableBank::getTable(Waveform wave, bool stripBin1) const noexcept {
    const int w = std::clamp(static_cast<int>(wave), 0, kNumWaves - 1);
    return tables_[static_cast<std::size_t>(w)][stripBin1 ? 1 : 0];
}

void WavetableBank::buildTable(MipmapTable& dest, Waveform wave, bool stripBin1) const {
    juce::dsp::FFT fft(MipmapTable::kTableOrder);
    std::vector<float> fftBuffer(static_cast<std::size_t>(MipmapTable::kTableSize * 2), 0.0f);

    const float nyquistGuard = 0.45f * static_cast<float>(internalSampleRate_);

    for (int b = 0; b < MipmapTable::kNumBands; ++b) {
        const float maxFreq = 40.0f * static_cast<float>(1 << b);
        dest.bandMaxFreqHz[static_cast<std::size_t>(b)] = maxFreq;

        std::fill(fftBuffer.begin(), fftBuffer.end(), 0.0f);

        const int maxHarmonic = std::min(
            MipmapTable::kTableSize / 2 - 1,
            static_cast<int>(std::floor(nyquistGuard / maxFreq))
        );

        // Populate complex spectrum for real sine-series synthesis:
        // sin(2*pi*k*n/N) corresponds to imaginary bin -j * A[k] at k and +j * A[k] at N-k.
        for (int k = 1; k <= maxHarmonic; ++k) {
            const float amp = harmonicAmplitude(wave, k, stripBin1);
            if (amp == 0.0f) {
                continue;
            }
            const auto posIdx = static_cast<std::size_t>(k * 2);
            const auto negIdx = static_cast<std::size_t>((MipmapTable::kTableSize - k) * 2);
            fftBuffer[posIdx + 1] = -amp;
            fftBuffer[negIdx + 1] = +amp;
        }

        fft.performRealOnlyInverseTransform(fftBuffer.data());

        // Peak-normalize non-silent tables to 1.0
        float peak = 0.0f;
        for (int i = 0; i < MipmapTable::kTableSize; ++i) {
            peak = std::max(peak, std::abs(fftBuffer[static_cast<std::size_t>(i)]));
        }

        const float scale = (peak > 1e-7f) ? (1.0f / peak) : 0.0f;
        auto& band = dest.bands[static_cast<std::size_t>(b)];
        for (int i = 0; i < MipmapTable::kTableSize; ++i) {
            band[static_cast<std::size_t>(i)] = fftBuffer[static_cast<std::size_t>(i)] * scale;
        }

        // Populate 3 wraparound guard samples for branchless cubic Hermite lookup
        for (int g = 0; g < MipmapTable::kGuardSamples; ++g) {
            band[static_cast<std::size_t>(MipmapTable::kTableSize + g)] =
                band[static_cast<std::size_t>(g)];
        }
    }
}

} // namespace deepbass
