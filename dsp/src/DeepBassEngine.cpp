#include "deepbass/DeepBassEngine.h"

#include <algorithm>
#include <cmath>

namespace deepbass {

namespace {
constexpr float kLimiterCeiling = 0.9660508789898133f; // -0.3 dBFS
} // namespace

void DeepBassEngine::prepare(double hostSampleRate, int /*maxBlockSize*/) {
    hostSampleRate_     = std::clamp(hostSampleRate, 44100.0, 192000.0);
    internalSampleRate_ = hostSampleRate_ * 2.0;

    wavetableBank_.prepare(internalSampleRate_);
    subOsc_.prepare(internalSampleRate_);
    oscA_.prepare(internalSampleRate_);
    oscB_.prepare(internalSampleRate_);
    oscBHp_.prepare(internalSampleRate_);
    mainFilter_.prepare(internalSampleRate_);
    erosion_.prepare(internalSampleRate_);
    presatLp_.prepare(internalSampleRate_);
    saturator_.prepare(internalSampleRate_);
    voice_.prepare(internalSampleRate_);
    ampEnv_.prepare(internalSampleRate_);
    modEnv_.prepare(internalSampleRate_);
    lfo1_.prepare(internalSampleRate_);
    lfo2_.prepare(internalSampleRate_);

    // Single 2x linear-phase FIR equiripple oversampler (constant group delay, ~15 samples < 0.5 ms)
    oversampler_ = std::make_unique<juce::dsp::Oversampling<float>>(
        2, // stereo
        1, // 2^1 = 2x
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
        false
    );
    oversampler_->initProcessing(static_cast<std::size_t>(kMaxChunkSamples));
    chunkBuffer_.setSize(2, kMaxChunkSamples, false, true, true);

    // 5 ms crossfade for sub_route_mode; 10 ms smoothers for continuous parameters
    routeMix_.reset(internalSampleRate_, 0.005);
    subLevelSm_.reset(internalSampleRate_, 0.010);
    oscALevelSm_.reset(internalSampleRate_, 0.010);
    oscBLevelSm_.reset(internalSampleRate_, 0.010);
    warpAmtSm_.reset(internalSampleRate_, 0.010);
    filterCutoffSm_.reset(internalSampleRate_, 0.010);
    filterResSm_.reset(internalSampleRate_, 0.010);
    erosionAmtSm_.reset(internalSampleRate_, 0.010);
    presatCutoffSm_.reset(internalSampleRate_, 0.010);
    satDriveDbSm_.reset(internalSampleRate_, 0.010);
    outGainLinSm_.reset(hostSampleRate_, 0.010);

    // Zero-latency peak-envelope limiter coefficients (0.1 ms attack, 50 ms release) at host rate
    limAttack_  = static_cast<float>(1.0 - std::exp(-1.0 / (0.0001 * hostSampleRate_)));
    limRelease_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.0500 * hostSampleRate_)));

    reset();
}

void DeepBassEngine::reset() {
    subOsc_.resetPhase();
    oscA_.resetPhase();
    oscB_.resetPhases();
    oscBHp_.reset();
    mainFilter_.reset();
    erosion_.reset();
    presatLp_.reset();
    saturator_.reset();
    voice_.reset();
    ampEnv_.reset();
    modEnv_.reset();
    lfo1_.reset();
    lfo2_.reset();

    if (oversampler_) {
        oversampler_->reset();
    }

    subPrev2x_ = 0.0f;
    limEnv_    = 0.0f;

    routeMix_.setCurrentAndTargetValue(0.0f);
    subLevelSm_.setCurrentAndTargetValue(0.75f);
    oscALevelSm_.setCurrentAndTargetValue(0.70f);
    oscBLevelSm_.setCurrentAndTargetValue(0.65f);
    warpAmtSm_.setCurrentAndTargetValue(0.0f);
    filterCutoffSm_.setCurrentAndTargetValue(450.0f);
    filterResSm_.setCurrentAndTargetValue(0.15f);
    erosionAmtSm_.setCurrentAndTargetValue(0.0f);
    presatCutoffSm_.setCurrentAndTargetValue(18000.0f);
    satDriveDbSm_.setCurrentAndTargetValue(6.0f);
    outGainLinSm_.setCurrentAndTargetValue(1.0f);
}

