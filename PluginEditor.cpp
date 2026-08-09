#include "PluginEditor.h"
#include "BinaryData.h"

#include <algorithm>
#include <complex>

namespace
{
    const juce::Colour background (0xff241b14);
    const juce::Colour panel (0xffc29b64);
    const juce::Colour paperLight (0xffe7c995);
    const juce::Colour paperDark (0xff8c6038);
    const juce::Colour panelRaised (0xff211a14);
    const juce::Colour line (0xff4b3423);
    const juce::Colour textPrimary (0xff211911);
    const juce::Colour textSecondary (0xff4a3423);
    const juce::Colour accentRed (0xffa83e32);
    const juce::Colour orange (0xffbd4934);
    constexpr int timePreviewSamples = 1024;

    juce::Font uiFont (float height, const juce::String& style = "Regular")
    {
        return juce::Font (juce::FontOptions().withName ("Helvetica Neue")
                                             .withStyle (style)
                                             .withHeight (height));
    }

    juce::Font displayFont (float height, const juce::String& style = "Medium")
    {
        return juce::Font (juce::FontOptions().withName ("Futura")
                                             .withStyle (style)
                                             .withHeight (height));
    }

    constexpr float pi = 3.14159265358979323846f;
}

AllPassPhaseLookAndFeel::AllPassPhaseLookAndFeel()
{
    setColour (juce::Slider::thumbColourId, orange);
    setColour (juce::Label::textColourId, textPrimary);
    setColour (juce::ComboBox::backgroundColourId, panelRaised);
    setColour (juce::ComboBox::textColourId, panel);
    setColour (juce::TextButton::buttonColourId, panelRaised);
    setColour (juce::TextButton::textColourOffId, panel);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
}

void AllPassPhaseLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                 float sliderPosProportional, float rotaryStartAngle,
                                                 float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                 static_cast<float> (width), static_cast<float> (height)).reduced (9.0f);
    // Keep the interaction area unchanged while making the drawn dial about
    // 22% smaller, matching the more compact reference control layout.
    const auto diameter = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.62f;
    const auto knob = bounds.withSizeKeepingCentre (diameter, diameter);
    const auto centre = knob.getCentre();
    const auto radius = knob.getWidth() * 0.5f;
    const auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const auto track = slider.isMouseOverOrDragging() ? accentRed.brighter (0.16f) : accentRed;

    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillEllipse (knob.translated (0.0f, 5.0f));

    g.setColour (panelRaised);
    g.fillEllipse (knob);

    juce::ColourGradient face (juce::Colour (0xff514338), centre.x, knob.getY(),
                               juce::Colour (0xff0f0d0b), centre.x, knob.getBottom(), false);
    g.setGradientFill (face);
    g.fillEllipse (knob.reduced (2.0f));

    g.setColour (juce::Colour (0xff8f795d));
    g.drawEllipse (knob.reduced (2.0f), 1.0f);

    const auto tickRadius = radius + 8.0f;
    for (int i = 0; i <= 20; ++i)
    {
        const auto tickAngle = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle)
                             * static_cast<float> (i) / 20.0f;
        const auto outer = juce::Point<float> (centre.x + std::cos (tickAngle - juce::MathConstants<float>::halfPi) * tickRadius,
                                               centre.y + std::sin (tickAngle - juce::MathConstants<float>::halfPi) * tickRadius);
        const auto major = i % 5 == 0;
        const auto inner = juce::Point<float> (centre.x + std::cos (tickAngle - juce::MathConstants<float>::halfPi) * (tickRadius - (major ? 7.0f : 4.0f)),
                                               centre.y + std::sin (tickAngle - juce::MathConstants<float>::halfPi) * (tickRadius - (major ? 7.0f : 4.0f)));
        g.setColour (line);
        g.drawLine (juce::Line<float> (inner, outer), major ? 1.5f : 0.8f);
    }

    juce::StringArray tickLabels;
    if (slider.getName() == "FREQUENCY")
        tickLabels.addArray ({ "20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" });
    else if (slider.getName() == "Q")
        tickLabels.addArray ({ "0.25", "0.5", "0.7", "1", "2", "3", "5", "7", "10" });
    else if (slider.getName() == "INTENSITY")
        tickLabels.addArray ({ "0", "1", "2", "3", "4", "5", "10", "25", "50" });
    else
        tickLabels.addArray ({ "0", "25", "50", "75", "100" });

    const auto labelRadius = radius + 19.0f;
    const auto labelCount = tickLabels.size();
    g.setFont (displayFont (8.0f, "Bold"));
    for (int i = 0; i < labelCount; ++i)
    {
        const auto labelAngle = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle)
                              * static_cast<float> (i) / static_cast<float> (juce::jmax (1, labelCount - 1));
        const auto labelCentre = juce::Point<float> (centre.x + std::cos (labelAngle - juce::MathConstants<float>::halfPi) * labelRadius,
                                                      centre.y + std::sin (labelAngle - juce::MathConstants<float>::halfPi) * labelRadius);
        const auto labelWidth = 28.0f;
        g.setColour (textPrimary);
        g.drawText (tickLabels[i], juce::Rectangle<float> (labelWidth, 12.0f).withCentre (labelCentre).toNearestInt(),
                    juce::Justification::centred, false);
    }

    const auto pointerLength = radius * 0.57f;
    const auto pointer = juce::Point<float> (centre.x + std::cos (angle - juce::MathConstants<float>::halfPi) * pointerLength,
                                             centre.y + std::sin (angle - juce::MathConstants<float>::halfPi) * pointerLength);
    g.setColour (track);
    g.drawLine (centre.x, centre.y, pointer.x, pointer.y, 3.0f);
    g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (centre));
}

juce::Font AllPassPhaseLookAndFeel::getLabelFont (juce::Label&)
{
    return uiFont (12.0f);
}

void AllPassPhaseLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    const auto box = juce::Rectangle<float> (0.5f, 0.5f,
                                              static_cast<float> (width) - 1.0f,
                                              static_cast<float> (height) - 1.0f);
    g.setColour (panel.withAlpha (0.98f));
    g.fillRoundedRectangle (box, 4.0f);
    g.setColour (line.withAlpha (0.72f));
    g.drawRoundedRectangle (box, 4.0f, 1.0f);

    auto tooltipFont = uiFont (12.0f);
    juce::StringArray fallbackFonts;
    fallbackFonts.add ("PingFang SC");
    fallbackFonts.add ("Hiragino Sans GB");
    fallbackFonts.add ("Noto Sans CJK SC");
    fallbackFonts.add ("Arial Unicode MS");
    tooltipFont.setPreferredFallbackFamilies (fallbackFonts);

    juce::AttributedString attributed;
    attributed.setWordWrap (juce::AttributedString::WordWrap::byChar);
    attributed.setJustification (juce::Justification::centredLeft);
    attributed.setLineSpacing (0.5f);
    attributed.append (text, tooltipFont, textPrimary);

    const auto content = box.reduced (12.0f, 7.0f);
    juce::TextLayout layout;
    layout.createLayoutWithBalancedLineLengths (attributed, juce::jmin (380.0f, content.getWidth()));
    layout.draw (g, content);
}

AllPassPhaseAudioProcessorEditor::PhaseField::PhaseField (AllPassPhaseAudioProcessor& p)
    : processor (p)
{
    setOpaque (false);
}

void AllPassPhaseAudioProcessorEditor::PhaseField::updateVisuals()
{
    const auto targetFrequency = processor.parameters.getRawParameterValue ("frequency")->load();
    const auto targetQ = processor.parameters.getRawParameterValue ("q")->load();
    const auto targetPasses = processor.parameters.getRawParameterValue ("intensity")->load() * 50.0f;

    if (! visualsInitialised)
    {
        visualFrequency = targetFrequency;
        visualQ = targetQ;
        phaseDisplayQ = targetQ;
        visualPasses = targetPasses;
        phaseDisplayPasses = targetPasses <= 1.0f
                                 ? targetPasses
                                 : static_cast<float> (juce::roundToInt (targetPasses));
        phaseEntryProgress = juce::jlimit (0.0f, 1.0f, targetPasses);
        previousTargetPasses = targetPasses;
        pendingPhasePasses = targetPasses;
        phaseEntryStartPasses = phaseDisplayPasses;
        phaseEntryAnimationActive = false;
        visualsInitialised = true;
        repaint();
        return;
    }

    // The audio processor follows parameter changes immediately. These values
    // are display-only and use a short exponential ease so rapid knob movement
    // remains readable without adding latency to the sound.
    constexpr float frameRate = 60.0f;
    // 75 ms keeps the explanatory animation smooth without feeling sticky.
    constexpr float visualTimeConstant = 0.075f;
    const auto smoothing = 1.0f - std::exp (-1.0f / (frameRate * visualTimeConstant));
    visualFrequency += (targetFrequency - visualFrequency) * smoothing;
    visualQ += (targetQ - visualQ) * smoothing;
    phaseDisplayQ += (targetQ - phaseDisplayQ) * smoothing;
    visualPasses += (targetPasses - visualPasses) * smoothing;

    // Detect the target crossing rather than waiting for the eased visual
    // value to reach zero. This matters when a user moves from the default
    // stage count to bypass and immediately drags upward again.
    const auto enteredHigherStages = previousTargetPasses <= 1.0f && targetPasses > 1.0f;
    if (enteredHigherStages)
    {
        phaseEntryAnimationActive = true;
        phaseEntryProgress = 0.0f;
        phaseEntryStartPasses = phaseDisplayPasses;
    }

    if (targetPasses > 1.0f)
        pendingPhasePasses = targetPasses;

    if (phaseEntryAnimationActive && targetPasses > 1.0f)
    {
        // The progress is independent from the final target. Moving the
        // knob from 20 to 48 while this runs only updates pendingPhasePasses;
        // it cannot restart or interrupt the first-stage animation.
        phaseEntryProgress += (1.0f - phaseEntryProgress) * smoothing;
        const auto entryBlend = juce::jlimit (0.0f, 1.0f, phaseEntryProgress);
        phaseDisplayPasses = juce::jmap (entryBlend, phaseEntryStartPasses, 1.0f);

        if (phaseEntryProgress >= 0.995f)
        {
            phaseEntryProgress = 1.0f;
            phaseDisplayPasses = static_cast<float> (juce::roundToInt (pendingPhasePasses));
            phaseEntryAnimationActive = false;
        }
    }
    else if (targetPasses <= 1.0f)
    {
        phaseEntryAnimationActive = false;
        phaseEntryProgress += (targetPasses - phaseEntryProgress) * smoothing;
        phaseDisplayPasses += (targetPasses - phaseDisplayPasses) * smoothing;
    }
    else
    {
        phaseEntryProgress = 1.0f;
        phaseDisplayPasses = static_cast<float> (juce::roundToInt (targetPasses));
    }

    previousTargetPasses = targetPasses;
    phaseDisplayPasses = juce::jlimit (0.0f, 50.0f, phaseDisplayPasses);
    repaint();
}

