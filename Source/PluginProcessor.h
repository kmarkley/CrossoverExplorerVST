// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <JuceHeader.h>
#include "Filters.h"

static constexpr int NUM_CH = 8;

// Shared parameter ID helpers (used by both processor and editor)
static inline juce::String paramEnableID(int in, int out) {
    return "enable_" + juce::String(in) + "_" + juce::String(out);
}
static inline juce::String paramGainID(int in, int out) {
    return "gain_" + juce::String(in) + "_" + juce::String(out);
}
static inline juce::String paramFilterTypeID(int out) {
    return "filter_type_" + juce::String(out);
}

class CrossoverExplorerProcessor : public juce::AudioProcessor {
public:
    CrossoverExplorerProcessor();
    ~CrossoverExplorerProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Crossover Explorer"; }
    bool acceptsMidi()  const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    juce::String inputNames[NUM_CH];
    juce::String outputNames[NUM_CH];

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateFilters();

    double currentSampleRate = 44100.0;
    juce::AudioBuffer<float> workBuffer;
    double lastXoverFreq = -1.0;
    int    lastFilterTypes[NUM_CH] = { -1,-1,-1,-1,-1,-1,-1,-1 };

    Biquad biquads[NUM_CH][2]; // [output][cascade stage]

    juce::AudioParameterBool*   bypassParam   = nullptr;
    juce::AudioParameterBool*   enableParams[NUM_CH][NUM_CH] = {};
    juce::AudioParameterFloat*  gainParams[NUM_CH][NUM_CH]   = {};
    juce::AudioParameterFloat*  xoverFreqParam = nullptr;
    juce::AudioParameterChoice* filterTypeParams[NUM_CH]     = {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrossoverExplorerProcessor)
};
