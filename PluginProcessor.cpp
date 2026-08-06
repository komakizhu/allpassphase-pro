#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr juce::uint32 stateVersion = 2;
    constexpr auto frequencyId = "frequency";
    constexpr auto qId = "q";
    constexpr auto intensityId = "intensity";
    constexpr auto mixId = "mix";

    struct FactoryPreset
    {
        const char* name;
        float frequency;
        float q;
        float passes;
        float mix;
    };

    constexpr FactoryPreset factoryPresets[]
    {
        { "Init",             0.5131f, 0.50f, 0.50f, 1.00f },
        { "Warm Bass",        0.10f,   0.30f, 0.18f, 0.75f },
        { "Drum Softener",    0.32f,   0.42f, 0.30f, 0.65f },
        { "Wide Dispersion",  0.47f,   0.16f, 0.22f, 0.80f },
        { "Focused Phase",    0.55f,   0.82f, 0.34f, 0.90f }
    };
}

AllPassPhaseAudioProcessor::AllPassPhaseAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AllPassPhaseAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        frequencyId, "Frequency",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0001f), 0.5131f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("Hz")
            .withStringFromValueFunction ([] (float value, int) {
                return juce::String (knobToFrequency (value)) + " Hz";
            })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        qId, "Q", juce::NormalisableRange<float> (0.0f, 1.0f, 0.0001f), 0.5f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int) {
                return qToDisplayString (value);
            })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        intensityId, "Intensity", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("iterations")
            .withStringFromValueFunction ([] (float value, int) {
                return value <= 0.0f ? "BYPASS" : juce::String (juce::roundToInt (value * maxIterations));
            })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        mixId, "Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("%")
            .withStringFromValueFunction ([] (float value, int) {
                return juce::String (juce::roundToInt (value * 100.0f)) + "%";
            })));

    return layout;
}

int AllPassPhaseAudioProcessor::knobToFrequency (float value)
{
    return juce::jmax (1, juce::roundToInt (std::floor (std::exp ((16.0f + value * 100.0f * 1.20103f)
                                                                  * std::log (1.059f)) * 8.17742f)));
}

float AllPassPhaseAudioProcessor::qFromKnob (float value)
{
    // Match the original plug-in: the normalised Q control is multiplied by
    // sqrt(2) before it reaches the all-pass filter.
    return juce::jlimit (0.0f, 1.0f, value) * std::sqrt (2.0f);
}

float AllPassPhaseAudioProcessor::effectiveQForDisplay (float value)
{
    // AllPassFilter::setup() uses this same floor to keep the coefficient
    // calculation finite. This helper is display-only; qFromKnob() remains
    // unchanged so the audio parameter and smoothing path are untouched.
    return juce::jmax (0.001f, qFromKnob (value));
}

juce::String AllPassPhaseAudioProcessor::qToDisplayString (float value)
{
    const auto effectiveQ = effectiveQForDisplay (value);
    return juce::String (effectiveQ, effectiveQ < 0.01f ? 3 : 2);
}

juce::File AllPassPhaseAudioProcessor::getPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("allpassphase")
        .getChildFile ("Presets");
}

juce::String AllPassPhaseAudioProcessor::sanitisePresetName (const juce::String& name)
{
    auto clean = juce::File::createLegalFileName (name.trim()).substring (0, 48);
    return clean.isNotEmpty() ? clean : "Preset";
}

bool AllPassPhaseAudioProcessor::isFactoryPreset (const juce::String& name)
{
    for (const auto& preset : factoryPresets)
        if (name == preset.name)
            return true;
    return false;
}

juce::StringArray AllPassPhaseAudioProcessor::getPresetNames() const
{
    juce::StringArray names;
    for (const auto& preset : factoryPresets)
        names.add (preset.name);

    const auto directory = getPresetDirectory();
    if (directory.isDirectory())
    {
        juce::Array<juce::File> files;
        directory.findChildFiles (files, juce::File::findFiles, false, "*.xml");
        for (const auto& file : files)
            names.addIfNotAlreadyThere (file.getFileNameWithoutExtension());
    }

    return names;
}

