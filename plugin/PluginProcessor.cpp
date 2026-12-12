#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace deepbass {

namespace {

inline void setParamNotifying(juce::AudioProcessorValueTreeState& apvts, const char* id, float plainValue) {
    if (auto* param = apvts.getParameter(id)) {
        const float norm = param->convertTo0to1(plainValue);
        param->beginChangeGesture();
        param->setValueNotifyingHost(norm);
        param->endChangeGesture();
    }
}

} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout DeepBassProcessor::createParameterLayout() {
    using PFloat  = juce::AudioParameterFloat;
    using PInt    = juce::AudioParameterInt;
    using PChoice = juce::AudioParameterChoice;
    using PBool   = juce::AudioParameterBool;
    using Range   = juce::NormalisableRange<float>;
    using PID     = juce::ParameterID;

    const juce::StringArray waveChoices{
        "Sine", "Saw", "Square", "Analog_BD_Sin", "Bins2to6_Minimal", "Bins2to12_Reese"
    };
    const juce::StringArray lfoRates{
        "1/16", "1/8 t", "1/8", "1/4 t", "1/4", "1/2", "1/1", "2/1", "4/1"
    };
    const juce::StringArray lfoModes{"Retrig", "Free", "Envelope"};

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.reserve(51);

    params.push_back(std::make_unique<PFloat>(PID{ParamID::subLevel, 1}, "Sub Level", Range{0.0f, 1.0f, 0.001f}, 0.75f));
    params.push_back(std::make_unique<PInt>(PID{ParamID::subOctave, 1}, "Sub Octave", -1, 1, 0));
    params.push_back(std::make_unique<PChoice>(PID{ParamID::subRouteMode, 1}, "Sub Route", juce::StringArray{"Clean Sub Bypass", "Joint Sub+Mid Glue"}, 0));

    params.push_back(std::make_unique<PChoice>(PID{ParamID::oscAWave, 1}, "Osc A Wave", waveChoices, 1));
    params.push_back(std::make_unique<PInt>(PID{ParamID::oscAOctave, 1}, "Osc A Octave", -3, 2, -1));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::oscALevel, 1}, "Osc A Level", Range{0.0f, 1.0f, 0.001f}, 0.70f));
    params.push_back(std::make_unique<PChoice>(PID{ParamID::oscAWarpMode, 1}, "Osc A Warp", juce::StringArray{"None", "FM (From B)", "PD", "Hard Sync"}, 0));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::oscAWarpAmt, 1}, "Osc A Warp Amt", Range{0.0f, 1.0f, 0.001f}, 0.0f));

    params.push_back(std::make_unique<PChoice>(PID{ParamID::oscBWave, 1}, "Osc B Wave", waveChoices, 5));
    params.push_back(std::make_unique<PInt>(PID{ParamID::oscBOctave, 1}, "Osc B Octave", -3, 2, 0));
    params.push_back(std::make_unique<PBool>(PID{ParamID::oscBFifthEnable, 1}, "Osc B +5th", false));
    params.push_back(std::make_unique<PBool>(PID{ParamID::oscBBin1Strip, 1}, "Osc B Bin-1 Strip", true));
    params.push_back(std::make_unique<PInt>(PID{ParamID::oscBUnisonVoices, 1}, "Osc B Unison", 1, 16, 7));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::oscBUnisonDetune, 1}, "Osc B Detune", Range{0.0f, 50.0f, 0.1f}, 18.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::oscBUnisonWidth, 1}, "Osc B Width", Range{0.0f, 1.0f, 0.001f}, 0.80f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::oscBHpCutoff, 1}, "Osc B HP", Range{20.0f, 500.0f, 0.1f, 0.35f}, 20.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::oscBLevel, 1}, "Osc B Level", Range{0.0f, 1.0f, 0.001f}, 0.65f));

    params.push_back(std::make_unique<PChoice>(PID{ParamID::glideMode, 1}, "Glide Mode", juce::StringArray{"Off", "Legato", "Always"}, 1));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::glideMs, 1}, "Glide ms", Range{0.0f, 500.0f, 0.1f, 0.4f}, 45.0f));
    params.push_back(std::make_unique<PInt>(PID{ParamID::pitchBendRange, 1}, "PB Range", 2, 24, 12));

    params.push_back(std::make_unique<PChoice>(PID{ParamID::filterType, 1}, "Filter Type", juce::StringArray{"SVF LP12", "SVF LP24", "SVF HP12", "SVF BP12", "SVF Notch", "Ladder LP24"}, 1));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::filterCutoff, 1}, "Filter Cutoff", Range{20.0f, 18000.0f, 0.1f, 0.25f}, 450.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::filterRes, 1}, "Filter Res", Range{0.0f, 0.90f, 0.001f}, 0.15f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::filterKeytrack, 1}, "Filter KeyTrack", Range{0.0f, 1.0f, 0.001f}, 0.50f));

    params.push_back(std::make_unique<PFloat>(PID{ParamID::erosionAmount, 1}, "Erosion Amt", Range{0.0f, 1.0f, 0.001f}, 0.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::erosionFreq, 1}, "Erosion Freq", Range{200.0f, 12000.0f, 1.0f, 0.3f}, 2620.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::erosionWidth, 1}, "Erosion Width", Range{0.5f, 8.0f, 0.01f}, 2.26f));
    params.push_back(std::make_unique<PBool>(PID{ParamID::erosionWide, 1}, "Erosion Wide", true));

    params.push_back(std::make_unique<PFloat>(PID{ParamID::presatLpCutoff, 1}, "Pre-Sat LP", Range{40.0f, 18000.0f, 0.1f, 0.25f}, 18000.0f));
    params.push_back(std::make_unique<PChoice>(PID{ParamID::satMode, 1}, "Sat Mode", juce::StringArray{"Tanh", "Tube"}, 1));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::satDriveDb, 1}, "Sat Drive dB", Range{0.0f, 24.0f, 0.1f}, 6.0f));

    params.push_back(std::make_unique<PFloat>(PID{ParamID::ampAttackMs, 1}, "Amp Attack", Range{0.5f, 2000.0f, 0.1f, 0.3f}, 5.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::ampDecayMs, 1}, "Amp Decay", Range{5.0f, 4000.0f, 0.1f, 0.3f}, 250.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::ampSustain, 1}, "Amp Sustain", Range{0.0f, 1.0f, 0.001f}, 0.90f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::ampReleaseMs, 1}, "Amp Release", Range{5.0f, 3000.0f, 0.1f, 0.3f}, 60.0f));

    params.push_back(std::make_unique<PFloat>(PID{ParamID::modAttackMs, 1}, "Mod Attack", Range{0.5f, 2000.0f, 0.1f, 0.3f}, 2.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::modDecayMs, 1}, "Mod Decay", Range{5.0f, 4000.0f, 0.1f, 0.3f}, 220.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::modSustain, 1}, "Mod Sustain", Range{0.0f, 1.0f, 0.001f}, 0.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::modReleaseMs, 1}, "Mod Release", Range{5.0f, 3000.0f, 0.1f, 0.3f}, 80.0f));

    params.push_back(std::make_unique<PChoice>(PID{ParamID::lfo1Rate, 1}, "LFO 1 Rate", lfoRates, 5));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::lfo1Shape, 1}, "LFO 1 Shape", Range{-1.0f, 1.0f, 0.01f}, 0.0f));
    params.push_back(std::make_unique<PChoice>(PID{ParamID::lfo1Mode, 1}, "LFO 1 Mode", lfoModes, 0));

    params.push_back(std::make_unique<PChoice>(PID{ParamID::lfo2Rate, 1}, "LFO 2 Rate", lfoRates, 2));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::lfo2Shape, 1}, "LFO 2 Shape", Range{-1.0f, 1.0f, 0.01f}, 0.0f));
    params.push_back(std::make_unique<PChoice>(PID{ParamID::lfo2Mode, 1}, "LFO 2 Mode", lfoModes, 0));

    params.push_back(std::make_unique<PFloat>(PID{ParamID::modEnvToFilter, 1}, "ModEnv -> Filt", Range{-6.0f, 6.0f, 0.01f}, 0.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::lfo1ToFilter, 1}, "LFO1 -> Filt", Range{-6.0f, 6.0f, 0.01f}, 0.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::lfo1ToOscBLevel, 1}, "LFO1 -> OscB", Range{0.0f, 1.0f, 0.001f}, 0.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::lfo2ToPresatLp, 1}, "LFO2 -> PreLP", Range{-6.0f, 6.0f, 0.01f}, 0.0f));
    params.push_back(std::make_unique<PFloat>(PID{ParamID::lfo2ToErosion, 1}, "LFO2 -> Eros", Range{0.0f, 1.0f, 0.001f}, 0.0f));

    params.push_back(std::make_unique<PFloat>(PID{ParamID::outputGainDb, 1}, "Output dB", Range{-24.0f, 12.0f, 0.1f}, 0.0f));

    return {params.begin(), params.end()};
}

