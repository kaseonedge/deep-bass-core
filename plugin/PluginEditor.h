#pragma once

#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

namespace deepbass {

class DeepBassEditor : public juce::AudioProcessorEditor {
public:
    explicit DeepBassEditor(DeepBassProcessor& processor);
    ~DeepBassEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct RotaryControl {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct ChoiceControl {
        juce::ComboBox box;
        juce::Label    label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };

    struct ToggleControl {
        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };

    RotaryControl& addRotary(const char* paramId, const juce::String& title);
    ChoiceControl& addChoice(const char* paramId, const juce::String& title);
    ToggleControl& addToggle(const char* paramId, const juce::String& title);

    DeepBassProcessor& processor_;
    juce::ComboBox presetBox_;
    juce::Label    titleLabel_;

    std::vector<std::unique_ptr<RotaryControl>> rotaries_;
    std::vector<std::unique_ptr<ChoiceControl>> choices_;
    std::vector<std::unique_ptr<ToggleControl>> toggles_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeepBassEditor)
};

} // namespace deepbass