void AllPassPhaseAudioProcessorEditor::PhaseField::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (bounds, 12.0f);

    // Deterministic paper grain: deliberately subtle and stable between
    // repaints so the editor never shimmers while the response is animated.
    for (int i = 0; i < 44; ++i)
    {
        const auto x = bounds.getX() + std::fmod (static_cast<float> (i * 97 + 19), juce::jmax (1.0f, bounds.getWidth()));
        const auto y = bounds.getY() + std::fmod (static_cast<float> (i * 53 + 11), juce::jmax (1.0f, bounds.getHeight()));
        const auto size = 0.7f + static_cast<float> (i % 4) * 0.45f;
        g.setColour ((i % 3 == 0 ? paperLight : paperDark).withAlpha (0.035f + static_cast<float> (i % 4) * 0.008f));
        g.fillEllipse (juce::Rectangle<float> (size * 2.0f, size).withCentre ({ x, y }));
    }

    for (int i = 0; i < 12; ++i)
    {
        const auto x = bounds.getX() + std::fmod (static_cast<float> (i * 137 + 43), juce::jmax (1.0f, bounds.getWidth()));
        const auto y = bounds.getY() + std::fmod (static_cast<float> (i * 71 + 23), juce::jmax (1.0f, bounds.getHeight()));
        g.setColour (paperDark.withAlpha (0.035f));
        g.drawLine (x, y, x + 22.0f + static_cast<float> (i % 5) * 7.0f,
                    y + 1.0f + static_cast<float> (i % 3), 0.7f);
    }

    g.setColour (line);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 12.0f, 1.5f);

    auto area = bounds.reduced (12.0f, 12.0f);
    // The time-domain preview uses eased display values so it remains
    // comfortable to watch. The Phase curve keeps its immediate frequency
    // marker and staged Passes behavior, while Q has its own symmetric visual
    // smoothing so upward and downward turns feel identical.
    const auto waveformCentreFrequency = static_cast<float> (AllPassPhaseAudioProcessorEditor::frequencyFromKnob (visualFrequency));
    const auto waveformPasses = visualPasses;
    const auto waveformTrueQ = AllPassPhaseAudioProcessor::qFromKnob (visualQ);

    const auto phaseFrequency = processor.parameters.getRawParameterValue ("frequency")->load();
    // Keep only the bypass-to-first-stage transition continuous. Above one
    // stage, retain the previous integer-stage visualization so Passes 1, 2,
    // 3... behave exactly as before.
    const auto phasePassValue = juce::jlimit (0.0f, 50.0f, phaseDisplayPasses);
    const auto phasePasses = phasePassValue <= 1.0f
                                 ? phasePassValue
                                 : static_cast<float> (juce::roundToInt (phasePassValue));
    const auto mix = juce::jlimit (0.0f, 1.0f,
                                   processor.parameters.getRawParameterValue ("mix")->load());
    // Keep the data lines visible at 0%, but make the visual relationship
    // between Mix and the displayed dry/wet contribution immediately clear.
    const auto lineVisibility = 0.22f + mix * 0.78f;
    const auto centreFrequency = static_cast<float> (AllPassPhaseAudioProcessorEditor::frequencyFromKnob (phaseFrequency));
    const auto passes = phasePasses;
    const auto displayQ = AllPassPhaseAudioProcessor::effectiveQForDisplay (phaseDisplayQ);
    const auto sampleRate = processor.getSampleRate() > 0.0 ? static_cast<float> (processor.getSampleRate()) : 44100.0f;

    // Return the phase of one all-pass stage. Passes are applied after the
    // phase has been unwrapped, otherwise a high stage count creates false
    // jumps whenever the wrapped phase crosses +/- pi.
    const auto phaseAtFrequency = [sampleRate] (float hz, float stageQ, float stageCentreFrequency)
    {
        const auto centreW = 2.0f * pi * stageCentreFrequency / sampleRate;
        const auto probeW = 2.0f * pi * hz / sampleRate;
        const auto safeStageQ = juce::jmax (0.001f, stageQ);
        const auto alpha = std::sin (centreW) / (2.0f * safeStageQ);
        const auto z1 = std::polar (1.0f, -probeW);
        const auto z2 = z1 * z1;
        const auto b1 = -2.0f * std::cos (centreW);
        const auto h = ((1.0f - alpha) + b1 * z1 + (1.0f + alpha) * z2)
                     / ((1.0f + alpha) + b1 * z1 + (1.0f - alpha) * z2);
        return std::arg (h);
    };

    // The reference layout gives the two explanations equal visual weight:
    // a compact time-domain panel beside the wider frequency-domain panel.
    auto waveform = area.removeFromLeft (area.getWidth() * 0.28f).reduced (6.0f, 3.0f);
    auto phaseGraph = area.reduced (6.0f, 3.0f);

    const auto drawCard = [&g] (juce::Rectangle<float> card)
    {
        g.setColour (panel.brighter (0.06f));
        g.fillRoundedRectangle (card, 8.0f);
        g.setColour (line);
        g.drawRoundedRectangle (card.reduced (0.5f), 8.0f, 1.5f);
    };
    drawCard (waveform);
    drawCard (phaseGraph);

    // Keep the impulse response below the title plaque instead of allowing
    // its first sample to rise underneath the badge.
    const auto waveformPlot = waveform.reduced (20.0f, 45.0f);
    const auto waveformCentre = waveformPlot.getCentreY();
    const auto waveformAmplitude = waveformPlot.getHeight() * 0.60f;

    // Render a small impulse response preview using the same All-Pass class
    // as the audio processor. This is reset and calculated on the GUI thread
    // only, so it cannot alter the real-time filter state.
    const auto renderImpulseResponse = [waveformCentreFrequency, waveformTrueQ, sampleRate]
        (int stageCount)
    {
        std::array<float, timePreviewSamples> response {};
        std::array<float, timePreviewSamples> scratch {};
        response[0] = 1.0f;

        auto* current = response.data();
        auto* next = scratch.data();
        for (int stage = 0; stage < stageCount; ++stage)
        {
            AllPassFilter filter;
            filter.setup (waveformCentreFrequency, sampleRate, waveformTrueQ);
            filter.zeroBuffers();
            filter.processBlock (current, next, timePreviewSamples);
            std::swap (current, next);
        }

        if (current != response.data())
            std::copy (current, current + timePreviewSamples, response.begin());

        return response;
    };

    const auto displayPasses = juce::jlimit (0.0f, 50.0f, waveformPasses);
    const auto lowerStages = juce::jlimit (0, 50, static_cast<int> (std::floor (displayPasses)));
    const auto upperStages = juce::jmin (50, lowerStages + 1);
    const auto stageBlend = displayPasses - static_cast<float> (lowerStages);
    const auto lowerResponse = renderImpulseResponse (lowerStages);
    const auto upperResponse = renderImpulseResponse (upperStages);
    std::array<float, timePreviewSamples> wetResponse {};
    for (int i = 0; i < timePreviewSamples; ++i)
        wetResponse[static_cast<size_t> (i)] = juce::jmap (stageBlend,
                                                           lowerResponse[static_cast<size_t> (i)],
                                                           upperResponse[static_cast<size_t> (i)]);

    // The true impulse response is dominated by its first sample, while the
    // useful time-dispersion tail can be much quieter. Apply a capped,
    // tail-only display gain so the shape remains legible. This is strictly a
    // GUI presentation transform; the audio signal and DSP coefficients are
    // untouched.
    auto tailPeak = 0.0f;
    for (int i = 1; i < timePreviewSamples; ++i)
        tailPeak = juce::jmax (tailPeak, std::abs (wetResponse[static_cast<size_t> (i)]));
    const auto tailGain = tailPeak > 0.005f
                              ? juce::jlimit (1.0f, 24.0f, 1.20f / tailPeak)
                              : 1.0f;

    g.setColour (line.withAlpha (0.8f));
    g.drawHorizontalLine (juce::roundToInt (waveformCentre), waveformPlot.getX(), waveformPlot.getRight());
    const auto timeBadge = waveform.withHeight (27.0f).withX (waveform.getX() + 14.0f)
                                      .withWidth (juce::jmin (waveform.getWidth() - 28.0f, 150.0f));
    g.setColour (panelRaised);
    g.fillRoundedRectangle (timeBadge, 4.0f);
    g.setFont (displayFont (11.0f, "Bold"));
    g.setColour (paperLight);
    g.drawText ("TIME DISPERSION", timeBadge.toNearestInt(), juce::Justification::centred);

    const auto dryImpulseX = waveformPlot.getX() + 8.0f;

    juce::Path wetWave;
    for (int i = 0; i < timePreviewSamples; ++i)
    {
        const auto t = static_cast<float> (i) / static_cast<float> (timePreviewSamples - 1);
        const auto x = dryImpulseX + (waveformPlot.getRight() - dryImpulseX) * t;
        const auto tailFadeIn = juce::jlimit (0.0f, 1.0f, static_cast<float> (i) / 16.0f);
        const auto displayGain = juce::jmap (tailFadeIn, 1.0f, tailGain);
        const auto rawSample = wetResponse[static_cast<size_t> (i)] * displayGain;
        // Soft-limit only the visualized response so the larger display gain
        // cannot create a harsh, clipped-looking trace.
        const auto sample = i == 0 ? juce::jlimit (-1.0f, 1.0f, rawSample)
                                   : std::tanh (rawSample);
        const auto wetY = waveformCentre - sample * waveformAmplitude;
        if (i == 0)
            wetWave.startNewSubPath (x, wetY);
        else
            wetWave.lineTo (x, wetY);
    }

    g.setColour (accentRed.withAlpha (0.10f * lineVisibility));
    g.strokePath (wetWave, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    g.setColour (accentRed.withAlpha (0.82f * lineVisibility));
    g.strokePath (wetWave, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    // The phase curve starts below the plaque, leaving a clean separation at
    // the top edge of the graph even at the largest display scale.
    const auto phasePlot = phaseGraph.reduced (12.0f, 31.0f);
    const auto minFrequencyLog = std::log (20.0f);
    const auto maxFrequencyLog = std::log (20000.0f);
    const auto xForFrequency = [phasePlot, minFrequencyLog, maxFrequencyLog] (float hz)
    {
        const auto t = (std::log (juce::jlimit (20.0f, 20000.0f, hz)) - minFrequencyLog)
                     / (maxFrequencyLog - minFrequencyLog);
        return phasePlot.getX() + phasePlot.getWidth() * t;
    };

    // A coarse 181-point log sweep can jump over more than half a phase turn
    // at high Q, so arg() unwrapping chooses the wrong branch. Use a denser
    // sweep for the response curve; this is editor-only work and does not
    // affect the real-time audio path.
    constexpr int phaseSampleCount = 2048;
    std::array<float, phaseSampleCount + 1> phases {};
    float previousSingleStagePhase = 0.0f;
    float phaseReference = 0.0f;
    for (int i = 0; i <= phaseSampleCount; ++i)
    {
        const auto t = static_cast<float> (i) / static_cast<float> (phaseSampleCount);
        const auto hz = std::exp (minFrequencyLog + t * (maxFrequencyLog - minFrequencyLog));
        auto phase = phaseAtFrequency (hz, displayQ, centreFrequency);
        if (! std::isfinite (phase))
            phase = 0.0f;
        // At the exact 20 Hz lower bound, the principal-value phase can be
        // reported as +pi instead of the continuous negative all-pass branch.
        // Choose the negative branch before unwrapping so the curve stays
        // inside the graph and does not flip when Q moves across the branch.
        if (i == 0 && phase > 0.0f)
            phase -= 2.0f * pi;
        if (i > 0)
        {
            while (phase - previousSingleStagePhase > pi)
                phase -= 2.0f * pi;
            while (phase - previousSingleStagePhase < -pi)
                phase += 2.0f * pi;
        }
        previousSingleStagePhase = phase;
        if (i == 0)
            phaseReference = phase;
        // Phase Dispersion is the frequency-dependent part of the response.
        // Removing the lowest-frequency reference keeps a constant phase
        // offset (including the 180-degree Q=0 limit) on the 0-degree line.
        phase -= phaseReference;
        phase *= passes;
        phases[static_cast<size_t> (i)] = phase;
    }

    constexpr float radiansToDegrees = 180.0f / pi;

    // Keep the curve's vertical scale independent of Q. The actual phase
    // excursion is theoretically about 360 degrees per all-pass stage, but
    // the sampled extrema vary slightly with Q. The animated stage count
    // establishes a stable curve range without making the curve jump while
    // Q is being adjusted.
    const auto curveScalePasses = juce::jmax (1.0f, static_cast<float> (std::round (passes)));
    const auto curveMinimumDegrees = -std::ceil (curveScalePasses * 360.0f / 90.0f) * 90.0f;
    const auto curveMaximumDegrees = 0.0f;

    for (auto& phase : phases)
        phase *= radiansToDegrees;

    const auto yForPhase = [phasePlot, curveMinimumDegrees, curveMaximumDegrees] (float phase)
    {
        const auto t = (phase - curveMinimumDegrees)
                     / juce::jmax (0.001f, curveMaximumDegrees - curveMinimumDegrees);
        return phasePlot.getBottom() - phasePlot.getHeight() * t;
    };

    // A translucent bandwidth window reinforces what Q means without
    // obscuring the response curve.
    const auto bandwidthOctaves = juce::jlimit (0.2f, 4.0f, 1.0f / displayQ);
    const auto bandwidthLow = juce::jlimit (20.0f, 20000.0f,
                                            centreFrequency * std::pow (2.0f, -bandwidthOctaves * 0.5f));
    const auto bandwidthHigh = juce::jlimit (20.0f, 20000.0f,
                                             centreFrequency * std::pow (2.0f, bandwidthOctaves * 0.5f));
    const auto bandwidthLeft = xForFrequency (bandwidthLow);
    const auto bandwidthRight = xForFrequency (bandwidthHigh);
    g.setColour (accentRed.withAlpha (0.075f));
    g.fillRect (juce::Rectangle<float> (bandwidthLeft, phasePlot.getY(),
                                       juce::jmax (1.0f, bandwidthRight - bandwidthLeft), phasePlot.getHeight()));
    g.setColour (accentRed.withAlpha (0.32f));
    g.drawVerticalLine (juce::roundToInt (bandwidthLeft), phasePlot.getY(), phasePlot.getBottom());
    g.drawVerticalLine (juce::roundToInt (bandwidthRight), phasePlot.getY(), phasePlot.getBottom());
    g.setFont (uiFont (8.5f));

    // The supporting horizontal grid is deliberately target-driven. It is a
    // structural guide for the current Intensity range, so it must respond
    // immediately instead of waiting for the red curve's 0-to-1 entry
    // animation to finish. Its scale and visibility are independent from the
    // curve's animated stage count and entry progress.
    const auto gridTargetPasses = juce::jlimit (0.0f, 50.0f,
                                                processor.parameters.getRawParameterValue ("intensity")->load() * 50.0f);
    const auto gridScalePasses = juce::jmax (1.0f, gridTargetPasses);
    const auto gridMinimumDegrees = -std::ceil (gridScalePasses * 360.0f / 90.0f) * 90.0f;
    const auto gridMaximumDegrees = 0.0f;
    const auto gridYForPhase = [phasePlot, gridMinimumDegrees, gridMaximumDegrees] (float phase)
    {
        const auto t = (phase - gridMinimumDegrees)
                     / juce::jmax (0.001f, gridMaximumDegrees - gridMinimumDegrees);
        return phasePlot.getBottom() - phasePlot.getHeight() * t;
    };
    const auto gridPhaseSpan = gridMaximumDegrees - gridMinimumDegrees;
    const auto gridStepDegrees = gridPhaseSpan > 900.0f ? 180.0f : 90.0f;
    const auto gridVisibility = juce::jmap (juce::jlimit (0.0f, 1.0f, gridTargetPasses), 0.36f, 0.80f);
    for (auto tick = static_cast<int> (gridMinimumDegrees); tick <= static_cast<int> (gridMaximumDegrees); tick += static_cast<int> (gridStepDegrees))
    {
        const auto tickValue = static_cast<float> (tick);
        const auto y = gridYForPhase (tickValue);
        g.setColour (tick == 0 ? accentRed.withAlpha (0.85f) : line.withAlpha (gridVisibility));
        g.drawHorizontalLine (juce::roundToInt (y), phasePlot.getX(), phasePlot.getRight());
    }

    for (const auto hz : { 20.0f, 1000.0f, 20000.0f })
    {
        const auto x = xForFrequency (hz);
        g.setColour (line.withAlpha (0.8f));
        g.drawVerticalLine (juce::roundToInt (x), phasePlot.getY(), phasePlot.getBottom());
    }

    juce::Path phaseCurve;
    for (int i = 0; i <= phaseSampleCount; ++i)
    {
        const auto t = static_cast<float> (i) / static_cast<float> (phaseSampleCount);
        const auto x = phasePlot.getX() + phasePlot.getWidth() * t;
        const auto y = yForPhase (phases[static_cast<size_t> (i)]);
        if (i == 0)
            phaseCurve.startNewSubPath (x, y);
        else
            phaseCurve.lineTo (x, y);
    }

    g.setColour (accentRed.withAlpha (0.10f * lineVisibility));
    g.strokePath (phaseCurve, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
    g.setColour (accentRed.withAlpha (0.82f * lineVisibility));
    g.strokePath (phaseCurve, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));


    const auto centreX = xForFrequency (centreFrequency);
    g.setColour (orange);
    g.drawVerticalLine (juce::roundToInt (centreX), phasePlot.getY(), phasePlot.getBottom());

    const auto phaseBadge = phaseGraph.withHeight (27.0f).withX (phaseGraph.getX() + 14.0f)
                                       .withWidth (juce::jmin (phaseGraph.getWidth() - 28.0f, 160.0f));
    g.setColour (panelRaised);
    g.fillRoundedRectangle (phaseBadge, 4.0f);
    g.setFont (displayFont (11.0f, "Bold"));
    g.setColour (paperLight);
    g.drawText ("PHASE DISPERSION", phaseBadge.toNearestInt(), juce::Justification::centred);
    g.setFont (uiFont (8.5f));
    g.drawText ("20 Hz", juce::roundToInt (phasePlot.getX()), juce::roundToInt (phaseGraph.getBottom() - 13.0f),
                42, 13, juce::Justification::left);
    g.drawText ("1 kHz", juce::roundToInt (xForFrequency (1000.0f) - 21.0f),
                juce::roundToInt (phaseGraph.getBottom() - 13.0f), 42, 13, juce::Justification::centred);
    g.drawText ("20 kHz", juce::roundToInt (phasePlot.getRight() - 48.0f), juce::roundToInt (phaseGraph.getBottom() - 13.0f),
                48, 13, juce::Justification::right);
}

AllPassPhaseAudioProcessorEditor::ParameterKnob::ParameterKnob (juce::AudioProcessorValueTreeState& state,
                                                                const juce::String& parameterID,
                                                                const juce::String& title,
                                                                const juce::String& hint)
{
    addAndMakeVisible (slider);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRange (0.0, 1.0, parameterID == "frequency" || parameterID == "q" ? 0.0001 : 0.001);
    slider.setDoubleClickReturnValue (true, state.getParameter (parameterID)->getDefaultValue());
    slider.setName (title);
    slider.setTitle (title);

    juce::String description;
    if (parameterID == "frequency")
    {
        description = juce::String::fromUTF8 (u8"中心频率：调节相位频散发生的中心频率。") + "\n"
                      "Center Frequency: Sets the frequency where phase dispersion occurs.";
    }
    else if (parameterID == "q")
    {
        description = juce::String::fromUTF8 (u8"带宽：低Q值产生更宽的频散、高Q值让作用更集中。") + "\n"
                      "Bandwidth: Low Q creates wider dispersion, high Q focuses the effect.";
    }
    else if (parameterID == "intensity")
    {
        description = juce::String::fromUTF8 (u8"强度：控制音频通过全通滤波器的次数；强度越高，CPU占用越高。") + "\n"
                      "Intensity: Controls how many times the audio passes through the filters. Higher intensity increases CPU usage.";
    }
    else
    {
        description = juce::String::fromUTF8 (u8"干湿比：0% 为旁通，100% 是完全处理后的湿声。") + "\n"
                      "Dry/Wet Mix: 0% is bypass, 100% is fully processed signal.";
    }

    slider.setDescription (description);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, parameterID, slider);

    titleLabel.setText (title, juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setColour (juce::Label::textColourId, paperLight);
    titleLabel.setFont (displayFont (10.5f, "Bold"));
    titleLabel.setAccessible (true);
    titleLabel.setTitle (title);
    addAndMakeVisible (titleLabel);

    valueLabel.setJustificationType (juce::Justification::centred);
    valueLabel.setColour (juce::Label::textColourId, accentRed);
    valueLabel.setFont (displayFont (14.0f, "Bold"));
    valueLabel.setInterceptsMouseClicks (true, false);
    addAndMakeVisible (valueLabel);

    hintLabel.setText (hint, juce::dontSendNotification);
    hintLabel.setJustificationType (juce::Justification::centred);
    hintLabel.setColour (juce::Label::textColourId, textPrimary);
    hintLabel.setFont (displayFont (9.5f, "Bold"));
    hintLabel.setTooltip (description);
    hintLabel.setInterceptsMouseClicks (true, false);
    addAndMakeVisible (hintLabel);

    slider.onValueChange = [this, parameterID]
    {
        const auto value = static_cast<float> (slider.getValue());
        juce::String display;
        if (parameterID == "frequency")
            display = juce::String (AllPassPhaseAudioProcessorEditor::frequencyFromKnob (value)) + " Hz";
        else if (parameterID == "q")
            display = AllPassPhaseAudioProcessor::qToDisplayString (value);
        else if (parameterID == "intensity")
            display = value <= 0.0f ? "Bypass" : juce::String (juce::roundToInt (value * 50.0f));
        else
            display = juce::String (juce::roundToInt (value * 100.0f)) + "%";
        valueLabel.setText (display, juce::dontSendNotification);
    };
    slider.onValueChange();
}

void AllPassPhaseAudioProcessorEditor::ParameterKnob::paint (juce::Graphics& g)
{
    const auto titleBadge = titleLabel.getBounds().toFloat().reduced (2.0f, 1.0f);
    const auto valueBadge = valueLabel.getBounds().toFloat().reduced (5.0f, 1.0f);

    g.setColour (panelRaised);
    g.fillRoundedRectangle (titleBadge, 3.0f);
    g.fillRoundedRectangle (valueBadge, 3.0f);
    g.setColour (line.withAlpha (0.82f));
    g.drawRoundedRectangle (titleBadge.reduced (0.5f), 3.0f, 1.0f);
    g.drawRoundedRectangle (valueBadge.reduced (0.5f), 3.0f, 1.0f);
}

void AllPassPhaseAudioProcessorEditor::ParameterKnob::resized()
{
    auto area = getLocalBounds();
    titleLabel.setBounds (area.removeFromTop (27).reduced (11, 2));
    // Leave a real parchment margin below the helper label; on the minimum
    // window this keeps the text visually clear of the card's lower frame.
    hintLabel.setBounds (area.removeFromBottom (31).reduced (9, 4).translated (0, -4));
    valueLabel.setBounds (area.removeFromBottom (26).reduced (12, 1));
    slider.setBounds (area.reduced (3, 0));
}

AllPassPhaseAudioProcessorEditor::AllPassPhaseAudioProcessorEditor (AllPassPhaseAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      tooltipWindow (this, 350),
      phaseField (p),
      frequencyKnob (p.parameters, "frequency", "FREQUENCY", "FILTER CENTRE"),
      qKnob (p.parameters, "q", "Q", "BANDWIDTH"),
      intensityKnob (p.parameters, "intensity", "INTENSITY", "INTENSITY"),
      mixKnob (p.parameters, "mix", "MIX", "DRY / WET")
{
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    setResizeLimits (860, 620, 1600, 1100);
    setSize (860, 620);

    addAndMakeVisible (phaseField);
    addAndMakeVisible (frequencyKnob);
    addAndMakeVisible (qKnob);
    addAndMakeVisible (intensityKnob);
    addAndMakeVisible (mixKnob);

    const auto logoImage = juce::ImageFileFormat::loadFrom (BinaryData::allpassphase_logo_png,
                                                             BinaryData::allpassphase_logo_pngSize);
    logoComponent.setImage (logoImage, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    logoComponent.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (logoComponent);

    brandLabel.setText ("ALL PASS PHASE", juce::dontSendNotification);
    brandLabel.setColour (juce::Label::textColourId, textPrimary);
    brandLabel.setFont (displayFont (29.0f, "Bold"));
    brandLabel.setVisible (false);

    subtitleLabel.setText ("PIANO & MONITOR", juce::dontSendNotification);
    subtitleLabel.setColour (juce::Label::textColourId, orange);
    subtitleLabel.setFont (displayFont (13.0f, "Bold"));
    subtitleLabel.setVisible (false);

    versionLabel.setText ("v2.1.0", juce::dontSendNotification);
    versionLabel.setColour (juce::Label::textColourId, textSecondary);
    versionLabel.setFont (uiFont (10.0f, "Medium"));
    versionLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (versionLabel);

    presetBox.setTooltip ("Select a factory or user preset.");
    presetBox.setTextWhenNothingSelected ("Preset");
    // Keep the preset control on JUCE's platform default look-and-feel. This
    // lets macOS and Windows provide their familiar native selector and popup
    // treatment instead of inheriting the plugin's vintage drawing style.
    presetBox.setLookAndFeel (&juce::LookAndFeel::getDefaultLookAndFeel());
    presetBox.onChange = [this]
    {
        if (! updatingPresetList && audioProcessor.loadPreset (presetBox.getText()))
            refreshPresetList();
    };
    addAndMakeVisible (presetBox);

    // Keep the navigation controls platform-native as well. The preset menu
    // and its neighbours then use the host OS button treatment on macOS and
    // Windows instead of the vintage plugin LookAndFeel.
    previousPresetButton.setLookAndFeel (&juce::LookAndFeel::getDefaultLookAndFeel());
    previousPresetButton.setTooltip ("Previous preset");
    previousPresetButton.onClick = [this] { stepPreset (-1); };
    addAndMakeVisible (previousPresetButton);

    nextPresetButton.setLookAndFeel (&juce::LookAndFeel::getDefaultLookAndFeel());
    nextPresetButton.setTooltip ("Next preset");
    nextPresetButton.onClick = [this] { stepPreset (1); };
    addAndMakeVisible (nextPresetButton);

    savePresetButton.setTooltip ("Save the current settings as a preset.");
    savePresetButton.onClick = [this] { promptToSavePreset(); };
    addAndMakeVisible (savePresetButton);

    renamePresetButton.setTooltip ("Rename the current user preset.");
    renamePresetButton.onClick = [this] { promptToRenamePreset(); };
    addAndMakeVisible (renamePresetButton);

    refreshPresetList();

    startTimerHz (60);
}

AllPassPhaseAudioProcessorEditor::~AllPassPhaseAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

int AllPassPhaseAudioProcessorEditor::frequencyFromKnob (float value)
{
    return juce::jmax (1, juce::roundToInt (std::floor (std::exp ((16.0f + value * 100.0f * 1.20103f)
                                                                  * std::log (1.059f)) * 8.17742f)));
}

void AllPassPhaseAudioProcessorEditor::timerCallback()
{
    phaseField.updateVisuals();
}

void AllPassPhaseAudioProcessorEditor::refreshPresetList()
{
    const auto names = audioProcessor.getPresetNames();
    const auto currentName = audioProcessor.getCurrentPresetName();
    const juce::ScopedValueSetter<bool> updating (updatingPresetList, true);

    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < names.size(); ++i)
        presetBox.addItem (names[i], i + 1);

    const auto currentIndex = names.indexOf (currentName);
    if (currentIndex >= 0)
        presetBox.setSelectedId (currentIndex + 1, juce::dontSendNotification);
    else
        presetBox.setText (currentName, juce::dontSendNotification);
}

void AllPassPhaseAudioProcessorEditor::stylePresetDialog (juce::AlertWindow& window)
{
    window.setLookAndFeel (&lookAndFeel);
    window.setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff2c241c));
    window.setColour (juce::AlertWindow::outlineColourId, paperLight.withAlpha (0.78f));
    window.setColour (juce::AlertWindow::textColourId, paperLight);

    if (auto* editor = window.getTextEditor ("presetName"))
    {
        editor->setColour (juce::TextEditor::backgroundColourId, panelRaised);
        editor->setColour (juce::TextEditor::textColourId, paperLight);
        editor->setColour (juce::TextEditor::outlineColourId, paperLight.withAlpha (0.68f));
        editor->setColour (juce::TextEditor::focusedOutlineColourId, accentRed);
    }

    for (int i = 0; i < window.getNumButtons(); ++i)
    {
        if (auto* button = dynamic_cast<juce::TextButton*> (window.getButton (i)))
        {
            button->setColour (juce::TextButton::buttonColourId, panelRaised);
            button->setColour (juce::TextButton::textColourOffId, paperLight);
            button->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
            button->setColour (juce::ComboBox::outlineColourId, paperLight.withAlpha (0.72f));
        }
    }

    for (int i = 0; i < window.getNumCustomComponents(); ++i)
    {
        if (auto* label = dynamic_cast<juce::Label*> (window.getCustomComponent (i)))
        {
            label->setColour (juce::Label::textColourId, paperLight);
            label->setFont (displayFont (12.0f, "Bold"));
            label->setJustificationType (juce::Justification::centred);
        }
    }
}

