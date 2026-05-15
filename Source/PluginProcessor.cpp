// SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

// ─────────────────────────────────────────────────────────────────────────────
// Parameter layout
// ─────────────────────────────────────────────────────────────────────────────

juce::AudioProcessorValueTreeState::ParameterLayout CrossoverExplorerProcessor::createParameterLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterBool>("bypass", "Bypass", false));

    // 8×8 routing matrix: one enable toggle and one gain parameter per cell
    for (int in = 0; in < NUM_CH; ++in) {
        for (int out = 0; out < NUM_CH; ++out) {
            layout.add(std::make_unique<juce::AudioParameterBool>(
                paramEnableID(in, out),
                "Enable " + juce::String(in) + "->" + juce::String(out),
                false));
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                paramGainID(in, out),
                "Gain " + juce::String(in) + "->" + juce::String(out),
                juce::NormalisableRange<float>(-24.0f, 6.0f, 0.1f),
                0.0f));
        }
    }

    // Skew factor 0.4 biases the slider toward the low end of 20–200 Hz,
    // giving finer resolution where subwoofer crossovers typically sit.
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "xover_freq", "Crossover Frequency",
        juce::NormalisableRange<float>(20.0f, 200.0f, 0.5f, 0.4f),
        80.0f));

    // Per-output filter type: 0 = LP4, 1 = AP, 2 = HP4
    juce::StringArray choices { "Low Pass", "All Pass", "High Pass" };
    for (int out = 0; out < NUM_CH; ++out) {
        layout.add(std::make_unique<juce::AudioParameterChoice>(
            paramFilterTypeID(out),
            "Filter " + juce::String(out),
            choices,
            1)); // default: All Pass (flat passthrough for unused outputs)
    }

    return layout;
}

// ─────────────────────────────────────────────────────────────────────────────
// Constructor
// ─────────────────────────────────────────────────────────────────────────────

CrossoverExplorerProcessor::CrossoverExplorerProcessor()
    : AudioProcessor(BusesProperties()
        .withInput ("Input",  juce::AudioChannelSet::discreteChannels(NUM_CH), true)
        .withOutput("Output", juce::AudioChannelSet::discreteChannels(NUM_CH), true))
    , apvts(*this, nullptr, "State", createParameterLayout())
{
    // Cache raw parameter pointers to avoid string-keyed APVTS lookup in processBlock.
    bypassParam    = dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter("bypass"));
    xoverFreqParam = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("xover_freq"));

    for (int in = 0; in < NUM_CH; ++in) {
        for (int out = 0; out < NUM_CH; ++out) {
            enableParams[in][out] = dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter(paramEnableID(in, out)));
            gainParams[in][out]   = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter(paramGainID(in, out)));
        }
    }
    for (int out = 0; out < NUM_CH; ++out)
        filterTypeParams[out] = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(paramFilterTypeID(out)));

    for (int i = 0; i < NUM_CH; ++i) {
        inputNames[i]  = "Input "  + juce::String(i + 1);
        outputNames[i] = "Output " + juce::String(i + 1);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Bus layout
// ─────────────────────────────────────────────────────────────────────────────

bool CrossoverExplorerProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    auto ch8 = juce::AudioChannelSet::discreteChannels(NUM_CH);
    return layouts.getMainInputChannelSet() == ch8
        && layouts.getMainOutputChannelSet() == ch8;
}

// ─────────────────────────────────────────────────────────────────────────────
// Prepare / Release
// ─────────────────────────────────────────────────────────────────────────────

void CrossoverExplorerProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    currentSampleRate = sampleRate;
    workBuffer.setSize(NUM_CH, samplesPerBlock);

    // Sentinel values force updateFilters() to write fresh coefficients on the
    // first processBlock call after prepare, avoiding stale coefficients.
    lastXoverFreq = -1.0;
    for (int out = 0; out < NUM_CH; ++out) {
        lastFilterTypes[out] = -1;
        biquads[out][0].reset();
        biquads[out][1].reset();
    }
    updateFilters();
}

// ─────────────────────────────────────────────────────────────────────────────
// Filter coefficient update
// ─────────────────────────────────────────────────────────────────────────────

