// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#include "PluginEditor.h"

using namespace ParamID;
using Colour  = juce::Colour;
using uint32  = juce::uint32;

// ─────────────────────────────────────────────────────────────────────────────
// VoidVendorLAF
// ─────────────────────────────────────────────────────────────────────────────
VoidVendorLAF::VoidVendorLAF()
{
    setColour (juce::Label::textColourId,            Colour (TEXT_MAIN));
    setColour (juce::Slider::textBoxTextColourId,    Colour (TEXT_DIM));
    setColour (juce::Slider::textBoxOutlineColourId, Colour (0x00000000));
    setColour (juce::Slider::textBoxBackgroundColourId, Colour (0x00000000));
    setColour (juce::ComboBox::backgroundColourId,   Colour (BG_SECTION));
    setColour (juce::ComboBox::outlineColourId,      Colour (ACCENT_PINK));
    setColour (juce::ComboBox::textColourId,         Colour (TEXT_MAIN));
    setColour (juce::ComboBox::arrowColourId,        Colour (ACCENT_PINK));
    setColour (juce::PopupMenu::backgroundColourId,  Colour (0xff1a0018));
    setColour (juce::PopupMenu::textColourId,        Colour (TEXT_MAIN));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (ACCENT_PINK).withAlpha (0.3f));
    setColour (juce::TextEditor::backgroundColourId, Colour (BG_SECTION));
    setColour (juce::TextEditor::textColourId,       Colour (TEXT_MAIN));
    setColour (juce::TextEditor::outlineColourId,    Colour (ACCENT_PINK));
}

