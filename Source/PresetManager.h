// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#pragma once
#include <JuceHeader.h>
#include <vector>
#include <functional>

struct Preset
{
    juce::String name;
    juce::String category; // "Factory" | "User"
    juce::ValueTree state;
};

// ─────────────────────────────────────────────────────────────────────────────
class PresetManager
{
public:
    static constexpr const char* USER_PRESET_DIR = "VoidVendor/CandyMachineCollapse/Presets";

    explicit PresetManager (juce::AudioProcessorValueTreeState& apvts);

    // ── Factory ───────────────────────────────────────────────────────────────
    int                         getNumPresets()    const;
    const Preset&               getPreset (int i)  const;
    int                         getCurrentIndex()  const { return currentIndex_; }

    // Returns concatenated factory + user list
    juce::StringArray           getPresetNames()   const;

    void                        loadPreset (int index);
    void                        loadNextPreset();
    void                        loadPrevPreset();

    // ── User ──────────────────────────────────────────────────────────────────
    void                        saveUserPreset (const juce::String& name);
    void                        deleteUserPreset (int index); // user only
    void                        refreshUserPresets();

    // ── Persistence (for getStateInformation / setStateInformation) ───────────
    juce::ValueTree             getFullState()     const;
    void                        setFullState (const juce::ValueTree& state);

    std::function<void()>       onPresetListChanged;

private:
    void                        buildFactoryPresets();
    juce::File                  getUserPresetDir() const;
    void                        applyPreset (const Preset& p);

    juce::AudioProcessorValueTreeState& apvts_;
    std::vector<Preset>                 factory_;
    std::vector<Preset>                 userPresets_;
    int                                 currentIndex_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};