bool AllPassPhaseAudioProcessor::loadPreset (const juce::String& name)
{
    const auto cleanName = sanitisePresetName (name);

    for (const auto& preset : factoryPresets)
    {
        if (cleanName == preset.name)
        {
            parameters.getParameter (frequencyId)->setValueNotifyingHost (preset.frequency);
            parameters.getParameter (qId)->setValueNotifyingHost (preset.q);
            parameters.getParameter (intensityId)->setValueNotifyingHost (preset.passes);
            parameters.getParameter (mixId)->setValueNotifyingHost (preset.mix);
            currentPresetName = preset.name;
            return true;
        }
    }

    const auto file = getPresetDirectory().getChildFile (cleanName + ".xml");
    if (! file.existsAsFile())
        return false;

    juce::XmlDocument document (file);
    if (auto xml = document.getDocumentElement())
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (state.isValid() && state.hasType (parameters.state.getType()))
        {
            parameters.replaceState (state);
            currentPresetName = cleanName;
            return true;
        }
    }

    return false;
}

bool AllPassPhaseAudioProcessor::savePreset (const juce::String& name)
{
    const auto cleanName = sanitisePresetName (name);
    if (isFactoryPreset (cleanName))
        return false;

    const auto directory = getPresetDirectory();
    if (! directory.createDirectory().wasOk())
        return false;

    auto state = parameters.copyState();
    state.setProperty ("stateVersion", static_cast<int> (stateVersion), nullptr);
    state.setProperty ("presetName", cleanName, nullptr);
    if (auto xml = state.createXml())
    {
        if (xml->writeTo (directory.getChildFile (cleanName + ".xml")))
        {
            currentPresetName = cleanName;
            return true;
        }
    }

    return false;
}

bool AllPassPhaseAudioProcessor::renameCurrentPreset (const juce::String& newName)
{
    const auto cleanName = sanitisePresetName (newName);
    if (isFactoryPreset (cleanName))
        return false;

    const auto directory = getPresetDirectory();
    if (! directory.createDirectory().wasOk())
        return false;

    const auto destination = directory.getChildFile (cleanName + ".xml");
    if (destination.existsAsFile())
        return false;

    if (isFactoryPreset (currentPresetName))
        return savePreset (cleanName);

    const auto source = directory.getChildFile (sanitisePresetName (currentPresetName) + ".xml");
    if (source.existsAsFile() && source.moveFileTo (destination))
    {
        currentPresetName = cleanName;
        return true;
    }

    return savePreset (cleanName);
}

void AllPassPhaseAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    ensureWorkBuffers (samplesPerBlock);
    activeSamplesSinceSilence = 0;

    const auto initialFrequency = static_cast<float> (knobToFrequency (parameters.getRawParameterValue (frequencyId)->load()));
    const auto initialQ = qFromKnob (parameters.getRawParameterValue (qId)->load());
    smoothedFrequency.reset (sampleRate, 0.02);
    smoothedQ.reset (sampleRate, 0.02);
    smoothedFrequency.setCurrentAndTargetValue (initialFrequency);
    smoothedQ.setCurrentAndTargetValue (initialQ);
    setupFilters();
}

void AllPassPhaseAudioProcessor::releaseResources()
{
    workLeftA.clear();
    workLeftB.clear();
    workRightA.clear();
    workRightB.clear();
}

bool AllPassPhaseAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainInput = layouts.getChannelSet (true, 0);
    const auto& mainOutput = layouts.getChannelSet (false, 0);
    return mainInput == juce::AudioChannelSet::stereo()
        && mainOutput == juce::AudioChannelSet::stereo();
}

void AllPassPhaseAudioProcessor::ensureWorkBuffers (int samples)
{
    if (samples <= static_cast<int> (workLeftA.size()))
        return;

    workLeftA.resize (static_cast<size_t> (samples));
    workLeftB.resize (static_cast<size_t> (samples));
    workRightA.resize (static_cast<size_t> (samples));
    workRightB.resize (static_cast<size_t> (samples));
}

void AllPassPhaseAudioProcessor::setupFilters()
{
    const auto frequency = static_cast<float> (knobToFrequency (parameters.getRawParameterValue (frequencyId)->load()));
    const auto q = qFromKnob (parameters.getRawParameterValue (qId)->load());
    const auto requestedIterations = juce::jlimit (0, maxIterations,
                                                   juce::roundToInt (parameters.getRawParameterValue (intensityId)->load()
                                                                    * maxIterations));

    setupFilters (frequency, q, requestedIterations);
}

