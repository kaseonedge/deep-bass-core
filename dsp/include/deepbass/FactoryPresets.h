#pragma once

#include "Parameters.h"

#include <array>

namespace deepbass {

struct FactoryPreset {
    const char* name;
    const char* archetype;
    ParameterSnapshot params;
};

inline std::array<FactoryPreset, 6> makeFactoryPresets() {
    // 1. LiquidDnBReese — Classic Serum / Liquid DnB Reese (Calibre / MOONBOY / DNB Academy)
    ParameterSnapshot liquidReese{};
    liquidReese.subRouteMode     = SubRouteMode::CleanSubBypass;
    liquidReese.subLevel         = 0.80f;
    liquidReese.oscAWave         = Waveform::Saw;
    liquidReese.oscAOctave       = -1;
    liquidReese.oscALevel        = 0.55f;
    liquidReese.oscBWave         = Waveform::Bins2to12Reese;
    liquidReese.oscBOctave       = 0;
    liquidReese.oscBBin1Strip    = true;
    liquidReese.oscBUnisonVoices = 7;
    liquidReese.oscBUnisonDetune = 20.0f;
    liquidReese.oscBUnisonWidth  = 0.85f;
    liquidReese.oscBLevel        = 0.70f;
    liquidReese.glideMode        = GlideMode::Always;
    liquidReese.glideMs          = 75.0f;
    liquidReese.filterType       = FilterType::SvfLp24;
    liquidReese.filterCutoff     = 320.0f;
    liquidReese.filterRes        = 0.18f;
    liquidReese.filterKeytrack   = 0.75f;
    liquidReese.satMode          = SatMode::Tanh;
    liquidReese.satDriveDb       = 5.0f;

    // 2. MinimalDeepBass — Serum / Minimal DnB Roller (Screamarts / DNB Academy #4)
    ParameterSnapshot minimalBass{};
    minimalBass.subRouteMode     = SubRouteMode::JointSubMidGlue;
    minimalBass.subLevel         = 0.75f;
    minimalBass.oscAWave         = Waveform::Bins2to6Minimal;
    minimalBass.oscAOctave       = -2;
    minimalBass.oscALevel        = 0.75f;
    minimalBass.oscBWave         = Waveform::Sine;
    minimalBass.oscBOctave       = -1;
    minimalBass.oscBFifthEnable  = true;
    minimalBass.oscBBin1Strip    = false;
    minimalBass.oscBUnisonVoices = 5;
    minimalBass.oscBUnisonDetune = 14.0f;
    minimalBass.oscBHpCutoff     = 180.0f;
    minimalBass.oscBLevel        = 0.45f;
    minimalBass.glideMode        = GlideMode::Always;
    minimalBass.glideMs          = 35.0f;
    minimalBass.filterType       = FilterType::SvfLp24;
    minimalBass.filterCutoff     = 900.0f;
    minimalBass.erosionAmount    = 0.36f;
    minimalBass.erosionFreq      = 2620.0f;
    minimalBass.erosionWidth     = 2.26f;
    minimalBass.erosionWide      = true;
    minimalBass.presatLpCutoff   = 1200.0f;
    minimalBass.lfo2Rate         = LfoRate::Div1_8;
    minimalBass.lfo2ToPresatLp   = 2.2f;
    minimalBass.satMode          = SatMode::Tube;
    minimalBass.satDriveDb       = 6.3f;

    // 3. DarkDubstepWub — Serum 2 / Dark Dubstep Wub (Dripment #3)
    ParameterSnapshot dubstepWub{};
    dubstepWub.subRouteMode      = SubRouteMode::JointSubMidGlue;
    dubstepWub.subLevel          = 0.80f;
    dubstepWub.oscAWave          = Waveform::Sine;
    dubstepWub.oscAOctave        = -1;
    dubstepWub.oscALevel         = 0.75f;
    dubstepWub.oscAWarpMode      = WarpMode::PhaseDistortion;
    dubstepWub.oscAWarpAmt       = 0.43f;
    dubstepWub.oscBWave          = Waveform::Sine;
    dubstepWub.oscBOctave        = 0;
    dubstepWub.oscBBin1Strip     = false;
    dubstepWub.oscBUnisonVoices  = 1;
    dubstepWub.oscBLevel         = 0.35f;
    dubstepWub.filterType        = FilterType::SvfLp12;
    dubstepWub.filterCutoff      = 65.0f;
    dubstepWub.filterRes         = 0.25f;
    dubstepWub.lfo1Rate          = LfoRate::Div1_8T;
    dubstepWub.lfo1Shape         = -0.35f;
    dubstepWub.lfo1Mode          = LfoMode::Retrig;
    dubstepWub.lfo1ToFilter      = 4.2f;
    dubstepWub.satMode           = SatMode::Tube;
    dubstepWub.satDriveDb        = 12.0f;

    // 4. DeepHouseFMPluck — Vital / Selected Deep House FM Pluck (Sam Smyers #6)
    ParameterSnapshot houseFmPluck{};
    houseFmPluck.subRouteMode     = SubRouteMode::CleanSubBypass;
    houseFmPluck.subLevel         = 0.65f;
    houseFmPluck.oscAWave         = Waveform::Sine;
    houseFmPluck.oscAOctave       = -2;
    houseFmPluck.oscALevel        = 0.85f;
    houseFmPluck.oscAWarpMode     = WarpMode::FmFromB;
    houseFmPluck.oscAWarpAmt      = 0.62f;
    houseFmPluck.oscBWave         = Waveform::AnalogBdSin;
    houseFmPluck.oscBOctave       = 0;
    houseFmPluck.oscBBin1Strip    = false;
    houseFmPluck.oscBUnisonVoices = 1;
    houseFmPluck.oscBLevel        = 0.0f; // silent FM modulator
    houseFmPluck.glideMode        = GlideMode::Off;
    houseFmPluck.filterType       = FilterType::SvfLp24;
    houseFmPluck.filterCutoff     = 140.0f;
    houseFmPluck.filterRes        = 0.12f;
    houseFmPluck.ampAttackMs      = 2.0f;
    houseFmPluck.ampDecayMs       = 220.0f;
    houseFmPluck.ampSustain       = 0.35f;
    houseFmPluck.ampReleaseMs     = 50.0f;
    houseFmPluck.modAttackMs      = 1.0f;
    houseFmPluck.modDecayMs       = 180.0f;
    houseFmPluck.modSustain       = 0.0f;
    houseFmPluck.modEnvToFilter   = 4.5f;
    houseFmPluck.satMode          = SatMode::Tanh;
    houseFmPluck.satDriveDb       = 3.0f;

    // 5. DeepHouseResoSub — Vital / Serum Resonant Sub (Sam Smyers #6)
    ParameterSnapshot houseResoSub{};
    houseResoSub.subRouteMode     = SubRouteMode::JointSubMidGlue;
    houseResoSub.subLevel         = 0.40f;
    houseResoSub.oscAWave         = Waveform::Square;
    houseResoSub.oscAOctave       = -2;
    houseResoSub.oscALevel        = 0.70f;
    houseResoSub.oscBWave         = Waveform::Saw;
    houseResoSub.oscBOctave       = -1;
    houseResoSub.oscBBin1Strip    = false;
    houseResoSub.oscBUnisonVoices = 1;
    houseResoSub.oscBLevel        = 0.50f;
    houseResoSub.glideMode        = GlideMode::Legato;
    houseResoSub.filterType       = FilterType::LadderLp24;
    houseResoSub.filterCutoff     = 135.0f;
    houseResoSub.filterRes        = 0.65f;
    houseResoSub.satMode          = SatMode::Tanh;
    houseResoSub.satDriveDb       = 4.0f;

    // 6. NeuroNotchReese — Massive XL / Neuro Talking Reese (r/dnbproduction)
    ParameterSnapshot neuroNotch{};
    neuroNotch.subRouteMode       = SubRouteMode::CleanSubBypass;
    neuroNotch.subLevel           = 0.80f;
    neuroNotch.oscAWave           = Waveform::Saw;
    neuroNotch.oscAOctave         = -1;
    neuroNotch.oscALevel          = 0.55f;
    neuroNotch.oscBWave           = Waveform::Saw;
    neuroNotch.oscBOctave         = -1;
    neuroNotch.oscBBin1Strip      = true;
    neuroNotch.oscBUnisonVoices   = 16;
    neuroNotch.oscBUnisonDetune   = 28.0f;
    neuroNotch.oscBUnisonWidth    = 0.90f;
    neuroNotch.oscBLevel          = 0.75f;
    neuroNotch.glideMode          = GlideMode::Always;
    neuroNotch.glideMs            = 60.0f;
    neuroNotch.filterType         = FilterType::SvfNotch;
    neuroNotch.filterCutoff       = 480.0f;
    neuroNotch.filterRes          = 0.55f;
    neuroNotch.lfo1Rate           = LfoRate::Div1_2;
    neuroNotch.lfo1ToFilter       = 2.8f;
    neuroNotch.erosionAmount      = 0.22f;
    neuroNotch.satMode            = SatMode::Tube;
    neuroNotch.satDriveDb         = 11.0f;

    return {{
        {"LiquidDnBReese",   "Serum / Liquid DnB Reese",      liquidReese},
        {"MinimalDeepBass",  "Serum / Minimal DnB Roller",    minimalBass},
        {"DarkDubstepWub",   "Serum 2 / Dark Dubstep Wub",    dubstepWub},
        {"DeepHouseFMPluck", "Vital / Deep House FM Pluck",   houseFmPluck},
        {"DeepHouseResoSub", "Vital / Resonant Deep Sub",     houseResoSub},
        {"NeuroNotchReese",  "Massive XL / Neuro Notch Reese", neuroNotch}
    }};
}

} // namespace deepbass
