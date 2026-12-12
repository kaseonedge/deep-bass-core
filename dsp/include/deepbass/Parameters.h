#pragma once

#include <cstdint>

namespace deepbass {

namespace ParamID {
inline constexpr const char* subLevel          = "sub_level";
inline constexpr const char* subOctave         = "sub_octave";
inline constexpr const char* subRouteMode      = "sub_route_mode";

inline constexpr const char* oscAWave          = "osca_wave";
inline constexpr const char* oscAOctave        = "osca_octave";
inline constexpr const char* oscALevel         = "osca_level";
inline constexpr const char* oscAWarpMode      = "osca_warp_mode";
inline constexpr const char* oscAWarpAmt       = "osca_warp_amt";

inline constexpr const char* oscBWave          = "oscb_wave";
inline constexpr const char* oscBOctave        = "oscb_octave";
inline constexpr const char* oscBFifthEnable   = "oscb_fifth_enable";
inline constexpr const char* oscBBin1Strip     = "oscb_bin1_strip";
inline constexpr const char* oscBUnisonVoices  = "oscb_unison_voices";
inline constexpr const char* oscBUnisonDetune  = "oscb_unison_detune";
inline constexpr const char* oscBUnisonWidth   = "oscb_unison_width";
inline constexpr const char* oscBHpCutoff      = "oscb_hp_cutoff";
inline constexpr const char* oscBLevel         = "oscb_level";

inline constexpr const char* glideMode         = "glide_mode";
inline constexpr const char* glideMs           = "glide_ms";
inline constexpr const char* pitchBendRange    = "pitch_bend_range";

inline constexpr const char* filterType        = "filter_type";
inline constexpr const char* filterCutoff      = "filter_cutoff";
inline constexpr const char* filterRes         = "filter_res";
inline constexpr const char* filterKeytrack    = "filter_keytrack";

inline constexpr const char* erosionAmount     = "erosion_amount";
inline constexpr const char* erosionFreq       = "erosion_freq";
inline constexpr const char* erosionWidth      = "erosion_width";
inline constexpr const char* erosionWide       = "erosion_wide";

inline constexpr const char* presatLpCutoff    = "presat_lp_cutoff";
inline constexpr const char* satMode           = "sat_mode";
inline constexpr const char* satDriveDb        = "sat_drive_db";

inline constexpr const char* ampAttackMs       = "amp_attack_ms";
inline constexpr const char* ampDecayMs        = "amp_decay_ms";
inline constexpr const char* ampSustain        = "amp_sustain";
inline constexpr const char* ampReleaseMs      = "amp_release_ms";

inline constexpr const char* modAttackMs       = "mod_attack_ms";
inline constexpr const char* modDecayMs        = "mod_decay_ms";
inline constexpr const char* modSustain        = "mod_sustain";
inline constexpr const char* modReleaseMs      = "mod_release_ms";

inline constexpr const char* lfo1Rate          = "lfo1_rate";
inline constexpr const char* lfo1Shape         = "lfo1_shape";
inline constexpr const char* lfo1Mode          = "lfo1_mode";

inline constexpr const char* lfo2Rate          = "lfo2_rate";
inline constexpr const char* lfo2Shape         = "lfo2_shape";
inline constexpr const char* lfo2Mode          = "lfo2_mode";

inline constexpr const char* modEnvToFilter    = "mod_env_to_filter";
inline constexpr const char* lfo1ToFilter      = "lfo1_to_filter";
inline constexpr const char* lfo1ToOscBLevel   = "lfo1_to_oscb_level";
inline constexpr const char* lfo2ToPresatLp    = "lfo2_to_presat_lp";
inline constexpr const char* lfo2ToErosion     = "lfo2_to_erosion";

inline constexpr const char* outputGainDb      = "output_gain_db";
} // namespace ParamID

enum class SubRouteMode : int {
    CleanSubBypass = 0,
    JointSubMidGlue = 1
};

enum class Waveform : int {
    Sine = 0,
    Saw = 1,
    Square = 2,
    AnalogBdSin = 3,
    Bins2to6Minimal = 4,
    Bins2to12Reese = 5,
    Count = 6
};

enum class WarpMode : int {
    None = 0,
    FmFromB = 1,
    PhaseDistortion = 2,
    HardSync = 3
};

enum class GlideMode : int {
    Off = 0,
    Legato = 1,
    Always = 2
};

enum class FilterType : int {
    SvfLp12 = 0,
    SvfLp24 = 1,
    SvfHp12 = 2,
    SvfBp12 = 3,
    SvfNotch = 4,
    LadderLp24 = 5
};

enum class SatMode : int {
    Tanh = 0,
    Tube = 1
};

enum class LfoRate : int {
    Div1_16 = 0,
    Div1_8T = 1,
    Div1_8  = 2,
    Div1_4T = 3,
    Div1_4  = 4,
    Div1_2  = 5,
    Div1_1  = 6,
    Div2_1  = 7,
    Div4_1  = 8
};

enum class LfoMode : int {
    Retrig = 0,
    Free = 1,
    Envelope = 2
};

// Plain POD parameter snapshot copied once per block from APVTS atomics (zero heap allocation).
struct ParameterSnapshot {
    float        subLevel         = 0.75f;
    int          subOctave        = 0;
    SubRouteMode subRouteMode     = SubRouteMode::CleanSubBypass;

