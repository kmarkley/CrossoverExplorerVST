// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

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

class CrossoverExplorerEditor : public juce::AudioProcessorEditor {
public:
    explicit CrossoverExplorerEditor(CrossoverExplorerProcessor&);
    ~CrossoverExplorerEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    CrossoverExplorerProcessor& proc;

    // Top bar
    juce::ToggleButton bypassBtn { "Bypass" };
    juce::Label        xoverLabel { {}, "Crossover:" };
    juce::Slider       xoverSlider;
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAtt;
    juce::AudioProcessorValueTreeState::SliderAttachment xoverAtt;

    // Table row 0: output names (editable on double-click)
    juce::Label outputNameLabels[NUM_CH];

    // Table row 1: filter type
    juce::Label    filterRowHeader { {}, "Filter" };
    juce::ComboBox filterTypeCombos[NUM_CH];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterTypeAtts[NUM_CH];

    // Table rows 2–9: input name header labels
    juce::Label inputNameLabels[NUM_CH];

    // Table rows 2–9, columns 1–8: matrix cells
    std::unique_ptr<MatrixCell> cells[NUM_CH][NUM_CH];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrossoverExplorerEditor)
};
