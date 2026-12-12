#pragma once

#include "Parameters.h"

#include <array>

namespace deepbass {

// Fixed-capacity 16-note last-note-priority monophonic voice controller (zero heap allocation).
// Handles Off/Legato/Always portamento glide, pitch bend, CC64 sustain, and C2=MIDI 48 key tracking.
class MonoVoiceController {
public:
    static constexpr int kMaxHeldNotes = 16;

    void prepare(double internalSampleRate) noexcept;
    void reset() noexcept;

    // Returns true if this note-on should trigger envelopes / reset sub phase (i.e. fresh non-legato attack).
    bool noteOn(int midiNote, float velocity, GlideMode glideMode) noexcept;
    // Returns true if voice should enter release (no held or sustained notes remain).
    bool noteOff(int midiNote) noexcept;
    void setSustainPedal(bool down) noexcept;
    void allNotesOff() noexcept;
    void setPitchBendNormalized(float bendMinus1To1) noexcept;

    // Advance portamento by 1 internal sample and return current frequency in Hz.
    [[nodiscard]] float processPitchHz(GlideMode glideMode, float glideMs, int pitchBendRangeSt) noexcept;
    [[nodiscard]] float currentMidiNote() const noexcept { return currentMidiNote_; }
    [[nodiscard]] bool isGateOpen() const noexcept { return gateOpen_; }

    // Filter key tracking anchored at Ableton C2 = MIDI 48.
    [[nodiscard]] static float applyKeyTrack(float baseCutoffHz, float keyTrackAmount, float midiNote) noexcept;

private:
    double sampleRate_ = 96000.0;
    std::array<int, kMaxHeldNotes> noteStack_{};
    int stackSize_ = 0;

    bool sustainDown_      = false;
    bool gateOpen_         = false;
    bool hasPlayedNote_    = false;
    float targetMidiNote_  = 36.0f;
    float currentMidiNote_ = 36.0f;
    float pitchBendNorm_   = 0.0f;
};

// Exponential ADSR envelope; non-legato note-on starts from current level to prevent clicks.
class AdsrEnvelope {
public:
    void prepare(double internalSampleRate) noexcept;
    void reset() noexcept;

    void noteOn() noexcept;
    void noteOff() noexcept;

    [[nodiscard]] float processSample(float attackMs, float decayMs, float sustain, float releaseMs) noexcept;
    [[nodiscard]] bool isActive() const noexcept { return stage_ != Stage::Idle; }

private:
    enum class Stage { Idle, Attack, Decay, Sustain, Release };

    double sampleRate_ = 96000.0;
    Stage stage_       = Stage::Idle;
    float level_       = 0.0f;
};

// Tempo-synced curved LFO supporting Retrig, Free (PPQ-locked), and Envelope (one-shot) modes.
class CurvedLfo {
public:
    void prepare(double internalSampleRate) noexcept;
    void reset() noexcept;

    void trigger() noexcept;
    void syncToPpq(double ppqPosition, LfoRate rate) noexcept;

    [[nodiscard]] float processSample(double bpm, LfoRate rate, float shape, LfoMode mode) noexcept;

    [[nodiscard]] static double beatsPerCycle(LfoRate rate) noexcept;

private:
    double sampleRate_ = 96000.0;
    double phase_      = 0.0;
    bool   finished_   = false;
};

} // namespace deepbass