DeepBassProcessor::DeepBassProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "DeepBassCoreState", createParameterLayout()),
      presets_(makeFactoryPresets()) {
    pSubLevel_         = apvts.getRawParameterValue(ParamID::subLevel);
    pSubOctave_        = apvts.getRawParameterValue(ParamID::subOctave);
    pSubRouteMode_     = apvts.getRawParameterValue(ParamID::subRouteMode);
    pOscAWave_         = apvts.getRawParameterValue(ParamID::oscAWave);
    pOscAOctave_       = apvts.getRawParameterValue(ParamID::oscAOctave);
    pOscALevel_        = apvts.getRawParameterValue(ParamID::oscALevel);
    pOscAWarpMode_     = apvts.getRawParameterValue(ParamID::oscAWarpMode);
    pOscAWarpAmt_      = apvts.getRawParameterValue(ParamID::oscAWarpAmt);
    pOscBWave_         = apvts.getRawParameterValue(ParamID::oscBWave);
    pOscBOctave_       = apvts.getRawParameterValue(ParamID::oscBOctave);
    pOscBFifthEnable_  = apvts.getRawParameterValue(ParamID::oscBFifthEnable);
    pOscBBin1Strip_    = apvts.getRawParameterValue(ParamID::oscBBin1Strip);
    pOscBUnisonVoices_ = apvts.getRawParameterValue(ParamID::oscBUnisonVoices);
    pOscBUnisonDetune_ = apvts.getRawParameterValue(ParamID::oscBUnisonDetune);
    pOscBUnisonWidth_  = apvts.getRawParameterValue(ParamID::oscBUnisonWidth);
    pOscBHpCutoff_     = apvts.getRawParameterValue(ParamID::oscBHpCutoff);
    pOscBLevel_        = apvts.getRawParameterValue(ParamID::oscBLevel);
    pGlideMode_        = apvts.getRawParameterValue(ParamID::glideMode);
    pGlideMs_          = apvts.getRawParameterValue(ParamID::glideMs);
    pPitchBendRange_   = apvts.getRawParameterValue(ParamID::pitchBendRange);
    pFilterType_       = apvts.getRawParameterValue(ParamID::filterType);
    pFilterCutoff_     = apvts.getRawParameterValue(ParamID::filterCutoff);
    pFilterRes_        = apvts.getRawParameterValue(ParamID::filterRes);
    pFilterKeytrack_   = apvts.getRawParameterValue(ParamID::filterKeytrack);
    pErosionAmount_    = apvts.getRawParameterValue(ParamID::erosionAmount);
    pErosionFreq_      = apvts.getRawParameterValue(ParamID::erosionFreq);
    pErosionWidth_     = apvts.getRawParameterValue(ParamID::erosionWidth);
    pErosionWide_      = apvts.getRawParameterValue(ParamID::erosionWide);
    pPresatLpCutoff_   = apvts.getRawParameterValue(ParamID::presatLpCutoff);
    pSatMode_          = apvts.getRawParameterValue(ParamID::satMode);
    pSatDriveDb_       = apvts.getRawParameterValue(ParamID::satDriveDb);
    pAmpAttackMs_      = apvts.getRawParameterValue(ParamID::ampAttackMs);
    pAmpDecayMs_       = apvts.getRawParameterValue(ParamID::ampDecayMs);
    pAmpSustain_       = apvts.getRawParameterValue(ParamID::ampSustain);
    pAmpReleaseMs_     = apvts.getRawParameterValue(ParamID::ampReleaseMs);
    pModAttackMs_      = apvts.getRawParameterValue(ParamID::modAttackMs);
    pModDecayMs_       = apvts.getRawParameterValue(ParamID::modDecayMs);
    pModSustain_       = apvts.getRawParameterValue(ParamID::modSustain);
    pModReleaseMs_     = apvts.getRawParameterValue(ParamID::modReleaseMs);
    pLfo1Rate_         = apvts.getRawParameterValue(ParamID::lfo1Rate);
    pLfo1Shape_        = apvts.getRawParameterValue(ParamID::lfo1Shape);
    pLfo1Mode_         = apvts.getRawParameterValue(ParamID::lfo1Mode);
    pLfo2Rate_         = apvts.getRawParameterValue(ParamID::lfo2Rate);
    pLfo2Shape_        = apvts.getRawParameterValue(ParamID::lfo2Shape);
    pLfo2Mode_         = apvts.getRawParameterValue(ParamID::lfo2Mode);
    pModEnvToFilter_   = apvts.getRawParameterValue(ParamID::modEnvToFilter);
    pLfo1ToFilter_     = apvts.getRawParameterValue(ParamID::lfo1ToFilter);
    pLfo1ToOscBLevel_  = apvts.getRawParameterValue(ParamID::lfo1ToOscBLevel);
    pLfo2ToPresatLp_   = apvts.getRawParameterValue(ParamID::lfo2ToPresatLp);
    pLfo2ToErosion_    = apvts.getRawParameterValue(ParamID::lfo2ToErosion);
    pOutputGainDb_     = apvts.getRawParameterValue(ParamID::outputGainDb);
}

