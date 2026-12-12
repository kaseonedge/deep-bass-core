#include "PluginEditor.h"

namespace deepbass {

DeepBassEditor::DeepBassEditor(DeepBassProcessor& p)
    : AudioProcessorEditor(&p), processor_(p) {
    titleLabel_.setText("DEEP BASS CORE", juce::dontSendNotification);
    titleLabel_.setFont(juce::FontOptions(18.0f, juce::Font::bold));
    titleLabel_.setColour(juce::Label::textColourId, juce::Colour(0xffeceff4));
    addAndMakeVisible(titleLabel_);

    for (int i = 0; i < processor_.getNumPrograms(); ++i) {
        presetBox_.addItem(processor_.getProgramName(i), i + 1);
    }
    presetBox_.setSelectedId(processor_.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox_.onChange = [this]() {
        const int idx = presetBox_.getSelectedId() - 1;
        if (idx >= 0) {
            processor_.loadFactoryPreset(idx);
        }
    };
    addAndMakeVisible(presetBox_);

    // Strip 1: Sub & Oscillators (key controls)
    addRotary(ParamID::subLevel, "Sub Lvl");
    addChoice(ParamID::subRouteMode, "Sub Route");
    addChoice(ParamID::oscAWave, "Osc A Wave");
    addRotary(ParamID::oscALevel, "Osc A Lvl");
    addChoice(ParamID::oscAWarpMode, "Warp");
    addRotary(ParamID::oscAWarpAmt, "Warp Amt");
    addChoice(ParamID::oscBWave, "Osc B Wave");
    addRotary(ParamID::oscBLevel, "Osc B Lvl");
    addRotary(ParamID::oscBUnisonVoices, "Unison");
    addRotary(ParamID::oscBUnisonDetune, "Detune");
    addToggle(ParamID::oscBBin1Strip, "Bin-1 Strip");
    addToggle(ParamID::oscBFifthEnable, "+5th");

    // Strip 2: Filter & Glide
    addChoice(ParamID::filterType, "Filter");
    addRotary(ParamID::filterCutoff, "Cutoff");
    addRotary(ParamID::filterRes, "Res");
    addRotary(ParamID::filterKeytrack, "KeyTrack");
    addChoice(ParamID::glideMode, "Glide");
    addRotary(ParamID::glideMs, "Glide ms");

    // Strip 3: Erosion & ADAA Saturation
    addRotary(ParamID::erosionAmount, "Erosion");
    addRotary(ParamID::erosionFreq, "Eros Freq");
    addRotary(ParamID::presatLpCutoff, "Pre-Sat LP");
    addChoice(ParamID::satMode, "Sat Mode");
    addRotary(ParamID::satDriveDb, "Drive dB");
    addRotary(ParamID::outputGainDb, "Out dB");

    // Strip 4: Modulation
    addChoice(ParamID::lfo1Rate, "LFO1 Rate");
    addRotary(ParamID::lfo1ToFilter, "LFO1->Filt");
    addRotary(ParamID::lfo1ToOscBLevel, "LFO1->OscB");
    addChoice(ParamID::lfo2Rate, "LFO2 Rate");
    addRotary(ParamID::lfo2ToPresatLp, "LFO2->PreLP");
    addRotary(ParamID::modEnvToFilter, "Env->Filt");

    setSize(800, 520);
}

DeepBassEditor::RotaryControl& DeepBassEditor::addRotary(const char* paramId, const juce::String& title) {
    auto ctrl = std::make_unique<RotaryControl>();
    ctrl->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    ctrl->slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 16);
    ctrl->label.setText(title, juce::dontSendNotification);
    ctrl->label.setJustificationType(juce::Justification::centred);
    ctrl->label.setFont(juce::FontOptions(11.5f));
    ctrl->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts, paramId, ctrl->slider
    );
    addAndMakeVisible(ctrl->slider);
    addAndMakeVisible(ctrl->label);
    rotaries_.push_back(std::move(ctrl));
    return *rotaries_.back();
}

