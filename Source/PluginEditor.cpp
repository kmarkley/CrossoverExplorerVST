// SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginEditor.h"

// ─────────────────────────────────────────────────────────────────────────────
// MatrixCell
// ─────────────────────────────────────────────────────────────────────────────

MatrixCell::MatrixCell(juce::AudioProcessorValueTreeState& apvts, int in, int out)
    : enableAtt(apvts, paramEnableID(in, out), enableBtn)
    , gainAtt  (apvts, paramGainID  (in, out), gainSlider)
{
    enableBtn.setButtonText({});
    addAndMakeVisible(enableBtn);

    gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    gainSlider.setPopupDisplayEnabled(true, false, nullptr); // show value on drag
    gainSlider.setTextValueSuffix(" dB");
    addAndMakeVisible(gainSlider);
}

void MatrixCell::resized() {
    auto r = getLocalBounds().reduced(2);
    auto toggle = r.removeFromLeft(22);
    enableBtn.setBounds(toggle.withSizeKeepingCentre(22, 22));
    r.removeFromLeft(2);
    gainSlider.setBounds(r);
}

void MatrixCell::paint(juce::Graphics& g) {
    // Subtle border to delineate cells without drawing heavy grid lines
    g.setColour(juce::Colours::grey.withAlpha(0.25f));
    g.drawRect(getLocalBounds(), 1);
}

// ─────────────────────────────────────────────────────────────────────────────
// Editor
// ─────────────────────────────────────────────────────────────────────────────

static const juce::Colour kBg     { 0xff1e1e1e };
static const juce::Colour kGrid   { 0xff3a3a3a };
static const juce::Colour kHeader { 0xff2d2d2d };
static const juce::Colour kText   { 0xffe0e0e0 };

CrossoverExplorerEditor::CrossoverExplorerEditor(CrossoverExplorerProcessor& p)
    : AudioProcessorEditor(&p)
    , proc(p)
    , bypassAtt(p.apvts, "bypass",     bypassBtn)
    , xoverAtt (p.apvts, "xover_freq", xoverSlider)
{
    // ── Crossover slider ──────────────────────────────────────────────────────
    xoverSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    xoverSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 20);
    xoverSlider.setTextValueSuffix(" Hz");
    addAndMakeVisible(bypassBtn);
    addAndMakeVisible(xoverLabel);
    addAndMakeVisible(xoverSlider);

    // ── Output name labels (editable on double-click) ─────────────────────────
    for (int out = 0; out < NUM_CH; ++out) {
        outputNameLabels[out].setText(proc.outputNames[out], juce::dontSendNotification);
        outputNameLabels[out].setEditable(false, true, false);
        outputNameLabels[out].setJustificationType(juce::Justification::centred);
        outputNameLabels[out].setColour(juce::Label::textColourId,       kText);
        outputNameLabels[out].setColour(juce::Label::backgroundColourId, kHeader);
        outputNameLabels[out].onTextChange = [this, out]() {
            proc.outputNames[out] = outputNameLabels[out].getText();
        };
        addAndMakeVisible(outputNameLabels[out]);
    }

    // ── Filter type row ───────────────────────────────────────────────────────
    filterRowHeader.setJustificationType(juce::Justification::centred);
    filterRowHeader.setColour(juce::Label::textColourId,       kText);
    filterRowHeader.setColour(juce::Label::backgroundColourId, kHeader);
    addAndMakeVisible(filterRowHeader);

    juce::StringArray filterChoices { "Low Pass", "All Pass", "High Pass" };
    for (int out = 0; out < NUM_CH; ++out) {
        for (int i = 0; i < filterChoices.size(); ++i)
            filterTypeCombos[out].addItem(filterChoices[i], i + 1);
        filterTypeAtts[out] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            p.apvts, paramFilterTypeID(out), filterTypeCombos[out]);
        addAndMakeVisible(filterTypeCombos[out]);
    }

    // ── Input name labels (editable on double-click) ──────────────────────────
    for (int in = 0; in < NUM_CH; ++in) {
        inputNameLabels[in].setText(proc.inputNames[in], juce::dontSendNotification);
        inputNameLabels[in].setEditable(false, true, false);
        inputNameLabels[in].setJustificationType(juce::Justification::centredLeft);
        inputNameLabels[in].setColour(juce::Label::textColourId,       kText);
        inputNameLabels[in].setColour(juce::Label::backgroundColourId, kHeader);
        inputNameLabels[in].onTextChange = [this, in]() {
            proc.inputNames[in] = inputNameLabels[in].getText();
        };
        addAndMakeVisible(inputNameLabels[in]);
    }

    // ── Routing matrix cells ──────────────────────────────────────────────────
    for (int in = 0; in < NUM_CH; ++in)
        for (int out = 0; out < NUM_CH; ++out) {
            cells[in][out] = std::make_unique<MatrixCell>(p.apvts, in, out);
            addAndMakeVisible(*cells[in][out]);
        }

    setSize(760, 530);
}

CrossoverExplorerEditor::~CrossoverExplorerEditor() {}

// ── Paint ─────────────────────────────────────────────────────────────────────

void CrossoverExplorerEditor::paint(juce::Graphics& g) {
    g.fillAll(kBg);

    // Separator below top bar
    g.setColour(kGrid);
    g.drawHorizontalLine(40, 0.0f, (float)getWidth());
}

// ── Layout ────────────────────────────────────────────────────────────────────

void CrossoverExplorerEditor::resized() {
    auto bounds = getLocalBounds();

    const int topBarH    = 40;
    const int headerColW = 110;  ///< left column width for row/column header labels
    const int outNameRowH = 30;
    const int filterRowH  = 30;
    const int cellH = (bounds.getHeight() - topBarH - outNameRowH - filterRowH) / NUM_CH;

    // ── Top bar ───────────────────────────────────────────────────────────────
    auto topBar = bounds.removeFromTop(topBarH).reduced(6, 6);
    bypassBtn.setBounds(topBar.removeFromLeft(70));
    topBar.removeFromLeft(10);
    xoverLabel.setBounds(topBar.removeFromLeft(90));
    xoverSlider.setBounds(topBar);

    // ── Table area ────────────────────────────────────────────────────────────
    // Layout: headerColW + 8 equal columns filling the remaining width.
    int tableW = bounds.getWidth();
    int colW   = (tableW - headerColW) / NUM_CH;

    // Row 0: output names
    {
        auto row = bounds.removeFromTop(outNameRowH);
        row.removeFromLeft(headerColW); // blank corner above input header column
        for (int out = 0; out < NUM_CH; ++out)
            outputNameLabels[out].setBounds(row.removeFromLeft(colW));
    }

    // Row 1: per-output filter type combos
    {
        auto row = bounds.removeFromTop(filterRowH);
        filterRowHeader.setBounds(row.removeFromLeft(headerColW));
        for (int out = 0; out < NUM_CH; ++out)
            filterTypeCombos[out].setBounds(row.removeFromLeft(colW).reduced(2, 4));
    }

    // Rows 2–9: input name label + matrix cells
    for (int in = 0; in < NUM_CH; ++in) {
        auto row = bounds.removeFromTop(cellH);
        inputNameLabels[in].setBounds(row.removeFromLeft(headerColW).reduced(2, 2));
        for (int out = 0; out < NUM_CH; ++out)
            cells[in][out]->setBounds(row.removeFromLeft(colW));
    }
}
