// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// ─────────────────────────────────────────────────────────────────────────────
// MatrixCell — one cell in the input→output routing matrix.
//
// Owns an enable toggle (bound to AudioParameterBool) and a gain slider (bound
// to AudioParameterFloat) via APVTS attachments.  Paints a subtle border to
// delineate grid cells visually without cluttering the layout.
// ─────────────────────────────────────────────────────────────────────────────
class MatrixCell : public juce::Component {
public:
    MatrixCell(juce::AudioProcessorValueTreeState& apvts, int in, int out);
    void resized() override;
    void paint(juce::Graphics& g) override;

private:
    juce::ToggleButton enableBtn;
    juce::Slider       gainSlider;
    juce::AudioProcessorValueTreeState::ButtonAttachment enableAtt;
    juce::AudioProcessorValueTreeState::SliderAttachment gainAtt;
};

// ─────────────────────────────────────────────────────────────────────────────
// CrossoverExplorerEditor
//
// Layout (top to bottom):
//   Top bar  — Bypass toggle + shared crossover frequency slider
//   Row 0    — Output name labels (editable on double-click)
//   Row 1    — Per-output filter type combos (Low Pass / All Pass / High Pass)
//   Rows 2–9 — Input name label + 8 MatrixCells per row
// ─────────────────────────────────────────────────────────────────────────────
class CrossoverExplorerEditor : public juce::AudioProcessorEditor {
public:
    explicit CrossoverExplorerEditor(CrossoverExplorerProcessor&);
    ~CrossoverExplorerEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    CrossoverExplorerProcessor& proc;

    // ── Top bar ───────────────────────────────────────────────────────────────
    juce::ToggleButton bypassBtn { "Bypass" };
    juce::Label        xoverLabel { {}, "Crossover:" };
    juce::Slider       xoverSlider;
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAtt;
    juce::AudioProcessorValueTreeState::SliderAttachment xoverAtt;

    // ── Output name labels (row 0, editable on double-click) ─────────────────
    juce::Label outputNameLabels[NUM_CH];

    // ── Filter type row (row 1) ───────────────────────────────────────────────
    juce::Label    filterRowHeader { {}, "Filter" };
    juce::ComboBox filterTypeCombos[NUM_CH];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterTypeAtts[NUM_CH];

    // ── Input name labels (column 0, rows 2–9, editable on double-click) ─────
    juce::Label inputNameLabels[NUM_CH];

    // ── Routing matrix cells [input][output] ──────────────────────────────────
    std::unique_ptr<MatrixCell> cells[NUM_CH][NUM_CH];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrossoverExplorerEditor)
};