void AllPassPhaseAudioProcessorEditor::layoutPresetDialogContents (juce::AlertWindow& window)
{
    constexpr int contentWidth = 280;
    constexpr int buttonWidth = 128;
    constexpr int buttonGap = 16;

    const auto contentX = (window.getWidth() - contentWidth) / 2;
    if (auto* editor = window.getTextEditor ("presetName"))
    {
        const auto editorY = editor->getY();
        editor->setBounds (contentX, editorY, contentWidth, editor->getHeight());
    }

    const auto buttonY = window.getNumButtons() > 0 ? window.getButton (0)->getY() : 0;
    auto buttonX = (window.getWidth() - (buttonWidth * window.getNumButtons()
                                         + buttonGap * juce::jmax (0, window.getNumButtons() - 1))) / 2;
    for (int i = 0; i < window.getNumButtons(); ++i)
    {
        if (auto* button = window.getButton (i))
        {
            button->setBounds (buttonX, buttonY, buttonWidth, button->getHeight());
            buttonX += buttonWidth + buttonGap;
        }
    }
}

void AllPassPhaseAudioProcessorEditor::promptToSavePreset()
{
    auto* window = new juce::AlertWindow ("Save Preset", {}, juce::MessageBoxIconType::NoIcon);
    window->addTextEditor ("presetName", audioProcessor.getCurrentPresetName());
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    stylePresetDialog (*window);
    window->centreAroundComponent (this, 420, 240);
    layoutPresetDialogContents (*window);

    const auto safeEditor = juce::Component::SafePointer<AllPassPhaseAudioProcessorEditor> (this);
    window->enterModalState (true,
                             juce::ModalCallbackFunction::create ([safeEditor, window] (int result)
                             {
                                 if (safeEditor != nullptr && result == 1
                                     && safeEditor->audioProcessor.savePreset (window->getTextEditorContents ("presetName")))
                                     safeEditor->refreshPresetList();

                                 window->setLookAndFeel (nullptr);
                                 delete window;
                             }),
                             false);
}