void CrossoverExplorerProcessor::updateFilters() {
    double fc = xoverFreqParam->get();
    double fs = currentSampleRate;

    for (int out = 0; out < NUM_CH; ++out) {
        int type = filterTypeParams[out]->getIndex();
        bool freqChanged = std::abs(fc - lastXoverFreq) >= 0.01;
        bool typeChanged = (type != lastFilterTypes[out]);
        if (!freqChanged && !typeChanged) continue;

        switch (type) {
            case 0: // LP4: two cascaded Butterworth LP stages → 4th-order LR
                Filters::setLP(biquads[out][0], fc, fs);
                Filters::setLP(biquads[out][1], fc, fs);
                break;
            case 1: // AP: single 2nd-order allpass, phase-matched to LR4 LP+HP sum
                Filters::setAP(biquads[out][0], fc, fs);
                biquads[out][1].reset(); // stage 1 unused; reset avoids stale state
                break;
            default: // HP4: two cascaded Butterworth HP stages → 4th-order LR
                Filters::setHP(biquads[out][0], fc, fs);
                Filters::setHP(biquads[out][1], fc, fs);
                break;
        }
        lastFilterTypes[out] = type;
    }
    lastXoverFreq = fc;
}

// ─────────────────────────────────────────────────────────────────────────────
// processBlock — real-time audio engine
// ─────────────────────────────────────────────────────────────────────────────

void CrossoverExplorerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;

    if (bypassParam->get()) return; // hard passthrough: leave buffer untouched

    updateFilters();

    int numSamples = buffer.getNumSamples();
    int numIn  = getTotalNumInputChannels();
    int numOut = getTotalNumOutputChannels();

    // ── Matrix mix into work buffer ───────────────────────────────────────────
    // Accumulate enabled input→output contributions into workBuffer before
    // filtering.  Writing to a separate buffer prevents self-corruption when an
    // input feeds multiple outputs (a cell read from buffer would see its own
    // partially-summed result if we wrote back in-place).
    workBuffer.clear();
    auto& temp = workBuffer;

    for (int out = 0; out < numOut; ++out) {
        for (int in = 0; in < numIn; ++in) {
            if (enableParams[in][out]->get()) {
                float gain = juce::Decibels::decibelsToGain(gainParams[in][out]->get());
                temp.addFrom(out, 0, buffer, in, 0, numSamples, gain);
            }
        }
    }

    // ── Per-output filtering ──────────────────────────────────────────────────
    // AP uses one biquad stage; LP4 and HP4 cascade two stages for 4th-order rolloff.
    for (int out = 0; out < numOut; ++out) {
        float* data = temp.getWritePointer(out);
        int type = filterTypeParams[out]->getIndex();
        if (type == 1) { // AP: single stage
            for (int n = 0; n < numSamples; ++n)
                data[n] = biquads[out][0].process(data[n]);
        } else { // LP4 or HP4: two cascaded stages
            for (int n = 0; n < numSamples; ++n)
                data[n] = biquads[out][1].process(biquads[out][0].process(data[n]));
        }
    }

    // Copy filtered result back to the main buffer
    for (int out = 0; out < numOut; ++out)
        buffer.copyFrom(out, 0, temp, out, 0, numSamples);
}

// ─────────────────────────────────────────────────────────────────────────────
// State persistence — channel names stored alongside APVTS parameters.
// APVTS doesn't support string parameters, so names are appended as ValueTree
// properties on the same state tree before serialisation.
// ─────────────────────────────────────────────────────────────────────────────

void CrossoverExplorerProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    for (int i = 0; i < NUM_CH; ++i) {
        state.setProperty("inName_"  + juce::String(i), inputNames[i],  nullptr);
        state.setProperty("outName_" + juce::String(i), outputNames[i], nullptr);
    }
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void CrossoverExplorerProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml) return;
    auto state = juce::ValueTree::fromXml(*xml);
    apvts.replaceState(state);
    // Restore channel names, falling back to numbered defaults if absent
    for (int i = 0; i < NUM_CH; ++i) {
        inputNames[i]  = state.getProperty("inName_"  + juce::String(i), "Input "  + juce::String(i + 1));
        outputNames[i] = state.getProperty("outName_" + juce::String(i), "Output " + juce::String(i + 1));
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Editor factory / Plugin entry point
// ─────────────────────────────────────────────────────────────────────────────

juce::AudioProcessorEditor* CrossoverExplorerProcessor::createEditor() {
    return new CrossoverExplorerEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new CrossoverExplorerProcessor();
}
