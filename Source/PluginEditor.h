// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// ─────────────────────────────────────────────────────────────────────────────
// VoidVendor LookAndFeel – candy/tobacco dark aesthetic
// ─────────────────────────────────────────────────────────────────────────────
class VoidVendorLAF : public juce::LookAndFeel_V4
{
public:
    // Colours
    static constexpr uint32 BG_DARK     = 0xff080008;
    static constexpr uint32 BG_SECTION  = 0xff120010;
    static constexpr uint32 ACCENT_PINK = 0xffff2d78;
    static constexpr uint32 ACCENT_YELL = 0xfff5e642;
    static constexpr uint32 ACCENT_MINT = 0xff00ffcc;
    static constexpr uint32 ACCENT_BLUE = 0xff3daeff;
    static constexpr uint32 TEXT_MAIN   = 0xffe8d5ff;
    static constexpr uint32 TEXT_DIM    = 0xff886699;
    static constexpr uint32 KNOB_TRACK  = 0xff3d0030;

    VoidVendorLAF();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&,
                                const juce::Colour& backgroundColour,
                                bool shouldDrawButtonAsHighlighted,
                                bool shouldDrawButtonAsDown) override;

    juce::Font getLabelFont (juce::Label&)  override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;

    // Knob accent colour per section (set before creation)
    juce::Colour knobAccent { juce::Colour (ACCENT_PINK) };
};

// ─────────────────────────────────────────────────────────────────────────────
// Labelled knob component
// ─────────────────────────────────────────────────────────────────────────────
class LabelledKnob : public juce::Component
{
public:
    juce::Slider slider;
    juce::Label  label;

    LabelledKnob (const juce::String& labelText,
                  juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& paramID,
                  VoidVendorLAF& laf);

    void resized() override;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment_;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LabelledKnob)
};

// ─────────────────────────────────────────────────────────────────────────────
// Section panel with title bar
// ─────────────────────────────────────────────────────────────────────────────
class SectionPanel : public juce::Component
{
public:
    explicit SectionPanel (const juce::String& title, juce::Colour accent);
    void paint (juce::Graphics&) override;

private:
    juce::String title_;
    juce::Colour accent_;
};

// ─────────────────────────────────────────────────────────────────────────────
// Main Editor
// ─────────────────────────────────────────────────────────────────────────────
class CandyMachineCollapseEditor : public juce::AudioProcessorEditor
{
public:
    explicit CandyMachineCollapseEditor (CandyMachineCollapseProcessor&);
    ~CandyMachineCollapseEditor() override;

    void paint   (juce::Graphics&) override;
    void resized () override;

private:
    CandyMachineCollapseProcessor& processor_;
    VoidVendorLAF                  laf_;

    // ── Preset bar ───────────────────────────────────────────────────────────
    juce::ComboBox   presetBox_;
    juce::TextButton prevBtn_  { "<" };
    juce::TextButton nextBtn_  { ">" };
    juce::TextButton saveBtn_  { "SAVE" };
    juce::TextEditor saveNameEdit_;

    // ── Pitch section ─────────────────────────────────────────────────────────
    SectionPanel pitchPanel_    { "PITCH MANGLE",   juce::Colour (VoidVendorLAF::ACCENT_PINK) };
    LabelledKnob pitchSemi_,  pitchFine_, pitchCrunch_, pitchBits_;

    // ── Formant section ───────────────────────────────────────────────────────
    SectionPanel formPanel_     { "FORMANT",         juce::Colour (VoidVendorLAF::ACCENT_MINT) };
    LabelledKnob formShift_,  formAmt_;

    // ── Sugar Rush section ────────────────────────────────────────────────────
    SectionPanel sugarPanel_    { "SUGAR RUSH",      juce::Colour (VoidVendorLAF::ACCENT_YELL) };
    LabelledKnob sugRate_,    sugDepth_, sugChaos_, sugHold_;

    // ── Voice Steal section ───────────────────────────────────────────────────
    SectionPanel stealPanel_    { "VOICE STEAL",     juce::Colour (VoidVendorLAF::ACCENT_BLUE) };
    LabelledKnob stealProb_,  stealLen_, stealDecay_;
    juce::ToggleButton stealRevBtn_ { "REV" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> stealRevAttach_;

    // ── Crusty Chorus section ─────────────────────────────────────────────────
    SectionPanel choPanel_      { "CRUSTY CHORUS",   juce::Colour (VoidVendorLAF::ACCENT_PINK) };
    LabelledKnob choRate_,    choDepth_, choCrunch_, choMix_;

    // ── Master section ────────────────────────────────────────────────────────
    SectionPanel masterPanel_   { "MASTER",          juce::Colour (VoidVendorLAF::ACCENT_MINT) };
    LabelledKnob outGain_,    dryWet_;

    void rebuildPresetList();
    void onSavePreset();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CandyMachineCollapseEditor)
};
