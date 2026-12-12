#include "deepbass/Modulation.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace deepbass {

namespace {
constexpr float kPiF = 3.14159265358979323846f;
} // namespace

// ============================================================================
// MonoVoiceController
// ============================================================================

void MonoVoiceController::prepare(double internalSampleRate) noexcept {
    sampleRate_ = std::max(internalSampleRate, 16000.0);
    reset();
}

void MonoVoiceController::reset() noexcept {
    stackSize_       = 0;
    sustainDown_     = false;
    gateOpen_        = false;
    hasPlayedNote_   = false;
    targetMidiNote_  = 36.0f;
    currentMidiNote_ = 36.0f;
    pitchBendNorm_   = 0.0f;
}

bool MonoVoiceController::noteOn(int midiNote, float /*velocity*/, GlideMode glideMode) noexcept {
    const bool wasHolding = (stackSize_ > 0);

    // Remove existing occurrence if already in stack
    for (int i = 0; i < stackSize_; ++i) {
        if (noteStack_[static_cast<std::size_t>(i)] == midiNote) {
            for (int j = i; j < stackSize_ - 1; ++j) {
                noteStack_[static_cast<std::size_t>(j)] = noteStack_[static_cast<std::size_t>(j + 1)];
            }
            --stackSize_;
            break;
        }
    }

    // Push to top (drop oldest if full)
    if (stackSize_ >= kMaxHeldNotes) {
        for (int i = 0; i < kMaxHeldNotes - 1; ++i) {
            noteStack_[static_cast<std::size_t>(i)] = noteStack_[static_cast<std::size_t>(i + 1)];
        }
        stackSize_ = kMaxHeldNotes - 1;
    }
    noteStack_[static_cast<std::size_t>(stackSize_++)] = midiNote;

    targetMidiNote_ = static_cast<float>(midiNote);
    gateOpen_       = true;

    const bool shouldGlide =
        (glideMode == GlideMode::Always && hasPlayedNote_) ||
        (glideMode == GlideMode::Legato && wasHolding);

    if (!shouldGlide) {
        currentMidiNote_ = targetMidiNote_;
    }

    hasPlayedNote_ = true;

    // Retrigger envelopes & sub phase unless legato overlap
    const bool isLegatoOverlap = (glideMode == GlideMode::Legato && wasHolding);
    return !isLegatoOverlap;
}

bool MonoVoiceController::noteOff(int midiNote) noexcept {
    for (int i = 0; i < stackSize_; ++i) {
        if (noteStack_[static_cast<std::size_t>(i)] == midiNote) {
            for (int j = i; j < stackSize_ - 1; ++j) {
                noteStack_[static_cast<std::size_t>(j)] = noteStack_[static_cast<std::size_t>(j + 1)];
            }
            --stackSize_;
            break;
        }
    }

    if (stackSize_ > 0) {
        targetMidiNote_ = static_cast<float>(noteStack_[static_cast<std::size_t>(stackSize_ - 1)]);
        return false;
    }

    if (!sustainDown_) {
        gateOpen_ = false;
        return true;
    }
    return false;
}

void MonoVoiceController::setSustainPedal(bool down) noexcept {
    sustainDown_ = down;
    if (!down && stackSize_ == 0) {
        gateOpen_ = false;
    }
}

void MonoVoiceController::allNotesOff() noexcept {
    stackSize_   = 0;
    sustainDown_ = false;
    gateOpen_    = false;
}

void MonoVoiceController::setPitchBendNormalized(float bendMinus1To1) noexcept {
    pitchBendNorm_ = std::clamp(bendMinus1To1, -1.0f, 1.0f);
}

float MonoVoiceController::processPitchHz(GlideMode glideMode, float glideMs, int pitchBendRangeSt) noexcept {
    if (glideMode == GlideMode::Off || glideMs <= 0.1f) {
        currentMidiNote_ = targetMidiNote_;
    } else {
        const double tauSec = std::max(0.0005, static_cast<double>(glideMs) * 0.001 / 3.0);
        const float coeff = static_cast<float>(1.0 - std::exp(-1.0 / (tauSec * sampleRate_)));
        currentMidiNote_ += (targetMidiNote_ - currentMidiNote_) * coeff;
    }

    const float bentNote = currentMidiNote_ + pitchBendNorm_ * static_cast<float>(std::clamp(pitchBendRangeSt, 2, 24));
    return 440.0f * std::pow(2.0f, (bentNote - 69.0f) / 12.0f);
}

float MonoVoiceController::applyKeyTrack(float baseCutoffHz, float keyTrackAmount, float midiNote) noexcept {
    const float kt = std::clamp(keyTrackAmount, 0.0f, 1.0f);
    // Anchored at Ableton C2 = MIDI 48
    return baseCutoffHz * std::pow(2.0f, kt * (midiNote - 48.0f) / 12.0f);
}

