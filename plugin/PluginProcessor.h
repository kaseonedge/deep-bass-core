#pragma once

#include "deepbass/DeepBassEngine.h"
#include "deepbass/FactoryPresets.h"
#include "deepbass/Parameters.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>

namespace deepbass {

class DeepBassProcessor : public juce::AudioProcessor {
public:
    DeepBassProcessor();
    ~DeepBassProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DeepBassCore"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void loadFactoryPreset(int index);

    juce::AudioProcessorValueTreeState apvts;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    ParameterSnapshot readSnapshotFromApvts() const noexcept;

    DeepBassEngine engine_;
    std::array<FactoryPreset, 6> presets_;
    std::atomic<int> currentProgram_{0};

    // Cached raw atomic pointers for zero-allocation reads inside processBlock
    std::atomic<float>* pSubLevel_         = nullptr;
    std::atomic<float>* pSubOctave_        = nullptr;
    std::atomic<float>* pSubRouteMode_     = nullptr;
    std::atomic<float>* pOscAWave_         = nullptr;
    std::atomic<float>* pOscAOctave_       = nullptr;
    std::atomic<float>* pOscALevel_        = nullptr;
    std::atomic<float>* pOscAWarpMode_     = nullptr;
    std::atomic<float>* pOscAWarpAmt_      = nullptr;
    std::atomic<float>* pOscBWave_         = nullptr;
    std::atomic<float>* pOscBOctave_       = nullptr;
    std::atomic<float>* pOscBFifthEnable_  = nullptr;
    std::atomic<float>* pOscBBin1Strip_    = nullptr;
    std::atomic<float>* pOscBUnisonVoices_ = nullptr;
    std::atomic<float>* pOscBUnisonDetune_ = nullptr;
    std::atomic<float>* pOscBUnisonWidth_  = nullptr;
    std::atomic<float>* pOscBHpCutoff_     = nullptr;
    std::atomic<float>* pOscBLevel_        = nullptr;
    std::atomic<float>* pGlideMode_        = nullptr;
    std::atomic<float>* pGlideMs_          = nullptr;
    std::atomic<float>* pPitchBendRange_   = nullptr;
    std::atomic<float>* pFilterType_       = nullptr;
    std::atomic<float>* pFilterCutoff_     = nullptr;
    std::atomic<float>* pFilterRes_        = nullptr;
    std::atomic<float>* pFilterKeytrack_   = nullptr;
    std::atomic<float>* pErosionAmount_    = nullptr;
    std::atomic<float>* pErosionFreq_      = nullptr;
    std::atomic<float>* pErosionWidth_     = nullptr;
    std::atomic<float>* pErosionWide_      = nullptr;
    std::atomic<float>* pPresatLpCutoff_   = nullptr;
    std::atomic<float>* pSatMode_          = nullptr;
    std::atomic<float>* pSatDriveDb_       = nullptr;
    std::atomic<float>* pAmpAttackMs_      = nullptr;
    std::atomic<float>* pAmpDecayMs_       = nullptr;
    std::atomic<float>* pAmpSustain_       = nullptr;
    std::atomic<float>* pAmpReleaseMs_     = nullptr;
    std::atomic<float>* pModAttackMs_      = nullptr;
    std::atomic<float>* pModDecayMs_       = nullptr;
    std::atomic<float>* pModSustain_       = nullptr;
    std::atomic<float>* pModReleaseMs_     = nullptr;
    std::atomic<float>* pLfo1Rate_         = nullptr;
    std::atomic<float>* pLfo1Shape_        = nullptr;
    std::atomic<float>* pLfo1Mode_         = nullptr;
    std::atomic<float>* pLfo2Rate_         = nullptr;
    std::atomic<float>* pLfo2Shape_        = nullptr;
    std::atomic<float>* pLfo2Mode_         = nullptr;
    std::atomic<float>* pModEnvToFilter_   = nullptr;
    std::atomic<float>* pLfo1ToFilter_     = nullptr;
    std::atomic<float>* pLfo1ToOscBLevel_  = nullptr;
    std::atomic<float>* pLfo2ToPresatLp_   = nullptr;
    std::atomic<float>* pLfo2ToErosion_    = nullptr;
    std::atomic<float>* pOutputGainDb_     = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeepBassProcessor)
};

} // namespace deepbass
