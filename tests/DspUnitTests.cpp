#include "deepbass/DeepBassEngine.h"
#include "deepbass/ErosionAndSaturator.h"
#include "deepbass/FactoryPresets.h"
#include "deepbass/Filters.h"
#include "deepbass/Modulation.h"
#include "deepbass/Oscillators.h"
#include "deepbass/WavetableBank.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <new>
#include <vector>

// Global scoped allocation counter for verifying zero audio-thread heap allocations
namespace {
std::atomic<bool> gCountAllocs{false};
std::atomic<int>  gAllocCount{0};
} // namespace

void* operator new(std::size_t size) {
    if (gCountAllocs.load(std::memory_order_relaxed)) {
        gAllocCount.fetch_add(1, std::memory_order_relaxed);
    }
    if (void* p = std::malloc(size)) {
        return p;
    }
    throw std::bad_alloc();
}

void operator delete(void* p) noexcept {
    std::free(p);
}

void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}

namespace {

constexpr double kHostSampleRate     = 48000.0;
constexpr double kInternalSampleRate = 96000.0; // Fixed 2x of 48 kHz
constexpr float  kTwoPiF             = 6.28318530717958647692f;

std::vector<float> computeMagnitudeSpectrumDb(const std::vector<float>& signal, int fftOrder) {
    const int n = 1 << fftOrder;
    juce::dsp::FFT fft(fftOrder);
    std::vector<float> buf(static_cast<std::size_t>(n * 2), 0.0f);

    for (int i = 0; i < n; ++i) {
        const float w = 0.5f * (1.0f - std::cos(kTwoPiF * static_cast<float>(i) / static_cast<float>(n - 1)));
        buf[static_cast<std::size_t>(i)] = signal[static_cast<std::size_t>(i)] * w;
    }

    fft.performFrequencyOnlyForwardTransform(buf.data());

    const int numBins = n / 2;
    float maxMag = 1e-12f;
    for (int b = 1; b < numBins; ++b) {
        maxMag = std::max(maxMag, buf[static_cast<std::size_t>(b)]);
    }

    std::vector<float> db(static_cast<std::size_t>(numBins), -160.0f);
    for (int b = 0; b < numBins; ++b) {
        const float mag = std::max(buf[static_cast<std::size_t>(b)], 1e-12f);
        db[static_cast<std::size_t>(b)] = 20.0f * std::log10(mag / maxMag);
    }
    return db;
}

} // namespace

TEST_CASE("WavetableBank Bin-1 strip attenuates fundamental by > 60 dB on Osc B", "[phase1][wavetable]") {
    deepbass::WavetableBank bank;
    bank.prepare(kInternalSampleRate);

    deepbass::UnisonOscB oscB;
    oscB.prepare(kInternalSampleRate);

    constexpr int kFftOrder = 14;
    constexpr int kNumSamples = 1 << kFftOrder;
    constexpr float kFreqHz = 41.2034f; // E1

    std::vector<float> signal(static_cast<std::size_t>(kNumSamples), 0.0f);
    for (int i = 0; i < kNumSamples; ++i) {
        const auto out = oscB.processSample(
            bank, deepbass::Waveform::Bins2to12Reese, true, kFreqHz, 0, false, 1, 0.0f, 0.0f
        );
        signal[static_cast<std::size_t>(i)] = out.stereo.left;
    }

    const auto specDb = computeMagnitudeSpectrumDb(signal, kFftOrder);
    const double binHz = kInternalSampleRate / static_cast<double>(kNumSamples);

    const int bin1 = static_cast<int>(std::llround(kFreqHz / binHz));
    const int bin2 = static_cast<int>(std::llround((2.0 * kFreqHz) / binHz));

    const float h2Db = std::max({specDb[static_cast<std::size_t>(bin2 - 1)],
                                 specDb[static_cast<std::size_t>(bin2)],
                                 specDb[static_cast<std::size_t>(bin2 + 1)]});
    const float h1Db = std::max({specDb[static_cast<std::size_t>(bin1 - 1)],
                                 specDb[static_cast<std::size_t>(bin1)],
                                 specDb[static_cast<std::size_t>(bin1 + 1)]});

    REQUIRE((h2Db - h1Db) > 60.0f);
}