void AllPassPhaseAudioProcessor::setupFilters (float frequency, float q, int requestedIterations)
{
    const auto previousIterations = currentIterations;

    filterL[0].setup (frequency, static_cast<float> (currentSampleRate), q);
    filterR[0].setup (frequency, static_cast<float> (currentSampleRate), q);

    for (int i = 1; i < maxIterations; ++i)
    {
        filterL[static_cast<size_t> (i)].copyCoefficientsFrom (filterL[0]);
        filterR[static_cast<size_t> (i)].copyCoefficientsFrom (filterR[0]);
    }

    // A stage that was bypassed did not receive the current signal. Clear it
    // before putting it back into the cascade, otherwise Intensity can resurrect
    // stale state and create an audible discontinuity.
    if (requestedIterations > previousIterations)
    {
        for (int i = juce::jmax (0, previousIterations); i < requestedIterations; ++i)
        {
            filterL[static_cast<size_t> (i)].zeroBuffers();
            filterR[static_cast<size_t> (i)].zeroBuffers();
        }
    }

    currentIterations = requestedIterations;
}

void AllPassPhaseAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto targetFrequency = static_cast<float> (knobToFrequency (parameters.getRawParameterValue (frequencyId)->load()));
    const auto targetQ = qFromKnob (parameters.getRawParameterValue (qId)->load());
    const auto iterations = juce::jlimit (0, maxIterations,
                                          juce::roundToInt (parameters.getRawParameterValue (intensityId)->load()
                                                           * maxIterations));
    const auto mix = juce::jlimit (0.0f, 1.0f, parameters.getRawParameterValue (mixId)->load());
    const auto numSamples = buffer.getNumSamples();

    if (numSamples == 0)
        return;

    smoothedFrequency.setTargetValue (targetFrequency);
    smoothedQ.setTargetValue (targetQ);
    const auto frequency = smoothedFrequency.skip (numSamples);
    const auto q = smoothedQ.skip (numSamples);

    if (iterations != currentIterations
        || std::abs (filterL[0].getFreq() - frequency) > 0.01f
        || std::abs (filterL[0].getQ() - q) > 0.0001f)
    {
        setupFilters (frequency, q, iterations);
    }

    const auto* inputLeft = buffer.getReadPointer (0);
    const auto* inputRight = buffer.getReadPointer (1);
    auto* outputLeft = buffer.getWritePointer (0);
    auto* outputRight = buffer.getWritePointer (1);

    bool hasSignal = false;
    for (int i = 0; i < numSamples; ++i)
        hasSignal = hasSignal || std::abs (inputLeft[i]) >= noiseFloor || std::abs (inputRight[i]) >= noiseFloor;

    activeSamplesSinceSilence = hasSignal ? 0 : juce::jmin (deactivateAfterSamples,
                                                            activeSamplesSinceSilence + numSamples);

    const bool bypassFilter = iterations == 0 || mix <= 0.0f || activeSamplesSinceSilence >= deactivateAfterSamples;

    if (! bypassFilter)
    {
        ensureWorkBuffers (numSamples);
        std::copy (inputLeft, inputLeft + numSamples, workLeftA.begin());
        std::copy (inputRight, inputRight + numSamples, workRightA.begin());

        auto* currentLeft = workLeftA.data();
        auto* nextLeft = workLeftB.data();
        auto* currentRight = workRightA.data();
        auto* nextRight = workRightB.data();

        for (int i = 0; i < iterations; ++i)
        {
            filterL[static_cast<size_t> (i)].processBlock (currentLeft, nextLeft, numSamples);
            filterR[static_cast<size_t> (i)].processBlock (currentRight, nextRight, numSamples);
            std::swap (currentLeft, nextLeft);
            std::swap (currentRight, nextRight);
        }

        for (int i = 0; i < numSamples; ++i)
        {
            outputLeft[i] = currentLeft[i] * mix + inputLeft[i] * (1.0f - mix);
            outputRight[i] = currentRight[i] * mix + inputRight[i] * (1.0f - mix);
        }
    }
    else if (outputLeft != inputLeft)
    {
        buffer.copyFrom (0, 0, inputLeft, numSamples);
        buffer.copyFrom (1, 0, inputRight, numSamples);
    }
}

juce::AudioProcessorEditor* AllPassPhaseAudioProcessor::createEditor()
{
    return new AllPassPhaseAudioProcessorEditor (*this);
}

void AllPassPhaseAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    state.setProperty ("stateVersion", static_cast<int> (stateVersion), nullptr);
    state.setProperty ("presetName", currentPresetName, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AllPassPhaseAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (parameters.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            parameters.replaceState (state);
            const auto restoredPreset = state.getProperty ("presetName").toString();
            currentPresetName = restoredPreset.isNotEmpty() ? restoredPreset : "Init";
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AllPassPhaseAudioProcessor();
}
