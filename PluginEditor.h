#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class AllPassPhaseLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    AllPassPhaseLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    juce::Font getLabelFont (juce::Label&) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
};

class AllPassPhaseAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit AllPassPhaseAudioProcessorEditor (AllPassPhaseAudioProcessor&);
    ~AllPassPhaseAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void refreshPresetList();
    void stylePresetDialog (juce::AlertWindow&);
    void layoutPresetDialogContents (juce::AlertWindow&);
    void promptToSavePreset();
    void promptToRenamePreset();
    void stepPreset (int direction);

    class PhaseField final : public juce::Component
    {
    public:
        explicit PhaseField (AllPassPhaseAudioProcessor&);
        void updateVisuals();
        void paint (juce::Graphics&) override;

    private:
        AllPassPhaseAudioProcessor& processor;
        float visualFrequency = 0.3675f;
        float visualQ = 0.5f;
        float phaseDisplayQ = 0.5f;
        float visualPasses = 25.0f;
        float phaseDisplayPasses = 25.0f;
        float phaseEntryProgress = 1.0f;
        float previousTargetPasses = 25.0f;
        float pendingPhasePasses = 25.0f;
        float phaseEntryStartPasses = 0.0f;
        bool phaseEntryAnimationActive = false;
        bool visualsInitialised = false;
    };

    class ParameterKnob final : public juce::Component
    {
    public:
        ParameterKnob (juce::AudioProcessorValueTreeState&, const juce::String& parameterID,
                       const juce::String& title, const juce::String& hint);

        void paint (juce::Graphics&) override;
        void resized() override;

        juce::Slider slider;

    private:
        juce::Label titleLabel;
        juce::Label valueLabel;
        juce::Label hintLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParameterKnob)
    };

    void timerCallback() override;
    static int frequencyFromKnob (float value);

    AllPassPhaseAudioProcessor& audioProcessor;
    AllPassPhaseLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltipWindow;
    PhaseField phaseField;
    ParameterKnob frequencyKnob;
    ParameterKnob qKnob;
    ParameterKnob intensityKnob;
    ParameterKnob mixKnob;
    juce::Label brandLabel;
    juce::Label subtitleLabel;
    juce::ImageComponent logoComponent;
    juce::Label versionLabel;
    juce::ComboBox presetBox;
    juce::TextButton previousPresetButton { "<" };
    juce::TextButton nextPresetButton { ">" };
    juce::TextButton savePresetButton { "Save" };
    juce::TextButton renamePresetButton { "Rename" };
    bool updatingPresetList = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AllPassPhaseAudioProcessorEditor)
};