TEST_CASE("Static mipmapped Saw at 1 kHz has non-harmonic aliasing floor < -80 dB", "[phase1][aliasing]") {
    deepbass::WavetableBank bank;
    bank.prepare(kInternalSampleRate);

    deepbass::BassOscA oscA;
    oscA.prepare(kInternalSampleRate);

    constexpr int kFftOrder = 13;
    constexpr int kNumSamples = 1 << kFftOrder;
    const double binHz = kInternalSampleRate / static_cast<double>(kNumSamples);
    const int fundBin  = static_cast<int>(std::llround(1000.0 / binHz));
    const float freqHz = static_cast<float>(fundBin * binHz);

    std::vector<float> signal(static_cast<std::size_t>(kNumSamples), 0.0f);
    for (int i = 0; i < kNumSamples; ++i) {
        signal[static_cast<std::size_t>(i)] = oscA.processSample(
            bank, deepbass::Waveform::Saw, freqHz, 0, deepbass::WarpMode::None, 0.0f, 0.0f
        );
    }

    const auto specDb = computeMagnitudeSpectrumDb(signal, kFftOrder);
    float maxNonHarmonicDb = -160.0f;
    const int numBins = kNumSamples / 2;
    for (int b = 4; b < numBins - 4; ++b) {
        const int rem = b % fundBin;
        const bool nearHarmonic = (rem <= 3) || ((fundBin - rem) <= 3);
        if (!nearHarmonic) {
            maxNonHarmonicDb = std::max(maxNonHarmonicDb, specDb[static_cast<std::size_t>(b)]);
        }
    }

    REQUIRE(maxNonHarmonicDb < -80.0f);
}

TEST_CASE("ADAA1 Saturator at 2x handles extreme drive, identical samples, DC offset < -60 dBFS, and aliasing < -65 dB", "[phase2][adaa]") {
    deepbass::AdaaSaturator sat;
    sat.prepare(kInternalSampleRate);

    // 1. Midpoint continuity & overflow-safe extreme drive (|x| > 100)
    for (int i = 0; i < 64; ++i) {
        const auto s = sat.processSample({10.0f, -10.0f}, deepbass::SatMode::Tube, 24.0f);
        REQUIRE(std::isfinite(s.left));
        REQUIRE(std::isfinite(s.right));
    }

    // 2. DC offset under asymmetric Tube saturation (+18 dB drive on 55 Hz sine over 2 s)
    sat.reset();
    const int totalSamples = static_cast<int>(kInternalSampleRate * 2.0);
    double sum = 0.0;
    int measureCount = 0;
    for (int i = 0; i < totalSamples; ++i) {
        const float x = std::sin(kTwoPiF * 55.0f * static_cast<float>(i) / static_cast<float>(kInternalSampleRate));
        const auto y = sat.processSample({x, x}, deepbass::SatMode::Tube, 18.0f);
        if (i >= totalSamples / 2) { // after 1s DC blocker settle
            sum += static_cast<double>(y.left);
            ++measureCount;
        }
    }
    const double meanAbs = std::abs(sum / static_cast<double>(measureCount));
    const double dcDb = 20.0 * std::log10(std::max(meanAbs, 1e-12));
    REQUIRE(dcDb < -60.0);

    // 3. ADAA1 Tanh +6 dB drive on 1 kHz sine has non-harmonic aliasing < -65 dB below 10 kHz
    sat.reset();
    constexpr int kFftOrder = 13;
    constexpr int kN = 1 << kFftOrder;
    const double binHz = kInternalSampleRate / static_cast<double>(kN);
    const int fundBin  = static_cast<int>(std::llround(1000.0 / binHz));
    const float freqHz = static_cast<float>(fundBin * binHz);

    std::vector<float> sig(static_cast<std::size_t>(kN), 0.0f);
    // Warm up DC blocker for 4096 samples
    for (int i = 0; i < 4096; ++i) {
        const float x = std::sin(kTwoPiF * freqHz * static_cast<float>(i) / static_cast<float>(kInternalSampleRate));
        (void)sat.processSample({x, x}, deepbass::SatMode::Tanh, 6.0f);
    }
    for (int i = 0; i < kN; ++i) {
        const float x = std::sin(kTwoPiF * freqHz * static_cast<float>(i + 4096) / static_cast<float>(kInternalSampleRate));
        sig[static_cast<std::size_t>(i)] = sat.processSample({x, x}, deepbass::SatMode::Tanh, 6.0f).left;
    }

    const auto specDb = computeMagnitudeSpectrumDb(sig, kFftOrder);
    const int maxBin10k = static_cast<int>(std::floor(10000.0 / binHz));
    float maxNonHarmonicDb = -160.0f;
    for (int b = 4; b < maxBin10k; ++b) {
        const int rem = b % fundBin;
        const bool nearHarmonic = (rem <= 3) || ((fundBin - rem) <= 3);
        if (!nearHarmonic) {
            maxNonHarmonicDb = std::max(maxNonHarmonicDb, specDb[static_cast<std::size_t>(b)]);
        }
    }
    REQUIRE(maxNonHarmonicDb < -65.0f);
}

