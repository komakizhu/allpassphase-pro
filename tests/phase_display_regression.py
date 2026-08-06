#!/usr/bin/env python3
"""Small source-level regression checks for the editor-only phase display.

The editor's PhaseField is a private JUCE component, so there is no standalone
runtime test seam without changing the plugin architecture. These checks keep
the two fixed display contracts visible in CI and fail if the old code shape
is restored.
"""

from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parents[1]
HEADER = (ROOT / "PluginEditor.h").read_text(encoding="utf-8")
SOURCE = (ROOT / "PluginEditor.cpp").read_text(encoding="utf-8")

failures = []

if "bool phaseEntryAnimationActive = false;" not in HEADER:
    failures.append("PhaseField has no explicit 0-to-1 entry-animation state")

for field in ("phaseEntryProgress", "previousTargetPasses", "pendingPhasePasses"):
    if f"float {field}" not in HEADER:
        failures.append(f"PhaseField has no independent {field} state")

if "float phaseDisplayQ" not in HEADER:
    failures.append("PhaseField has no independent smoothed Q display state")

if "const auto safeStageQ = juce::jmax (0.001f, stageQ);" not in SOURCE:
    failures.append("phaseAtFrequency does not clamp Q to the DSP-safe minimum")

if "2.0f * safeStageQ" not in SOURCE:
    failures.append("phaseAtFrequency still divides by the raw Q value")

if "1.0f / displayQ" not in SOURCE:
    failures.append("bandwidth display calculation does not use the safe display Q")

if "effectiveQForDisplay" not in SOURCE:
    failures.append("editor does not use the shared effective-Q display helper")

if "qToDisplayString" not in SOURCE:
    failures.append("editor does not use the shared Q display formatter")

if "phaseAtFrequency (hz, displayQ, centreFrequency)" not in SOURCE:
    failures.append("phase curve does not use the effective DSP-safe Q")

if "const auto enteredHigherStages" not in SOURCE:
    failures.append("entry animation is not triggered by a target-value crossing")

if "phaseEntryProgress = 0.0f;" not in SOURCE:
    failures.append("entry animation does not restart from a clean 0-to-1 progress state")

if "pendingPhasePasses = targetPasses;" not in SOURCE:
    failures.append("higher-stage target changes are not latched while entry runs")

if "if (phaseEntryAnimationActive && targetPasses > 1.0f)" not in SOURCE:
    failures.append("updateVisuals has no staged entry animation before integer passes")
elif "1.0f - phaseDisplayPasses" not in SOURCE:
    if "1.0f - phaseEntryProgress" not in SOURCE:
        failures.append("entry animation does not ease the display through one stage")

if "const auto isZeroQ" in SOURCE:
    failures.append("legacy Q=0 flat-baseline branch is still forcing the display to zero")

if "phaseReference" not in SOURCE:
    failures.append("phase curve no longer removes the constant low-frequency phase reference")

if "phaseDisplayQ += (targetQ - phaseDisplayQ) * smoothing;" not in SOURCE:
    failures.append("Q display state is not smoothed independently in both directions")

if "effectiveQForDisplay (phaseDisplayQ)" not in SOURCE:
    failures.append("phase curve does not use the independent smoothed Q display state")

for symbol in ("const auto curveScalePasses", "const auto gridTargetPasses",
               "const auto gridScalePasses", "const auto gridMinimumDegrees",
               "const auto gridYForPhase"):
    if symbol not in SOURCE:
        failures.append(f"phase graph is missing independent {symbol[10:]} logic")

grid_start = SOURCE.find("const auto gridPhaseSpan")
grid_end = SOURCE.find("for (const auto hz")
if grid_start != -1 and grid_end != -1 and grid_end > grid_start:
    grid_section = SOURCE[grid_start:grid_end]
    for coupled_state in ("phaseEntryProgress", "phaseDisplayPasses", "const auto passes"):
        if coupled_state in grid_section:
            failures.append(f"phase background grid is still coupled to {coupled_state}")

if "yForPhase (phases" not in SOURCE:
    failures.append("phase curve does not use its independent curve scale")

PROCESSOR = (ROOT / "PluginProcessor.cpp").read_text(encoding="utf-8")
HEADER_PROCESSOR = (ROOT / "PluginProcessor.h").read_text(encoding="utf-8")

for symbol in ("effectiveQForDisplay", "qToDisplayString"):
    if f"{symbol}" not in HEADER_PROCESSOR or f"AllPassPhaseAudioProcessor::{symbol}" not in PROCESSOR:
        failures.append(f"processor is missing shared {symbol} implementation")

if "juce::String (effectiveQ, effectiveQ < 0.01f ? 3 : 2)" not in PROCESSOR:
    failures.append("Q display formatter does not expose the 0.001 floor with three decimals")

if failures:
    print("phase display regression check: FAIL")
    for failure in failures:
        print(f"- {failure}")
    sys.exit(1)

print("phase display regression check: PASS")