void DeepBassEngine::handleNoteOn(int midiNote, float velocity, const ParameterSnapshot& params) noexcept {
    const bool freshTrigger = voice_.noteOn(midiNote, velocity, params.glideMode);
    if (freshTrigger) {
        subOsc_.resetPhase();
        oscA_.resetPhase();
        oscB_.resetPhases();
        ampEnv_.noteOn();
        modEnv_.noteOn();
        if (params.lfo1Mode != LfoMode::Free) {
            lfo1_.trigger();
        }
        if (params.lfo2Mode != LfoMode::Free) {
            lfo2_.trigger();
        }
    }
}

void DeepBassEngine::handleNoteOff(int midiNote) noexcept {
    if (voice_.noteOff(midiNote)) {
        ampEnv_.noteOff();
        modEnv_.noteOff();
    }
}

void DeepBassEngine::handleSustainPedal(bool down) noexcept {
    const bool wasOpen = voice_.isGateOpen();
    voice_.setSustainPedal(down);
    if (wasOpen && !voice_.isGateOpen()) {
        ampEnv_.noteOff();
        modEnv_.noteOff();
    }
}

void DeepBassEngine::handleAllNotesOff() noexcept {
    voice_.allNotesOff();
    ampEnv_.noteOff();
    modEnv_.noteOff();
}

void DeepBassEngine::handlePitchBend(float normalizedMinus1To1) noexcept {
    voice_.setPitchBendNormalized(normalizedMinus1To1);
}

void DeepBassEngine::setTempoBpm(double bpm) noexcept {
    tempoBpm_ = std::clamp(bpm, 20.0, 300.0);
}

void DeepBassEngine::syncFreeLfosToPpq(double ppqPosition, const ParameterSnapshot& params) noexcept {
    if (params.lfo1Mode == LfoMode::Free) {
        lfo1_.syncToPpq(ppqPosition, params.lfo1Rate);
    }
    if (params.lfo2Mode == LfoMode::Free) {
        lfo2_.syncToPpq(ppqPosition, params.lfo2Rate);
    }
}

int DeepBassEngine::getLatencySamples() const noexcept {
    if (!oversampler_) {
        return 0;
    }
    return static_cast<int>(std::llround(oversampler_->getLatencyInSamples()));
}

float DeepBassEngine::processSafetyLimiter(float peakAbs) noexcept {
    // Instantaneous attack guarantees strict -0.3 dBFS ceiling on every sample; smooth 50 ms release
    if (peakAbs > limEnv_) {
        limEnv_ = peakAbs;
    } else {
        limEnv_ += (peakAbs - limEnv_) * limRelease_;
    }
    if (limEnv_ > kLimiterCeiling) {
        return kLimiterCeiling / limEnv_;
    }
    return 1.0f;
}

void DeepBassEngine::process(float* left, float* right, int numSamples, const ParameterSnapshot& params) noexcept {
    if (numSamples <= 0 || left == nullptr || right == nullptr || !oversampler_) {
        return;
    }

    int offset = 0;
    while (offset < numSamples) {
        const int chunk = std::min(kMaxChunkSamples, numSamples - offset);
        processChunk(left + offset, right + offset, chunk, params);
        offset += chunk;
    }
}

