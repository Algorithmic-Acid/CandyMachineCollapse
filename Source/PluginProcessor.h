// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#pragma once
#include <JuceHeader.h>
#include "DSP/CrunchyPitchShifter.h"
#include "DSP/FormantShifter.h"
#include "DSP/SugarRush.h"
#include "DSP/VoiceStealer.h"
#include "DSP/CrustyChorus.h"
#include "PresetManager.h"

// ─── Parameter IDs ────────────────────────────────────────────────────────────
namespace ParamID
{
    // Pitch
    inline constexpr const char* PITCH_SEMI   = "pitch_semitones";
    inline constexpr const char* PITCH_FINE   = "pitch_fine";
    inline constexpr const char* PITCH_CRUNCH = "pitch_crunch";
    inline constexpr const char* PITCH_BITS   = "pitch_bits";
    // Formant
    inline constexpr const char* FORM_SHIFT   = "formant_shift";
    inline constexpr const char* FORM_AMT     = "formant_amount";
    // Sugar Rush
    inline constexpr const char* SUG_RATE     = "sugar_rate";
    inline constexpr const char* SUG_DEPTH    = "sugar_depth";
    inline constexpr const char* SUG_CHAOS    = "sugar_chaos";
    inline constexpr const char* SUG_HOLD     = "sugar_hold";
    // Voice Steal
    inline constexpr const char* STEAL_PROB   = "steal_prob";
    inline constexpr const char* STEAL_LEN    = "steal_length";
    inline constexpr const char* STEAL_DECAY  = "steal_decay";
    inline constexpr const char* STEAL_REV    = "steal_reverse";
    // Crusty Chorus
    inline constexpr const char* CHO_RATE     = "chorus_rate";
    inline constexpr const char* CHO_DEPTH    = "chorus_depth";
    inline constexpr const char* CHO_CRUNCH   = "chorus_crunch";
    inline constexpr const char* CHO_MIX      = "chorus_mix";
    // Master
    inline constexpr const char* OUT_GAIN     = "output_gain";
    inline constexpr const char* DRY_WET      = "dry_wet";
}

// ─────────────────────────────────────────────────────────────────────────────
class CandyMachineCollapseProcessor  : public juce::AudioProcessor
{
public:
    CandyMachineCollapseProcessor();
    ~CandyMachineCollapseProcessor() override;

    // AudioProcessor overrides
    void prepareToPlay   (double sampleRate, int samplesPerBlock) override;
    void releaseResources()                                        override;
    void processBlock    (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool                        hasEditor()    const override { return true; }

    const juce::String  getName()              const override;
    bool                acceptsMidi()          const override { return false; }
    bool                producesMidi()         const override { return false; }
    bool                isMidiEffect()         const override { return false; }
    double              getTailLengthSeconds() const override { return 0.0; }

    int  getNumPrograms()                 override { return 1; }
    int  getCurrentProgram()              override { return 0; }
    void setCurrentProgram (int)          override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation  (juce::MemoryBlock& destData)             override;
    void setStateInformation  (const void* data, int sizeInBytes)       override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    // Accessors
    juce::AudioProcessorValueTreeState& getAPVTS()   { return apvts_; }
    PresetManager&                      getPresets() { return *presetManager_; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // ── State ─────────────────────────────────────────────────────────────────
    juce::AudioProcessorValueTreeState         apvts_;
    std::unique_ptr<PresetManager>             presetManager_;

    // ── DSP (stereo) ──────────────────────────────────────────────────────────
    CrunchyPitchShifter   pitchShifter_[2];
    FormantShifter        formantShifter_[2];
    SugarRush             sugarRush_;
    VoiceStealer          voiceStealer_;
    CrustyChorus          chorus_[2];

    // ── Transport tracking (FL Studio stop fix) ────────────────────────────────
    bool  wasPlaying_    = false;
    bool  transportInit_ = false;

    void stopAllDSP();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CandyMachineCollapseProcessor)
};
