#pragma once

#include "Parameters.h"

#include <array>
#include <cstddef>

namespace deepbass {

struct MipmapTable {
    static constexpr int kTableOrder  = 11; // 2^11 = 2048
    static constexpr int kTableSize   = 1 << kTableOrder;
    static constexpr int kGuardSamples = 3; // extra samples for branchless 4-point cubic Hermite
    static constexpr int kNumBands    = 10; // octave bands starting at 20 Hz

    // band[b] stores [s0, s1, ..., s2047, s0, s1, s2]
    std::array<std::array<float, kTableSize + kGuardSamples>, kNumBands> bands{};
    std::array<float, kNumBands> bandMaxFreqHz{};

    // Branchless 4-point cubic Hermite lookup; phase in [0, 1).
    [[nodiscard]] float lookup(float phase, float freqHz) const noexcept;
};

class WavetableBank {
public:
    WavetableBank() = default;

    // Precomputes all static base waveforms + Bin-1-stripped twins at internalSampleRate.
    // Must be called off the audio thread (in prepare()).
    void prepare(double internalSampleRate);

    [[nodiscard]] const MipmapTable& getTable(Waveform wave, bool stripBin1) const noexcept;

private:
    static constexpr int kNumWaves = static_cast<int>(Waveform::Count);

    // [0] = full spectrum, [1] = Bin-1 stripped (A[1] = 0)
    std::array<std::array<MipmapTable, 2>, kNumWaves> tables_{};
    double internalSampleRate_ = 96000.0;

    void buildTable(MipmapTable& dest, Waveform wave, bool stripBin1) const;
};

} // namespace deepbass