void VoidVendorLAF::drawRotarySlider (juce::Graphics& g,
                                       int x, int y, int w, int h,
                                       float sliderPos,
                                       float startAngle, float endAngle,
                                       juce::Slider& /*slider*/)
{
    auto bounds  = juce::Rectangle<float> ((float)x, (float)y, (float)w, (float)h).reduced (6.0f);
    auto centreX = bounds.getCentreX();
    auto centreY = bounds.getCentreY();
    auto radius  = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;

    // Track ring
    {
        juce::Path track;
        track.addCentredArc (centreX, centreY, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour (Colour (KNOB_TRACK));
        g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    // Value arc
    {
        float angle = startAngle + sliderPos * (endAngle - startAngle);
        juce::Path arc;
        arc.addCentredArc (centreX, centreY, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (knobAccent);
        g.strokePath (arc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // Knob body
    float innerR = radius * 0.65f;
    g.setColour (Colour (0xff1e0020));
    g.fillEllipse (centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

    // Knob rim
    g.setColour (knobAccent.withAlpha (0.6f));
    g.drawEllipse (centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f, 1.5f);

    // Indicator line
    {
        float angle = startAngle + sliderPos * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
        float lx    = centreX + std::cos (angle) * innerR * 0.65f;
        float ly    = centreY + std::sin (angle) * innerR * 0.65f;
        g.setColour (knobAccent);
        g.drawLine (centreX, centreY, lx, ly, 2.0f);
    }
}

void VoidVendorLAF::drawButtonBackground (juce::Graphics& g,
                                           juce::Button& btn,
                                           const juce::Colour&,
                                           bool highlighted, bool down)
{
    auto bounds = btn.getLocalBounds().toFloat().reduced (1.0f);
    Colour fill = Colour (BG_SECTION);
    if (down)       fill = Colour (ACCENT_PINK).withAlpha (0.6f);
    else if (highlighted) fill = Colour (ACCENT_PINK).withAlpha (0.2f);

    g.setColour (fill);
    g.fillRoundedRectangle (bounds, 3.0f);

    g.setColour (Colour (ACCENT_PINK).withAlpha (btn.getToggleState() ? 1.0f : 0.5f));
    g.drawRoundedRectangle (bounds, 3.0f, 1.5f);
}

juce::Font VoidVendorLAF::getLabelFont (juce::Label&)
{
    return juce::Font (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain);
}

juce::Font VoidVendorLAF::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain);
}

// ─────────────────────────────────────────────────────────────────────────────
// LabelledKnob
// ─────────────────────────────────────────────────────────────────────────────
LabelledKnob::LabelledKnob (const juce::String& labelText,
                              juce::AudioProcessorValueTreeState& apvts,
                              const juce::String& paramID,
                              VoidVendorLAF& laf)
{
    slider.setSliderStyle  (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 14);
    slider.setLookAndFeel  (&laf);
    addAndMakeVisible (slider);

    label.setText (labelText, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 9.0f, juce::Font::plain));
    label.setColour (juce::Label::textColourId, Colour (VoidVendorLAF::TEXT_DIM));
    addAndMakeVisible (label);

    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
                      (apvts, paramID, slider);
}

void LabelledKnob::resized()
{
    auto b = getLocalBounds();
    label.setBounds  (b.removeFromBottom (14));
    slider.setBounds (b);
}

// ─────────────────────────────────────────────────────────────────────────────
// SectionPanel
// ─────────────────────────────────────────────────────────────────────────────
SectionPanel::SectionPanel (const juce::String& title, Colour accent)
    : title_ (title), accent_ (accent) {}

void SectionPanel::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background
    g.setColour (Colour (VoidVendorLAF::BG_SECTION));
    g.fillRoundedRectangle (bounds, 5.0f);

    // Border
    g.setColour (accent_.withAlpha (0.45f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 5.0f, 1.0f);

    // Title strip
    auto titleR = bounds.removeFromTop (18.0f);
    g.setColour (accent_.withAlpha (0.18f));
    g.fillRect (titleR);

    g.setColour (accent_);
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 9.5f, juce::Font::bold));
    g.drawText (title_, titleR.toNearestInt(), juce::Justification::centred);
}

// ─────────────────────────────────────────────────────────────────────────────
// Editor
// ─────────────────────────────────────────────────────────────────────────────
CandyMachineCollapseEditor::CandyMachineCollapseEditor (CandyMachineCollapseProcessor& proc)
    : AudioProcessorEditor (&proc),
      processor_ (proc),
      // Pitch knobs
      pitchSemi_   ("SEMI",    proc.getAPVTS(), PITCH_SEMI,   laf_),
      pitchFine_   ("FINE",    proc.getAPVTS(), PITCH_FINE,   laf_),
      pitchCrunch_ ("CRUNCH",  proc.getAPVTS(), PITCH_CRUNCH, laf_),
      pitchBits_   ("BITS",    proc.getAPVTS(), PITCH_BITS,   laf_),
      // Formant knobs
      formShift_   ("SHIFT",   proc.getAPVTS(), FORM_SHIFT,   laf_),
      formAmt_     ("AMOUNT",  proc.getAPVTS(), FORM_AMT,     laf_),
      // Sugar Rush knobs
      sugRate_     ("RATE",    proc.getAPVTS(), SUG_RATE,     laf_),
      sugDepth_    ("DEPTH",   proc.getAPVTS(), SUG_DEPTH,    laf_),
      sugChaos_    ("CHAOS",   proc.getAPVTS(), SUG_CHAOS,    laf_),
      sugHold_     ("HOLD",    proc.getAPVTS(), SUG_HOLD,     laf_),
      // Voice Steal knobs
      stealProb_   ("PROB",    proc.getAPVTS(), STEAL_PROB,   laf_),
      stealLen_    ("LENGTH",  proc.getAPVTS(), STEAL_LEN,    laf_),
      stealDecay_  ("DECAY",   proc.getAPVTS(), STEAL_DECAY,  laf_),
      // Chorus knobs
      choRate_     ("RATE",    proc.getAPVTS(), CHO_RATE,     laf_),
      choDepth_    ("DEPTH",   proc.getAPVTS(), CHO_DEPTH,    laf_),
      choCrunch_   ("CRUNCH",  proc.getAPVTS(), CHO_CRUNCH,   laf_),
      choMix_      ("MIX",     proc.getAPVTS(), CHO_MIX,      laf_),
      // Master knobs
      outGain_     ("GAIN",    proc.getAPVTS(), OUT_GAIN,     laf_),
      dryWet_      ("DRY/WET", proc.getAPVTS(), DRY_WET,      laf_)
{
    setLookAndFeel (&laf_);
    setSize (840, 480);

    // ── Preset bar ─────────────────────────────────────────────────────────────
    addAndMakeVisible (prevBtn_);
    addAndMakeVisible (nextBtn_);
    addAndMakeVisible (presetBox_);
    addAndMakeVisible (saveNameEdit_);
    addAndMakeVisible (saveBtn_);

    saveNameEdit_.setTextToShowWhenEmpty ("preset name...", Colour (VoidVendorLAF::TEXT_DIM));
    saveNameEdit_.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));

    rebuildPresetList();
    presetBox_.onChange = [this] {
        processor_.getPresets().loadPreset (presetBox_.getSelectedItemIndex());
    };

    prevBtn_.onClick = [this] {
        processor_.getPresets().loadPrevPreset();
        rebuildPresetList();
        presetBox_.setSelectedItemIndex (processor_.getPresets().getCurrentIndex(),
                                          juce::dontSendNotification);
    };
    nextBtn_.onClick = [this] {
        processor_.getPresets().loadNextPreset();
        rebuildPresetList();
        presetBox_.setSelectedItemIndex (processor_.getPresets().getCurrentIndex(),
                                          juce::dontSendNotification);
    };
    saveBtn_.onClick = [this] { onSavePreset(); };

    processor_.getPresets().onPresetListChanged = [this] { rebuildPresetList(); };

    // ── Pitch section ──────────────────────────────────────────────────────────
    addAndMakeVisible (pitchPanel_);
    addAndMakeVisible (pitchSemi_);
    addAndMakeVisible (pitchFine_);
    addAndMakeVisible (pitchCrunch_);
    addAndMakeVisible (pitchBits_);

    // ── Formant section ────────────────────────────────────────────────────────
    addAndMakeVisible (formPanel_);
    addAndMakeVisible (formShift_);
    addAndMakeVisible (formAmt_);

    // ── Sugar Rush section ─────────────────────────────────────────────────────
    addAndMakeVisible (sugarPanel_);
    addAndMakeVisible (sugRate_);
    addAndMakeVisible (sugDepth_);
    addAndMakeVisible (sugChaos_);
    addAndMakeVisible (sugHold_);

    // ── Voice Steal section ────────────────────────────────────────────────────
    addAndMakeVisible (stealPanel_);
    addAndMakeVisible (stealProb_);
    addAndMakeVisible (stealLen_);
    addAndMakeVisible (stealDecay_);
    stealRevBtn_.setLookAndFeel (&laf_);
    addAndMakeVisible (stealRevBtn_);
    stealRevAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>
                          (proc.getAPVTS(), STEAL_REV, stealRevBtn_);

    // ── Chorus section ─────────────────────────────────────────────────────────
    addAndMakeVisible (choPanel_);
    addAndMakeVisible (choRate_);
    addAndMakeVisible (choDepth_);
    addAndMakeVisible (choCrunch_);
    addAndMakeVisible (choMix_);

    // ── Master section ─────────────────────────────────────────────────────────
    addAndMakeVisible (masterPanel_);
    addAndMakeVisible (outGain_);
    addAndMakeVisible (dryWet_);

    // Set accent colours per section
    laf_.knobAccent = Colour (VoidVendorLAF::ACCENT_PINK);
}