    Waveform     oscAWave         = Waveform::Saw;
    int          oscAOctave       = -1;
    float        oscALevel        = 0.70f;
    WarpMode     oscAWarpMode     = WarpMode::None;
    float        oscAWarpAmt      = 0.0f;

    Waveform     oscBWave         = Waveform::Bins2to12Reese;
    int          oscBOctave       = 0;
    bool         oscBFifthEnable  = false;
    bool         oscBBin1Strip    = true;
    int          oscBUnisonVoices = 7;
    float        oscBUnisonDetune = 18.0f;
    float        oscBUnisonWidth  = 0.80f;
    float        oscBHpCutoff     = 20.0f;
    float        oscBLevel        = 0.65f;

    GlideMode    glideMode        = GlideMode::Legato;
    float        glideMs          = 45.0f;
    int          pitchBendRange   = 12;

    FilterType   filterType       = FilterType::SvfLp24;
    float        filterCutoff     = 450.0f;
    float        filterRes        = 0.15f;
    float        filterKeytrack   = 0.50f;

    float        erosionAmount    = 0.0f;
    float        erosionFreq      = 2620.0f;
    float        erosionWidth     = 2.26f;
    bool         erosionWide      = true;

    float        presatLpCutoff   = 18000.0f;
    SatMode      satMode          = SatMode::Tube;
    float        satDriveDb       = 6.0f;

    float        ampAttackMs      = 5.0f;
    float        ampDecayMs       = 250.0f;
    float        ampSustain       = 0.90f;
    float        ampReleaseMs     = 60.0f;

    float        modAttackMs      = 2.0f;
    float        modDecayMs       = 220.0f;
    float        modSustain       = 0.0f;
    float        modReleaseMs     = 80.0f;

    LfoRate      lfo1Rate         = LfoRate::Div1_2;
    float        lfo1Shape        = 0.0f;
    LfoMode      lfo1Mode         = LfoMode::Retrig;

    LfoRate      lfo2Rate         = LfoRate::Div1_8;
    float        lfo2Shape        = 0.0f;
    LfoMode      lfo2Mode         = LfoMode::Retrig;

    float        modEnvToFilter   = 0.0f;
    float        lfo1ToFilter     = 0.0f;
    float        lfo1ToOscBLevel  = 0.0f;
    float        lfo2ToPresatLp   = 0.0f;
    float        lfo2ToErosion    = 0.0f;

    float        outputGainDb     = 0.0f;
};

} // namespace deepbass
