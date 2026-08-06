#pragma once

#include <JuceHeader.h>
#include "AllPassFilter.h"

class AllPassPhaseAudioProcessor final : public juce::AudioProcessor
{
public:
    AllPassPhaseAudioProcessor();
    ~AllPassPhaseAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "allpassphase"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Init"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::StringArray getPresetNames() const;
    juce::String getCurrentPresetName() const { return currentPresetName; }
    bool loadPreset (const juce::String& name);
    bool savePreset (const juce::String& name);
    bool renameCurrentPreset (const juce::String& newName);

    juce::AudioProcessorValueTreeState parameters;
    static float qFromKnob (float value);
    static float effectiveQForDisplay (float value);
    static juce::String qToDisplayString (float value);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static int knobToFrequency (float value);
    static juce::File getPresetDirectory();
    static juce::String sanitisePresetName (const juce::String& name);
    static bool isFactoryPreset (const juce::String& name);
    void setupFilters();
    void setupFilters (float frequency, float q, int requestedIterations);
    void ensureWorkBuffers (int samples);

    double currentSampleRate = 44100.0;
    int currentIterations = 25;
    int activeSamplesSinceSilence = 0;
    static constexpr int maxIterations = 50;
    static constexpr int deactivateAfterSamples = 16384;
    static constexpr float noiseFloor = 0.000007f;

    std::array<AllPassFilter, maxIterations> filterL;
    std::array<AllPassFilter, maxIterations> filterR;
    std::vector<float> workLeftA, workLeftB, workRightA, workRightB;
    juce::SmoothedValue<float> smoothedFrequency;
    juce::SmoothedValue<float> smoothedQ;
    juce::String currentPresetName { "Init" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AllPassPhaseAudioProcessor)
};