CandyMachineCollapseEditor::~CandyMachineCollapseEditor()
{
    setLookAndFeel (nullptr);
    stealRevBtn_.setLookAndFeel (nullptr);
    processor_.getPresets().onPresetListChanged = nullptr;
}

void CandyMachineCollapseEditor::rebuildPresetList()
{
    presetBox_.clear (juce::dontSendNotification);
    auto names = processor_.getPresets().getPresetNames();
    for (int i = 0; i < names.size(); ++i)
        presetBox_.addItem (names[i], i + 1);
    presetBox_.setSelectedItemIndex (processor_.getPresets().getCurrentIndex(),
                                      juce::dontSendNotification);
}

void CandyMachineCollapseEditor::onSavePreset()
{
    juce::String name = saveNameEdit_.getText().trim();
    if (name.isEmpty()) name = "My Preset";
    processor_.getPresets().saveUserPreset (name);
    saveNameEdit_.clear();
}

void CandyMachineCollapseEditor::paint (juce::Graphics& g)
{
    // Main background – gradient from deep purple to near-black
    juce::ColourGradient bg (Colour (0xff0e0012), 0.0f, 0.0f,
                              Colour (0xff050005), (float)getWidth(), (float)getHeight(),
                              false);
    g.setGradientFill (bg);
    g.fillAll();

    // Header area
    g.setColour (Colour (VoidVendorLAF::BG_SECTION));
    g.fillRect (0, 0, getWidth(), 52);

    // Logo text
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 16.0f, juce::Font::bold));
    g.setColour (Colour (VoidVendorLAF::ACCENT_PINK));
    g.drawText ("CANDY", 12, 8, 80, 20, juce::Justification::left);
    g.setColour (Colour (VoidVendorLAF::ACCENT_YELL));
    g.drawText ("MACHINE", 12, 26, 90, 16, juce::Justification::left);
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 9.0f, juce::Font::plain));
    g.setColour (Colour (VoidVendorLAF::TEXT_DIM));
    g.drawText ("COLLAPSE  //  VOIDVENDOR", 12, 42, 200, 10, juce::Justification::left);

    // Bottom divider
    g.setColour (Colour (VoidVendorLAF::ACCENT_PINK).withAlpha (0.3f));
    g.drawHorizontalLine (51, 0, (float)getWidth());
}