void DeepBassEngine::processChunk(float* left, float* right, int numSamples, const ParameterSnapshot& params) noexcept {
    // Update smoother targets once per chunk
    routeMix_.setTargetValue(params.subRouteMode == SubRouteMode::JointSubMidGlue ? 1.0f : 0.0f);
    subLevelSm_.setTargetValue(std::clamp(params.subLevel, 0.0f, 1.0f));
    oscALevelSm_.setTargetValue(std::clamp(params.oscALevel, 0.0f, 1.0f));
    oscBLevelSm_.setTargetValue(std::clamp(params.oscBLevel, 0.0f, 1.0f));
    warpAmtSm_.setTargetValue(std::clamp(params.oscAWarpAmt, 0.0f, 1.0f));
    filterCutoffSm_.setTargetValue(std::clamp(params.filterCutoff, 20.0f, 18000.0f));
    filterResSm_.setTargetValue(std::clamp(params.filterRes, 0.0f, 0.90f));
    erosionAmtSm_.setTargetValue(std::clamp(params.erosionAmount, 0.0f, 1.0f));
    presatCutoffSm_.setTargetValue(std::clamp(params.presatLpCutoff, 40.0f, 18000.0f));
    satDriveDbSm_.setTargetValue(std::clamp(params.satDriveDb, 0.0f, 24.0f));
    outGainLinSm_.setTargetValue(std::pow(10.0f, std::clamp(params.outputGainDb, -24.0f, 12.0f) / 20.0f));

    // Obtain 2x AudioBlock backed by oversampler's internal pre-allocated buffer (zero heap alloc)
    juce::dsp::AudioBlock<float> baseBlock(chunkBuffer_.getArrayOfWritePointers(), 2, static_cast<std::size_t>(numSamples));
    baseBlock.clear();
    auto upBlock = oversampler_->processSamplesUp(baseBlock);

    float* upL = upBlock.getChannelPointer(0);
    float* upR = upBlock.getChannelPointer(1);
    const int num2xSamples = static_cast<int>(upBlock.getNumSamples());

    for (int i = 0; i < num2xSamples; ++i) {
        const float routeMix  = routeMix_.getNextValue();
        const float subLvl    = subLevelSm_.getNextValue();
        const float oscALvl   = oscALevelSm_.getNextValue();
        const float oscBLvl   = oscBLevelSm_.getNextValue();
        const float warpAmt   = warpAmtSm_.getNextValue();
        const float baseCut   = filterCutoffSm_.getNextValue();
        const float res       = filterResSm_.getNextValue();
        const float baseEros  = erosionAmtSm_.getNextValue();
        const float basePreLp = presatCutoffSm_.getNextValue();
        const float driveDb   = satDriveDbSm_.getNextValue();

        const float ampVal = ampEnv_.processSample(params.ampAttackMs, params.ampDecayMs, params.ampSustain, params.ampReleaseMs);
        const float modVal = modEnv_.processSample(params.modAttackMs, params.modDecayMs, params.modSustain, params.modReleaseMs);
        const float lfo1   = lfo1_.processSample(tempoBpm_, params.lfo1Rate, params.lfo1Shape, params.lfo1Mode);
        const float lfo2   = lfo2_.processSample(tempoBpm_, params.lfo2Rate, params.lfo2Shape, params.lfo2Mode);

        // If completely idle, emit clean silence without running hot saturation/noise
        if (!ampEnv_.isActive() && ampVal <= 1e-6f) {
            subPrev2x_ = 0.0f;
            upL[i] = 0.0f;
            upR[i] = 0.0f;
            continue;
        }

        const float pitchHz = voice_.processPitchHz(params.glideMode, params.glideMs, params.pitchBendRange);

        // 1. Sub Osc (phase-locked mono sine) + Amp Env
        const float subSample = subOsc_.processSample(pitchHz, params.subOctave) * subLvl * ampVal;

        // 2. Osc B (1..16 voice unison + pre-level voice-0 modulator tap)
        const auto oscBOut = oscB_.processSample(
            wavetableBank_,
            params.oscBWave,
            params.oscBBin1Strip,
            pitchHz,
            params.oscBOctave,
            params.oscBFifthEnable,
            params.oscBUnisonVoices,
            params.oscBUnisonDetune,
            params.oscBUnisonWidth
        );

        // 3. Osc A (with FM/PD/Hard Sync using Osc B's pre-level, pre-HP24 voice 0)
        const float oscASample = oscA_.processSample(
            wavetableBank_,
            params.oscAWave,
            pitchHz,
            params.oscAOctave,
            params.oscAWarpMode,
            warpAmt,
            oscBOut.voice0PreLevel
        ) * oscALvl;

        // 4. Optional Osc B HP24 + unipolar LFO1 -> Osc B Level modulation (Tutorial #5)
        const float effOscBLvl = std::clamp(oscBLvl + params.lfo1ToOscBLevel * lfo1, 0.0f, 1.0f);
        const auto oscBFiltered = oscBHp_.processSample(oscBOut.stereo, params.oscBHpCutoff);

        StereoSample mid{
            oscASample + oscBFiltered.left * effOscBLvl,
            oscASample + oscBFiltered.right * effOscBLvl
        };

        // 5. Filter 1 (KeyTrack anchored at Ableton C2 = MIDI 48 + Mod Env + LFO 1)
        const float ktCut = MonoVoiceController::applyKeyTrack(baseCut, params.filterKeytrack, voice_.currentMidiNote());
        const float modOct = params.modEnvToFilter * modVal + params.lfo1ToFilter * lfo1;
        const float effCut = std::clamp(ktCut * std::pow(2.0f, modOct), 20.0f, 18000.0f);
        mid = mainFilter_.processSample(mid, params.filterType, effCut, res);

        // 6. Mid Amp Env (placed before Erosion/Saturation so saturation cleans up on release)
        mid.left  *= ampVal;
        mid.right *= ampVal;

        // 7. Erosion Delay (zero-latency bypass when effEros <= 0.001)
        const float effEros = std::clamp(baseEros + params.lfo2ToErosion * lfo2, 0.0f, 1.0f);
        mid = erosion_.processSample(mid, effEros, params.erosionFreq, params.erosionWidth, params.erosionWide);

        // 8. Pre-Sat 12 dB ZDF LP (LFO 2 modulation)
        const float effPreLp = std::clamp(basePreLp * std::pow(2.0f, params.lfo2ToPresatLp * lfo2), 40.0f, 18000.0f);
        mid = presatLp_.processSample(mid, effPreLp);

        // 9. Mode B (Joint Sub+Mid Glue) feeds routeMix * subSample into ADAA1 saturator
        mid.left  += subSample * routeMix;
        mid.right += subSample * routeMix;

        // 10. ADAA1 Saturator + 10 Hz DC Blocker
        mid = saturator_.processSample(mid, params.satMode, driveDb);

        // 11. Mode A (Clean Sub Bypass): 0.5-sample (2x) ADAA1 delay match + crossfade sum
        const float subMatched = 0.5f * (subSample + subPrev2x_);
        subPrev2x_ = subSample;
        const float cleanSub = subMatched * (1.0f - routeMix);

        upL[i] = mid.left  + cleanSub;
        upR[i] = mid.right + cleanSub;
    }

    // Single linear-phase FIR 2x -> 1x downsample back into baseBlock
    oversampler_->processSamplesDown(baseBlock);

    // Apply output trim + zero-latency peak-envelope -0.3 dBFS safety limiter at host rate
    const float* outL = chunkBuffer_.getReadPointer(0);
    const float* outR = chunkBuffer_.getReadPointer(1);
    for (int i = 0; i < numSamples; ++i) {
        const float g = outGainLinSm_.getNextValue();
        const float l = outL[i] * g;
        const float r = outR[i] * g;
        const float limGain = processSafetyLimiter(std::max(std::abs(l), std::abs(r)));
        left[i]  = l * limGain;
        right[i] = r * limGain;
    }
}

} // namespace deepbass