TEST_CASE("ZDF Ladder LP24 retains 55 Hz bass weight at 0.75 resonance", "[phase2][filters]") {
    deepbass::MainFilter filter;
    filter.prepare(kInternalSampleRate);

    auto measureRms = [&](float res) {
        filter.reset();
        double sqSum = 0.0;
        const int n = 8192;
        for (int i = 0; i < n; ++i) {
            const float x = 0.35f * std::sin(kTwoPiF * 55.0f * static_cast<float>(i) / static_cast<float>(kInternalSampleRate));
            const auto y = filter.processSample({x, x}, deepbass::FilterType::LadderLp24, 180.0f, res);
            if (i >= n / 2) {
                sqSum += static_cast<double>(y.left) * static_cast<double>(y.left);
            }
        }
        return std::sqrt(sqSum / static_cast<double>(n / 2));
    };

    const double rms0  = measureRms(0.0f);
    const double rms75 = measureRms(0.75f);
    const double diffDb = 20.0 * std::log10(std::max(rms75, 1e-9) / std::max(rms0, 1e-9));
    // Must stay within 3 dB (does not thin out low end at high resonance)
    REQUIRE(diffDb > -3.0);
}

TEST_CASE("MonoVoiceController last-note-priority and legato no-retrigger", "[phase2][voice]") {
    deepbass::MonoVoiceController vc;
    vc.prepare(kInternalSampleRate);

    REQUIRE(vc.noteOn(36, 1.0f, deepbass::GlideMode::Legato) == true);   // fresh attack
    REQUIRE(vc.noteOn(48, 1.0f, deepbass::GlideMode::Legato) == false);  // legato overlap: no retrigger
    REQUIRE(vc.noteOff(48) == false);                                    // returns to 36
    REQUIRE(vc.isGateOpen() == true);
    REQUIRE(vc.noteOff(36) == true);                                     // releases voice
    REQUIRE(vc.isGateOpen() == false);
}

TEST_CASE("DeepBassEngine zero audio-thread allocations, clean sub phase correlation > 0.95, and all 6 presets finite", "[phase2][engine]") {
    deepbass::DeepBassEngine engine;
    engine.prepare(kHostSampleRate, 128);
    engine.setTempoBpm(174.0);

    const auto presets = deepbass::makeFactoryPresets();

    // 1. Zero audio-thread allocations across 100 blocks with 16-voice NeuroNotchReese
    std::vector<float> bufL(128, 0.0f);
    std::vector<float> bufR(128, 0.0f);

    engine.handleNoteOn(36, 1.0f, presets[5].params);
    gAllocCount.store(0, std::memory_order_relaxed);
    gCountAllocs.store(true, std::memory_order_relaxed);
    for (int blk = 0; blk < 100; ++blk) {
        engine.process(bufL.data(), bufR.data(), 128, presets[5].params);
    }
    gCountAllocs.store(false, std::memory_order_relaxed);
    REQUIRE(gAllocCount.load(std::memory_order_relaxed) == 0);

    // 2. Clean Sub Bypass sub-100 Hz L/R phase correlation > +0.95
    engine.reset();
    const auto& reese = presets[0].params; // LiquidDnBReese (Clean Sub Bypass + 7v stereo unison)
    engine.handleNoteOn(36, 1.0f, reese);

    juce::dsp::StateVariableTPTFilter<float> lp100;
    lp100.prepare({kHostSampleRate, 128, 2});
    lp100.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    lp100.setCutoffFrequency(100.0f);
    lp100.setResonance(0.7071f);

    double dot = 0.0, normL = 0.0, normR = 0.0;
    for (int blk = 0; blk < 100; ++blk) {
        engine.process(bufL.data(), bufR.data(), 128, reese);
        for (int i = 0; i < 128; ++i) {
            const float l = lp100.processSample(0, bufL[static_cast<std::size_t>(i)]);
            const float r = lp100.processSample(1, bufR[static_cast<std::size_t>(i)]);
            if (blk >= 20) {
                dot   += static_cast<double>(l) * static_cast<double>(r);
                normL += static_cast<double>(l) * static_cast<double>(l);
                normR += static_cast<double>(r) * static_cast<double>(r);
            }
        }
    }
    const double corr = dot / std::sqrt(std::max(normL * normR, 1e-18));
    REQUIRE(corr > 0.95);

    // 3. Latency reported is positive and bounded (< 1.0 ms = 48 samples at 48 kHz)
    const int lat = engine.getLatencySamples();
    REQUIRE(lat > 0);
    REQUIRE(lat <= 48);

    // 4. All 6 factory presets run cleanly without NaN/Inf and stay within safety limiter ceiling
    for (const auto& p : presets) {
        engine.reset();
        engine.handleNoteOn(38, 0.95f, p.params);
        float maxPeak = 0.0f;
        for (int blk = 0; blk < 60; ++blk) {
            engine.process(bufL.data(), bufR.data(), 128, p.params);
            for (int i = 0; i < 128; ++i) {
                REQUIRE(std::isfinite(bufL[static_cast<std::size_t>(i)]));
                REQUIRE(std::isfinite(bufR[static_cast<std::size_t>(i)]));
                maxPeak = std::max(maxPeak, std::max(std::abs(bufL[static_cast<std::size_t>(i)]),
                                                     std::abs(bufR[static_cast<std::size_t>(i)])));
            }
        }
        REQUIRE(maxPeak > 0.05f);
        REQUIRE(maxPeak <= 1.01f);
    }
}