DeepBassEditor::ChoiceControl& DeepBassEditor::addChoice(const char* paramId, const juce::String& title) {
    auto ctrl = std::make_unique<ChoiceControl>();
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(processor_.apvts.getParameter(paramId))) {
        for (int i = 0; i < p->choices.size(); ++i) {
            ctrl->box.addItem(p->choices[i], i + 1);
        }
    }
    ctrl->label.setText(title, juce::dontSendNotification);
    ctrl->label.setJustificationType(juce::Justification::centredLeft);
    ctrl->label.setFont(juce::FontOptions(11.5f));
    ctrl->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor_.apvts, paramId, ctrl->box
    );
    addAndMakeVisible(ctrl->box);
    addAndMakeVisible(ctrl->label);
    choices_.push_back(std::move(ctrl));
    return *choices_.back();
}

DeepBassEditor::ToggleControl& DeepBassEditor::addToggle(const char* paramId, const juce::String& title) {
    auto ctrl = std::make_unique<ToggleControl>();
    ctrl->button.setButtonText(title);
    ctrl->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor_.apvts, paramId, ctrl->button
    );
    addAndMakeVisible(ctrl->button);
    toggles_.push_back(std::move(ctrl));
    return *toggles_.back();
}

void DeepBassEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff14171d));

    g.setColour(juce::Colour(0xff1f242f));
    g.fillRoundedRectangle(12.0f, 48.0f, 776.0f, 110.0f, 6.0f);
    g.fillRoundedRectangle(12.0f, 166.0f, 776.0f, 108.0f, 6.0f);
    g.fillRoundedRectangle(12.0f, 282.0f, 776.0f, 108.0f, 6.0f);
    g.fillRoundedRectangle(12.0f, 398.0f, 776.0f, 108.0f, 6.0f);
}

void DeepBassEditor::resized() {
    titleLabel_.setBounds(18, 10, 260, 28);
    presetBox_.setBounds(540, 12, 244, 24);

    // Simple deterministic grid placement across the 4 horizontal strips
    auto placeRotary = [&](std::size_t idx, int x, int y) {
        rotaries_[idx]->label.setBounds(x, y, 76, 16);
        rotaries_[idx]->slider.setBounds(x, y + 16, 76, 78);
    };
    auto placeChoice = [&](std::size_t idx, int x, int y, int w) {
        choices_[idx]->label.setBounds(x, y, w, 16);
        choices_[idx]->box.setBounds(x, y + 18, w, 24);
    };

    // Strip 1 (y = 54): Sub & Oscillators
    placeRotary(0, 20, 56);          // Sub Lvl
    placeChoice(0, 102, 56, 126);    // Sub Route
    placeChoice(1, 102, 104, 126);   // Osc A Wave
    placeRotary(1, 236, 56);         // Osc A Lvl
    placeChoice(2, 318, 56, 110);    // Warp
    placeRotary(2, 334, 96);         // Warp Amt (compact)
    rotaries_[2]->slider.setBounds(334, 112, 76, 44);
    placeChoice(3, 438, 56, 120);    // Osc B Wave
    placeRotary(3, 564, 56);         // Osc B Lvl
    placeRotary(4, 642, 56);         // Unison
    placeRotary(5, 712, 56);         // Detune
    toggles_[0]->button.setBounds(438, 108, 96, 24);  // Bin-1 Strip
    toggles_[1]->button.setBounds(438, 132, 80, 24);  // +5th

    // Strip 2 (y = 172): Filter & Glide
    placeChoice(4, 24, 186, 130);    // Filter Type
    placeRotary(6, 174, 174);        // Cutoff
    placeRotary(7, 266, 174);        // Res
    placeRotary(8, 358, 174);        // KeyTrack
    placeChoice(5, 470, 186, 120);   // Glide Mode
    placeRotary(9, 616, 174);        // Glide ms

    // Strip 3 (y = 288): Erosion & ADAA Saturation
    placeRotary(10, 24, 290);        // Erosion
    placeRotary(11, 116, 290);       // Eros Freq
    placeRotary(12, 208, 290);       // Pre-Sat LP
    placeChoice(6, 314, 304, 110);   // Sat Mode
    placeRotary(13, 456, 290);       // Drive dB
    placeRotary(14, 680, 290);       // Out dB

    // Strip 4 (y = 404): Modulation
    placeChoice(7, 24, 420, 100);    // LFO1 Rate
    placeRotary(15, 140, 406);       // LFO1->Filt
    placeRotary(16, 232, 406);       // LFO1->OscB
    placeChoice(8, 344, 420, 100);   // LFO2 Rate
    placeRotary(17, 460, 406);       // LFO2->PreLP
    placeRotary(18, 560, 406);       // Env->Filt
}

} // namespace deepbass
