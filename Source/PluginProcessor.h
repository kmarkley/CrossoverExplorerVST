// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <JuceHeader.h>
#include "Filters.h"

static constexpr int NUM_CH = 8; ///< Fixed 8-in / 8-out discrete channel count

// ─────────────────────────────────────────────────────────────────────────────
// Parameter ID helpers — generate APVTS parameter IDs for the routing matrix
// and per-output filter types.  Shared by both processor and editor so both
// sides reference identical string keys without risk of mismatch.
// ─────────────────────────────────────────────────────────────────────────────
static inline juce::String paramEnableID(int in, int out) {
    return "enable_" + juce::String(in) + "_" + juce::String(out);
}
static inline juce::String paramGainID(int in, int out) {
    return "gain_" + juce::String(in) + "_" + juce::String(out);
}
static inline juce::String paramFilterTypeID(int out) {
    return "filter_type_" + juce::String(out);
}

// ─────────────────────────────────────────────────────────────────────────────
// CrossoverExplorerProcessor
//
// 8-in / 8-out VST3 plugin for auditioning speaker/subwoofer crossover setups.
// Each input→output cell in the routing matrix has an independent enable toggle
// and gain trim (−24 to +6 dB).  Each output has its own per-output filter
// (LP4, AP, or HP4), all sharing a single crossover frequency (20–200 Hz).
// ─────────────────────────────────────────────────────────────────────────────
class CrossoverExplorerProcessor : public juce::AudioProcessor {
public:
    CrossoverExplorerProcessor();
    ~CrossoverExplorerProcessor() override = default;

    // ── AudioProcessor interface ─────────────────────────────────────────────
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

    // ── Parameter tree ───────────────────────────────────────────────────────
    juce::AudioProcessorValueTreeState apvts;

    // ── Channel name strings (persisted in state, editable from the UI) ──────
    // Stored here rather than in the editor so they survive editor close/reopen
    // and are saved with the session via getStateInformation.
    juce::String inputNames[NUM_CH];
    juce::String outputNames[NUM_CH];

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    /// Recompute biquad coefficients when crossover frequency or filter type changes.
    /// Called from prepareToPlay and at the start of each processBlock.
    void updateFilters();

    // ── Runtime state ─────────────────────────────────────────────────────────
    double currentSampleRate = 44100.0;
    juce::AudioBuffer<float> workBuffer;          ///< scratch buffer for the matrix sum
    double lastXoverFreq = -1.0;                  ///< sentinel: force coeff write on first block
    int    lastFilterTypes[NUM_CH] = { -1,-1,-1,-1,-1,-1,-1,-1 }; ///< per-output type cache

    // ── Per-output LR4 biquad pairs ───────────────────────────────────────────
    // [output][cascade stage]: two active stages for LP4/HP4, one for AP.
    Biquad biquads[NUM_CH][2];

    // ── Cached parameter pointers (avoid string lookup in processBlock) ───────
    juce::AudioParameterBool*   bypassParam   = nullptr;
    juce::AudioParameterBool*   enableParams[NUM_CH][NUM_CH] = {};
    juce::AudioParameterFloat*  gainParams[NUM_CH][NUM_CH]   = {};
    juce::AudioParameterFloat*  xoverFreqParam = nullptr;
    juce::AudioParameterChoice* filterTypeParams[NUM_CH]     = {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrossoverExplorerProcessor)
};