ParameterSnapshot DeepBassProcessor::readSnapshotFromApvts() const noexcept {
    ParameterSnapshot s{};
    s.subLevel         = pSubLevel_->load(std::memory_order_relaxed);
    s.subOctave        = static_cast<int>(std::lround(pSubOctave_->load(std::memory_order_relaxed)));
    s.subRouteMode     = static_cast<SubRouteMode>(static_cast<int>(std::lround(pSubRouteMode_->load(std::memory_order_relaxed))));
    s.oscAWave         = static_cast<Waveform>(static_cast<int>(std::lround(pOscAWave_->load(std::memory_order_relaxed))));
    s.oscAOctave       = static_cast<int>(std::lround(pOscAOctave_->load(std::memory_order_relaxed)));
    s.oscALevel        = pOscALevel_->load(std::memory_order_relaxed);
    s.oscAWarpMode     = static_cast<WarpMode>(static_cast<int>(std::lround(pOscAWarpMode_->load(std::memory_order_relaxed))));
    s.oscAWarpAmt      = pOscAWarpAmt_->load(std::memory_order_relaxed);
    s.oscBWave         = static_cast<Waveform>(static_cast<int>(std::lround(pOscBWave_->load(std::memory_order_relaxed))));
    s.oscBOctave       = static_cast<int>(std::lround(pOscBOctave_->load(std::memory_order_relaxed)));
    s.oscBFifthEnable  = pOscBFifthEnable_->load(std::memory_order_relaxed) >= 0.5f;
    s.oscBBin1Strip    = pOscBBin1Strip_->load(std::memory_order_relaxed) >= 0.5f;
    s.oscBUnisonVoices = static_cast<int>(std::lround(pOscBUnisonVoices_->load(std::memory_order_relaxed)));
    s.oscBUnisonDetune = pOscBUnisonDetune_->load(std::memory_order_relaxed);
    s.oscBUnisonWidth  = pOscBUnisonWidth_->load(std::memory_order_relaxed);
    s.oscBHpCutoff     = pOscBHpCutoff_->load(std::memory_order_relaxed);
    s.oscBLevel        = pOscBLevel_->load(std::memory_order_relaxed);
    s.glideMode        = static_cast<GlideMode>(static_cast<int>(std::lround(pGlideMode_->load(std::memory_order_relaxed))));
    s.glideMs          = pGlideMs_->load(std::memory_order_relaxed);
    s.pitchBendRange   = static_cast<int>(std::lround(pPitchBendRange_->load(std::memory_order_relaxed)));
    s.filterType       = static_cast<FilterType>(static_cast<int>(std::lround(pFilterType_->load(std::memory_order_relaxed))));
    s.filterCutoff     = pFilterCutoff_->load(std::memory_order_relaxed);
    s.filterRes        = pFilterRes_->load(std::memory_order_relaxed);
    s.filterKeytrack   = pFilterKeytrack_->load(std::memory_order_relaxed);
    s.erosionAmount    = pErosionAmount_->load(std::memory_order_relaxed);
    s.erosionFreq      = pErosionFreq_->load(std::memory_order_relaxed);
    s.erosionWidth     = pErosionWidth_->load(std::memory_order_relaxed);
    s.erosionWide      = pErosionWide_->load(std::memory_order_relaxed) >= 0.5f;
    s.presatLpCutoff   = pPresatLpCutoff_->load(std::memory_order_relaxed);
    s.satMode          = static_cast<SatMode>(static_cast<int>(std::lround(pSatMode_->load(std::memory_order_relaxed))));
    s.satDriveDb       = pSatDriveDb_->load(std::memory_order_relaxed);
    s.ampAttackMs      = pAmpAttackMs_->load(std::memory_order_relaxed);
    s.ampDecayMs       = pAmpDecayMs_->load(std::memory_order_relaxed);
    s.ampSustain       = pAmpSustain_->load(std::memory_order_relaxed);
    s.ampReleaseMs     = pAmpReleaseMs_->load(std::memory_order_relaxed);
    s.modAttackMs      = pModAttackMs_->load(std::memory_order_relaxed);
    s.modDecayMs       = pModDecayMs_->load(std::memory_order_relaxed);
    s.modSustain       = pModSustain_->load(std::memory_order_relaxed);
    s.modReleaseMs     = pModReleaseMs_->load(std::memory_order_relaxed);
    s.lfo1Rate         = static_cast<LfoRate>(static_cast<int>(std::lround(pLfo1Rate_->load(std::memory_order_relaxed))));
    s.lfo1Shape        = pLfo1Shape_->load(std::memory_order_relaxed);
    s.lfo1Mode         = static_cast<LfoMode>(static_cast<int>(std::lround(pLfo1Mode_->load(std::memory_order_relaxed))));
    s.lfo2Rate         = static_cast<LfoRate>(static_cast<int>(std::lround(pLfo2Rate_->load(std::memory_order_relaxed))));
    s.lfo2Shape        = pLfo2Shape_->load(std::memory_order_relaxed);
    s.lfo2Mode         = static_cast<LfoMode>(static_cast<int>(std::lround(pLfo2Mode_->load(std::memory_order_relaxed))));
    s.modEnvToFilter   = pModEnvToFilter_->load(std::memory_order_relaxed);
    s.lfo1ToFilter     = pLfo1ToFilter_->load(std::memory_order_relaxed);
    s.lfo1ToOscBLevel  = pLfo1ToOscBLevel_->load(std::memory_order_relaxed);
    s.lfo2ToPresatLp   = pLfo2ToPresatLp_->load(std::memory_order_relaxed);
    s.lfo2ToErosion    = pLfo2ToErosion_->load(std::memory_order_relaxed);
    s.outputGainDb     = pOutputGainDb_->load(std::memory_order_relaxed);
    return s;
}

void DeepBassProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    engine_.prepare(sampleRate, samplesPerBlock);
    setLatencySamples(engine_.getLatencySamples());
}

void DeepBassProcessor::releaseResources() {
    engine_.reset();
}

bool DeepBassProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void DeepBassProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels < 2) {
        return;
    }

    buffer.clear();
    const auto params = readSnapshotFromApvts();

    // Sync host BPM and PPQ position (default 120.0 BPM when standalone / pluginval)
    double bpm = 120.0;
    if (auto* playHead = getPlayHead()) {
        if (const auto pos = playHead->getPosition()) {
            if (const auto hostBpm = pos->getBpm()) {
                bpm = *hostBpm;
            }
            if (pos->getIsPlaying()) {
                if (const auto ppq = pos->getPpqPosition()) {
                    engine_.syncFreeLfosToPpq(*ppq, params);
                }
            }
        }
    }
    engine_.setTempoBpm(bpm);

    float* outL = buffer.getWritePointer(0);
    float* outR = buffer.getWritePointer(1);

    // Sample-accurate MIDI splitting
    int currentSample = 0;
    for (const auto metadata : midiMessages) {
        const int eventPos = std::clamp(metadata.samplePosition, 0, numSamples);
        if (eventPos > currentSample) {
            engine_.process(outL + currentSample, outR + currentSample, eventPos - currentSample, params);
            currentSample = eventPos;
        }

        const auto msg = metadata.getMessage();
        if (msg.isNoteOn()) {
            engine_.handleNoteOn(msg.getNoteNumber(), msg.getFloatVelocity(), params);
        } else if (msg.isNoteOff()) {
            engine_.handleNoteOff(msg.getNoteNumber());
        } else if (msg.isPitchWheel()) {
            const float norm = (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) / 8192.0f;
            engine_.handlePitchBend(norm);
        } else if (msg.isSustainPedalOn()) {
            engine_.handleSustainPedal(true);
        } else if (msg.isSustainPedalOff()) {
            engine_.handleSustainPedal(false);
        } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
            engine_.handleAllNotesOff();
        }
    }

    if (currentSample < numSamples) {
        engine_.process(outL + currentSample, outR + currentSample, numSamples - currentSample, params);
    }
}