// ============================================================================
// AdsrEnvelope
// ============================================================================

void AdsrEnvelope::prepare(double internalSampleRate) noexcept {
    sampleRate_ = std::max(internalSampleRate, 16000.0);
    reset();
}

void AdsrEnvelope::reset() noexcept {
    stage_ = Stage::Idle;
    level_ = 0.0f;
}

void AdsrEnvelope::noteOn() noexcept {
    // Continue smoothly from current level to prevent retrigger clicks
    stage_ = Stage::Attack;
}

void AdsrEnvelope::noteOff() noexcept {
    if (stage_ != Stage::Idle) {
        stage_ = Stage::Release;
    }
}

float AdsrEnvelope::processSample(float attackMs, float decayMs, float sustain, float releaseMs) noexcept {
    const float sus = std::clamp(sustain, 0.0f, 1.0f);

    switch (stage_) {
        case Stage::Idle:
            level_ = 0.0f;
            break;

        case Stage::Attack: {
            const double sec = std::max(0.0005, static_cast<double>(attackMs) * 0.001);
            const float coeff = static_cast<float>(1.0 - std::exp(-3.0 / (sec * sampleRate_)));
            level_ += (1.05f - level_) * coeff;
            if (level_ >= 1.0f) {
                level_ = 1.0f;
                stage_ = Stage::Decay;
            }
            break;
        }

        case Stage::Decay: {
            const double sec = std::max(0.001, static_cast<double>(decayMs) * 0.001);
            const float coeff = static_cast<float>(1.0 - std::exp(-4.5 / (sec * sampleRate_)));
            level_ += (sus - level_) * coeff;
            if (std::abs(level_ - sus) < 1e-4f) {
                level_ = sus;
                stage_ = Stage::Sustain;
            }
            break;
        }

        case Stage::Sustain:
            level_ = sus;
            break;

        case Stage::Release: {
            const double sec = std::max(0.001, static_cast<double>(releaseMs) * 0.001);
            const float coeff = static_cast<float>(1.0 - std::exp(-4.5 / (sec * sampleRate_)));
            level_ += (0.0f - level_) * coeff;
            if (level_ < 1e-4f) {
                level_ = 0.0f;
                stage_ = Stage::Idle;
            }
            break;
        }
    }

    return level_;
}

// ============================================================================
// CurvedLfo
// ============================================================================

double CurvedLfo::beatsPerCycle(LfoRate rate) noexcept {
    switch (rate) {
        case LfoRate::Div1_16: return 0.25;
        case LfoRate::Div1_8T: return 1.0 / 3.0;
        case LfoRate::Div1_8:  return 0.5;
        case LfoRate::Div1_4T: return 2.0 / 3.0;
        case LfoRate::Div1_4:  return 1.0;
        case LfoRate::Div1_2:  return 2.0;
        case LfoRate::Div1_1:  return 4.0;
        case LfoRate::Div2_1:  return 8.0;
        case LfoRate::Div4_1:  return 16.0;
        default:               return 2.0;
    }
}

void CurvedLfo::prepare(double internalSampleRate) noexcept {
    sampleRate_ = std::max(internalSampleRate, 16000.0);
    reset();
}

void CurvedLfo::reset() noexcept {
    phase_    = 0.0;
    finished_ = false;
}

void CurvedLfo::trigger() noexcept {
    phase_    = 0.0;
    finished_ = false;
}

void CurvedLfo::syncToPpq(double ppqPosition, LfoRate rate) noexcept {
    const double beats = beatsPerCycle(rate);
    const double cycles = ppqPosition / beats;
    phase_ = cycles - std::floor(cycles);
    if (phase_ < 0.0) {
        phase_ += 1.0;
    }
    finished_ = false;
}

float CurvedLfo::processSample(double bpm, LfoRate rate, float shape, LfoMode mode) noexcept {
    const double clampedBpm = std::clamp(bpm, 20.0, 300.0);
    const double cycleSec   = (60.0 / clampedBpm) * beatsPerCycle(rate);
    const double inc        = 1.0 / (cycleSec * sampleRate_);

    // Arched dome / tension curve: y in [0, 1]
    const float s = std::max(0.0f, std::sin(kPiF * static_cast<float>(phase_)));
    const float exponent = std::exp(std::clamp(shape, -1.0f, 1.0f) * 2.0f);
    const float value = (mode == LfoMode::Envelope && finished_) ? 0.0f : std::pow(s, exponent);

    if (mode == LfoMode::Envelope) {
        if (!finished_) {
            phase_ += inc;
            if (phase_ >= 1.0) {
                phase_    = 1.0;
                finished_ = true;
            }
        }
    } else {
        phase_ += inc;
        if (phase_ >= 1.0) {
            phase_ -= std::floor(phase_);
        }
    }

    return value;
}

} // namespace deepbass