void AllPassPhaseAudioProcessorEditor::promptToRenamePreset()
{
    auto* window = new juce::AlertWindow ("Rename Preset", {}, juce::MessageBoxIconType::NoIcon);
    window->addTextEditor ("presetName", audioProcessor.getCurrentPresetName());
    window->addButton ("Rename", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    stylePresetDialog (*window);
    window->centreAroundComponent (this, 420, 240);
    layoutPresetDialogContents (*window);

    const auto safeEditor = juce::Component::SafePointer<AllPassPhaseAudioProcessorEditor> (this);
    window->enterModalState (true,
                             juce::ModalCallbackFunction::create ([safeEditor, window] (int result)
                             {
                                 if (safeEditor != nullptr && result == 1
                                     && safeEditor->audioProcessor.renameCurrentPreset (window->getTextEditorContents ("presetName")))
                                     safeEditor->refreshPresetList();

                                 window->setLookAndFeel (nullptr);
                                 delete window;
                             }),
                             false);
}

void AllPassPhaseAudioProcessorEditor::stepPreset (int direction)
{
    const auto names = audioProcessor.getPresetNames();
    if (names.isEmpty())
        return;

    auto currentIndex = names.indexOf (audioProcessor.getCurrentPresetName());
    if (currentIndex < 0)
        currentIndex = presetBox.getSelectedItemIndex();
    if (currentIndex < 0)
        currentIndex = 0;

    const auto count = names.size();
    auto nextIndex = (currentIndex + direction) % count;
    if (nextIndex < 0)
        nextIndex += count;

    if (audioProcessor.loadPreset (names[nextIndex]))
        refreshPresetList();
}

void AllPassPhaseAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);

    const auto body = getLocalBounds().toFloat().reduced (10.0f);
    juce::ColourGradient parchment (juce::Colour (0xffd4b47c), body.getX(), body.getY(),
                                    juce::Colour (0xffa97b48), body.getRight(), body.getBottom(), true);
    g.setGradientFill (parchment);
    g.fillRoundedRectangle (body, 10.0f);

    // A quiet, deterministic kraft-paper texture. It is drawn once per
    // editor repaint from fixed coordinates, so animated curves do not cause
    // the grain to flicker.
    for (int i = 0; i < 120; ++i)
    {
        const auto x = body.getX() + std::fmod (static_cast<float> (i * 83 + 17), juce::jmax (1.0f, body.getWidth()));
        const auto y = body.getY() + std::fmod (static_cast<float> (i * 47 + 29), juce::jmax (1.0f, body.getHeight()));
        const auto length = 2.0f + static_cast<float> ((i * 7) % 13);
        const auto grainColour = (i % 4 == 0 ? paperLight : paperDark).withAlpha (i % 4 == 0 ? 0.025f : 0.018f);
        g.setColour (grainColour);
        g.drawLine (x, y, x + length, y + static_cast<float> ((i % 3) - 1), 0.55f);
    }

    for (int i = 0; i < 18; ++i)
    {
        const auto x = body.getX() + 24.0f + std::fmod (static_cast<float> (i * 211 + 67), juce::jmax (1.0f, body.getWidth() - 48.0f));
        const auto y = body.getY() + 20.0f + std::fmod (static_cast<float> (i * 97 + 31), juce::jmax (1.0f, body.getHeight() - 40.0f));
        const auto stain = juce::Rectangle<float> (18.0f + static_cast<float> (i % 5) * 8.0f,
                                                    5.0f + static_cast<float> (i % 4) * 3.0f).withCentre ({ x, y });
        g.setColour (paperDark.withAlpha (0.018f));
        g.fillEllipse (stain);
    }

    juce::ColourGradient edgeShade (juce::Colours::transparentBlack, body.getCentre(),
                                    juce::Colours::black.withAlpha (0.12f), body.getTopLeft(), true);
    g.setGradientFill (edgeShade);
    g.drawRoundedRectangle (body.reduced (1.0f), 9.0f, 7.0f);

    g.setColour (juce::Colour (0xff16110d));
    g.drawRoundedRectangle (body.reduced (1.5f), 9.0f, 4.0f);
    g.setColour (juce::Colour (0xff6d4d2f));
    g.drawRoundedRectangle (body.reduced (7.0f), 6.0f, 1.0f);
    g.setColour (paperLight.withAlpha (0.35f));
    g.drawRoundedRectangle (body.reduced (10.0f), 5.0f, 0.6f);

    const auto bolt = [&g] (float x, float y)
    {
        const auto centre = juce::Point<float> (x, y);
        g.setColour (juce::Colour (0xff2a2119));
        g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (centre));
        g.setColour (juce::Colour (0xffc4a576));
        g.drawEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (centre), 1.0f);
        g.drawLine (x - 3.0f, y - 3.0f, x + 3.0f, y + 3.0f, 1.0f);
        g.drawLine (x + 3.0f, y - 3.0f, x - 3.0f, y + 3.0f, 1.0f);
    };
    bolt (body.getX() + 18.0f, body.getY() + 18.0f);
    bolt (body.getRight() - 18.0f, body.getY() + 18.0f);
    bolt (body.getX() + 18.0f, body.getBottom() - 18.0f);
    bolt (body.getRight() - 18.0f, body.getBottom() - 18.0f);

    g.setColour (line.withAlpha (0.9f));
    g.drawHorizontalLine (86, body.getX() + 28.0f, body.getRight() - 28.0f);

    const auto drawControlCard = [&g] (juce::Rectangle<int> area)
    {
        const auto card = area.toFloat().reduced (3.0f);
        g.setColour (juce::Colour (0xffd3b37c).withAlpha (0.62f));
        g.fillRoundedRectangle (card, 7.0f);
        g.setColour (line);
        g.drawRoundedRectangle (card, 7.0f, 1.5f);
    };
    drawControlCard (frequencyKnob.getBounds());
    drawControlCard (qKnob.getBounds());
    drawControlCard (intensityKnob.getBounds());
    drawControlCard (mixKnob.getBounds());
}

void AllPassPhaseAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (26, 18);
    auto header = area.removeFromTop (58);

    brandLabel.setJustificationType (juce::Justification::left);
    brandLabel.setBounds (header.getX(), header.getY() + 2, 310, 39);
    subtitleLabel.setJustificationType (juce::Justification::left);
    subtitleLabel.setBounds (header.getX() + 320, header.getY() + 15, 180, 22);
    logoComponent.setBounds (header.getX() + 24, header.getY() + 6, 320, 54);

    const auto presetWidth = juce::jmin (500, juce::jmax (430, header.getWidth() / 2));
    auto presetArea = header.removeFromRight (presetWidth);
    const auto versionRow = presetArea.removeFromTop (16).withTrimmedRight (26);
    versionLabel.setBounds (versionRow);
    auto presetRow = presetArea.reduced (0, 2);
    renamePresetButton.setBounds (presetRow.removeFromRight (78));
    presetRow.removeFromRight (6);
    savePresetButton.setBounds (presetRow.removeFromRight (58));
    presetRow.removeFromRight (6);
    nextPresetButton.setBounds (presetRow.removeFromRight (32));
    presetRow.removeFromRight (4);
    previousPresetButton.setBounds (presetRow.removeFromRight (32));
    presetRow.removeFromRight (6);
    presetBox.setBounds (presetRow);

    area.removeFromTop (12);
    auto fieldArea = area.removeFromTop (juce::jmax (250, juce::roundToInt (area.getHeight() * 0.54f)));
    phaseField.setBounds (fieldArea);
    area.removeFromTop (14);

    const auto knobWidth = area.getWidth() / 4;
    frequencyKnob.setBounds (area.removeFromLeft (knobWidth).reduced (5, 0));
    qKnob.setBounds (area.removeFromLeft (knobWidth).reduced (5, 0));
    intensityKnob.setBounds (area.removeFromLeft (knobWidth).reduced (5, 0));
    mixKnob.setBounds (area.reduced (5, 0));
}