juce::AudioProcessorEditor* DeepBassProcessor::createEditor() {
    return new DeepBassEditor(*this);
}

int DeepBassProcessor::getNumPrograms() {
    return static_cast<int>(presets_.size());
}

int DeepBassProcessor::getCurrentProgram() {
    return currentProgram_.load(std::memory_order_relaxed);
}

void DeepBassProcessor::setCurrentProgram(int index) {
    loadFactoryPreset(index);
}

const juce::String DeepBassProcessor::getProgramName(int index) {
    const int i = std::clamp(index, 0, static_cast<int>(presets_.size()) - 1);
    return presets_[static_cast<std::size_t>(i)].name;
}

void DeepBassProcessor::loadFactoryPreset(int index) {
    const int i = std::clamp(index, 0, static_cast<int>(presets_.size()) - 1);
    currentProgram_.store(i, std::memory_order_relaxed);
    const auto& p = presets_[static_cast<std::size_t>(i)].params;

    setParamNotifying(apvts, ParamID::subLevel, p.subLevel);
    setParamNotifying(apvts, ParamID::subOctave, static_cast<float>(p.subOctave));
    setParamNotifying(apvts, ParamID::subRouteMode, static_cast<float>(p.subRouteMode));
    setParamNotifying(apvts, ParamID::oscAWave, static_cast<float>(p.oscAWave));
    setParamNotifying(apvts, ParamID::oscAOctave, static_cast<float>(p.oscAOctave));
    setParamNotifying(apvts, ParamID::oscALevel, p.oscALevel);
    setParamNotifying(apvts, ParamID::oscAWarpMode, static_cast<float>(p.oscAWarpMode));
    setParamNotifying(apvts, ParamID::oscAWarpAmt, p.oscAWarpAmt);
    setParamNotifying(apvts, ParamID::oscBWave, static_cast<float>(p.oscBWave));
    setParamNotifying(apvts, ParamID::oscBOctave, static_cast<float>(p.oscBOctave));
    setParamNotifying(apvts, ParamID::oscBFifthEnable, p.oscBFifthEnable ? 1.0f : 0.0f);
    setParamNotifying(apvts, ParamID::oscBBin1Strip, p.oscBBin1Strip ? 1.0f : 0.0f);
    setParamNotifying(apvts, ParamID::oscBUnisonVoices, static_cast<float>(p.oscBUnisonVoices));
    setParamNotifying(apvts, ParamID::oscBUnisonDetune, p.oscBUnisonDetune);
    setParamNotifying(apvts, ParamID::oscBUnisonWidth, p.oscBUnisonWidth);
    setParamNotifying(apvts, ParamID::oscBHpCutoff, p.oscBHpCutoff);
    setParamNotifying(apvts, ParamID::oscBLevel, p.oscBLevel);
    setParamNotifying(apvts, ParamID::glideMode, static_cast<float>(p.glideMode));
    setParamNotifying(apvts, ParamID::glideMs, p.glideMs);
    setParamNotifying(apvts, ParamID::pitchBendRange, static_cast<float>(p.pitchBendRange));
    setParamNotifying(apvts, ParamID::filterType, static_cast<float>(p.filterType));
    setParamNotifying(apvts, ParamID::filterCutoff, p.filterCutoff);
    setParamNotifying(apvts, ParamID::filterRes, p.filterRes);
    setParamNotifying(apvts, ParamID::filterKeytrack, p.filterKeytrack);
    setParamNotifying(apvts, ParamID::erosionAmount, p.erosionAmount);
    setParamNotifying(apvts, ParamID::erosionFreq, p.erosionFreq);
    setParamNotifying(apvts, ParamID::erosionWidth, p.erosionWidth);
    setParamNotifying(apvts, ParamID::erosionWide, p.erosionWide ? 1.0f : 0.0f);
    setParamNotifying(apvts, ParamID::presatLpCutoff, p.presatLpCutoff);
    setParamNotifying(apvts, ParamID::satMode, static_cast<float>(p.satMode));
    setParamNotifying(apvts, ParamID::satDriveDb, p.satDriveDb);
    setParamNotifying(apvts, ParamID::ampAttackMs, p.ampAttackMs);
    setParamNotifying(apvts, ParamID::ampDecayMs, p.ampDecayMs);
    setParamNotifying(apvts, ParamID::ampSustain, p.ampSustain);
    setParamNotifying(apvts, ParamID::ampReleaseMs, p.ampReleaseMs);
    setParamNotifying(apvts, ParamID::modAttackMs, p.modAttackMs);
    setParamNotifying(apvts, ParamID::modDecayMs, p.modDecayMs);
    setParamNotifying(apvts, ParamID::modSustain, p.modSustain);
    setParamNotifying(apvts, ParamID::modReleaseMs, p.modReleaseMs);
    setParamNotifying(apvts, ParamID::lfo1Rate, static_cast<float>(p.lfo1Rate));
    setParamNotifying(apvts, ParamID::lfo1Shape, p.lfo1Shape);
    setParamNotifying(apvts, ParamID::lfo1Mode, static_cast<float>(p.lfo1Mode));
    setParamNotifying(apvts, ParamID::lfo2Rate, static_cast<float>(p.lfo2Rate));
    setParamNotifying(apvts, ParamID::lfo2Shape, p.lfo2Shape);
    setParamNotifying(apvts, ParamID::lfo2Mode, static_cast<float>(p.lfo2Mode));
    setParamNotifying(apvts, ParamID::modEnvToFilter, p.modEnvToFilter);
    setParamNotifying(apvts, ParamID::lfo1ToFilter, p.lfo1ToFilter);
    setParamNotifying(apvts, ParamID::lfo1ToOscBLevel, p.lfo1ToOscBLevel);
    setParamNotifying(apvts, ParamID::lfo2ToPresatLp, p.lfo2ToPresatLp);
    setParamNotifying(apvts, ParamID::lfo2ToErosion, p.lfo2ToErosion);
    setParamNotifying(apvts, ParamID::outputGainDb, p.outputGainDb);
}

void DeepBassProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml) {
        xml->setAttribute("schemaVersion", 1);
        xml->setAttribute("currentProgram", currentProgram_.load(std::memory_order_relaxed));
        copyXmlToBinary(*xml, destData);
    }
}

void DeepBassProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType())) {
        currentProgram_.store(xmlState->getIntAttribute("currentProgram", 0), std::memory_order_relaxed);
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
        // Ensure bool parameters snap host-cached normalized floats to exact 0.0f/1.0f on restore
        for (auto* param : getParameters()) {
            if (auto* boolParam = dynamic_cast<juce::AudioParameterBool*>(param)) {
                param->setValueNotifyingHost(boolParam->get() ? 1.0f : 0.0f);
            }
        }
    }
}

} // namespace deepbass

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new deepbass::DeepBassProcessor();
}