void CandyMachineCollapseEditor::resized()
{
    constexpr int PAD    = 6;
    constexpr int HDR    = 52;
    constexpr int PRESET_H = 24;

    // ── Preset bar (inside header) ─────────────────────────────────────────────
    int px = 120;
    prevBtn_.setBounds   (px, 14, 22, PRESET_H); px += 24;
    presetBox_.setBounds (px, 14, 220, PRESET_H); px += 224;
    nextBtn_.setBounds   (px, 14, 22, PRESET_H); px += 28;
    saveNameEdit_.setBounds (px, 14, 140, PRESET_H); px += 144;
    saveBtn_.setBounds      (px, 14, 50, PRESET_H);

    // ── Layout constants ───────────────────────────────────────────────────────
    int y0 = HDR + PAD;
    int totalH = getHeight() - HDR - PAD * 2;
    int rowH   = (totalH - PAD) / 2;
    int knobW  = 62;
    int knobH  = 70;

    // ── Row 1 ──────────────────────────────────────────────────────────────────
    // Pitch (4 knobs): x=PAD, width=knobW*4+10
    {
        int pw = knobW * 4 + 14;
        pitchPanel_.setBounds (PAD, y0, pw, rowH);
        int kx = PAD + 5;
        for (auto* k : { &pitchSemi_, &pitchFine_, &pitchCrunch_, &pitchBits_ })
        {
            k->setBounds (kx, y0 + 22, knobW, knobH);
            kx += knobW + 2;
        }
    }

    // Formant (2 knobs): after pitch
    {
        int fx = PAD + knobW * 4 + 14 + PAD;
        int fw = knobW * 2 + 10;
        formPanel_.setBounds (fx, y0, fw, rowH);
        int kx = fx + 5;
        for (auto* k : { &formShift_, &formAmt_ })
        {
            k->setBounds (kx, y0 + 22, knobW, knobH);
            kx += knobW + 2;
        }
    }

    // Sugar Rush (4 knobs): fills remaining row 1 width
    {
        int sx = PAD + knobW * 4 + 14 + PAD + knobW * 2 + 10 + PAD;
        int sw = getWidth() - sx - PAD;
        sugarPanel_.setBounds (sx, y0, sw, rowH);
        int kx = sx + 5;
        for (auto* k : { &sugRate_, &sugDepth_, &sugChaos_, &sugHold_ })
        {
            k->setBounds (kx, y0 + 22, knobW, knobH);
            kx += knobW + 2;
        }
    }

    // ── Row 2 ──────────────────────────────────────────────────────────────────
    int y1 = y0 + rowH + PAD;

    // Voice Steal (3 knobs + REV toggle)
    {
        int vw = knobW * 3 + 36 + 14;
        stealPanel_.setBounds (PAD, y1, vw, rowH);
        int kx = PAD + 5;
        for (auto* k : { &stealProb_, &stealLen_, &stealDecay_ })
        {
            k->setBounds (kx, y1 + 22, knobW, knobH);
            kx += knobW + 2;
        }
        stealRevBtn_.setBounds (kx + 2, y1 + 38, 32, 22);
    }

    // Crusty Chorus (4 knobs)
    {
        int cx2 = PAD + knobW * 3 + 36 + 14 + PAD;
        int cw2 = knobW * 4 + 14;
        choPanel_.setBounds (cx2, y1, cw2, rowH);
        int kx = cx2 + 5;
        for (auto* k : { &choRate_, &choDepth_, &choCrunch_, &choMix_ })
        {
            k->setBounds (kx, y1 + 22, knobW, knobH);
            kx += knobW + 2;
        }
    }

    // Master (2 knobs): fills remaining
    {
        int mx = PAD + knobW * 3 + 36 + 14 + PAD + knobW * 4 + 14 + PAD;
        int mw = getWidth() - mx - PAD;
        masterPanel_.setBounds (mx, y1, mw, rowH);
        int kx = mx + 5;
        for (auto* k : { &outGain_, &dryWet_ })
        {
            k->setBounds (kx, y1 + 22, knobW, knobH);
            kx += knobW + 2;
        }
    }
}
