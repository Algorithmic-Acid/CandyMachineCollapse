// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#include "PresetManager.h"

// ─────────────────────────────────────────────────────────────────────────────
// Helper: build a ValueTree snapshot of APVTS parameter values
static juce::ValueTree snapshotAPVTS (juce::AudioProcessorValueTreeState& apvts)
{
    auto params = apvts.copyState();
    return params;
}

// Helper: apply a parameter map stored as child nodes of a ValueTree
static void applyAPVTSState (juce::AudioProcessorValueTreeState& apvts,
                              const juce::ValueTree&              state)
{
    apvts.replaceState (state);
}

// ─────────────────────────────────────────────────────────────────────────────
// Factory preset data  (name, then {paramID, value} pairs)
// ─────────────────────────────────────────────────────────────────────────────
struct ParamPair { const char* id; float value; };

struct FactoryData
{
    const char*                          name;
    std::initializer_list<ParamPair>     params;
};

// Default values reference:
//  pitch_semitones 0  pitch_fine 0  pitch_crunch 0  pitch_bits 16
//  formant_shift 0    formant_amount 0
//  sugar_rate 1       sugar_depth 0  sugar_chaos 0.3  sugar_hold 0.5
//  steal_prob 0       steal_length 0.2  steal_decay 0.5  steal_reverse 0
//  chorus_rate 0.5    chorus_depth 5   chorus_crunch 0  chorus_mix 0
//  output_gain 0      dry_wet 1

static const FactoryData FACTORY_PRESETS[] =
{
    {
        "Default",
        {
            {"pitch_semitones",0},{"pitch_fine",0},{"pitch_crunch",0},{"pitch_bits",16},
            {"formant_shift",0},{"formant_amount",0},
            {"sugar_rate",1},{"sugar_depth",0},{"sugar_chaos",0.3f},{"sugar_hold",0.5f},
            {"steal_prob",0},{"steal_length",0.2f},{"steal_decay",0.5f},{"steal_reverse",0},
            {"chorus_rate",0.5f},{"chorus_depth",5},{"chorus_crunch",0},{"chorus_mix",0},
            {"output_gain",0},{"dry_wet",1}
        }
    },
    {
        "Tobacco Haze",
        {
            {"pitch_semitones",-2},{"pitch_fine",-0.15f},{"pitch_crunch",0.2f},{"pitch_bits",14},
            {"formant_shift",-3},{"formant_amount",0.55f},
            {"sugar_rate",0.3f},{"sugar_depth",1.5f},{"sugar_chaos",0.15f},{"sugar_hold",1.2f},
            {"steal_prob",0.05f},{"steal_length",0.1f},{"steal_decay",0.6f},{"steal_reverse",0},
            {"chorus_rate",0.4f},{"chorus_depth",8},{"chorus_crunch",0.3f},{"chorus_mix",0.4f},
            {"output_gain",-1},{"dry_wet",0.85f}
        }
    },
    {
        "Black Moth Swarm",
        {
            {"pitch_semitones",0},{"pitch_fine",0.1f},{"pitch_crunch",0.7f},{"pitch_bits",10},
            {"formant_shift",2},{"formant_amount",0.4f},
            {"sugar_rate",4},{"sugar_depth",8},{"sugar_chaos",0.85f},{"sugar_hold",0.08f},
            {"steal_prob",0.6f},{"steal_length",0.15f},{"steal_decay",0.3f},{"steal_reverse",1},
            {"chorus_rate",1.5f},{"chorus_depth",12},{"chorus_crunch",0.7f},{"chorus_mix",0.5f},
            {"output_gain",-2},{"dry_wet",0.9f}
        }
    },
    {
        "Sugar Crash",
        {
            {"pitch_semitones",-12},{"pitch_fine",0},{"pitch_crunch",0.5f},{"pitch_bits",12},
            {"formant_shift",-5},{"formant_amount",0.7f},
            {"sugar_rate",0.5f},{"sugar_depth",14},{"sugar_chaos",0.9f},{"sugar_hold",0.25f},
            {"steal_prob",0.3f},{"steal_length",0.4f},{"steal_decay",0.4f},{"steal_reverse",0},
            {"chorus_rate",0.3f},{"chorus_depth",16},{"chorus_crunch",0.5f},{"chorus_mix",0.35f},
            {"output_gain",0},{"dry_wet",1}
        }
    },
    {
        "Void Vendor",
        {
            {"pitch_semitones",0},{"pitch_fine",0},{"pitch_crunch",0.3f},{"pitch_bits",14},
            {"formant_shift",-7},{"formant_amount",0.8f},
            {"sugar_rate",0.2f},{"sugar_depth",3},{"sugar_chaos",0.2f},{"sugar_hold",2.0f},
            {"steal_prob",0.1f},{"steal_length",0.5f},{"steal_decay",0.7f},{"steal_reverse",0},
            {"chorus_rate",0.8f},{"chorus_depth",18},{"chorus_crunch",0.6f},{"chorus_mix",0.6f},
            {"output_gain",0},{"dry_wet",0.9f}
        }
    },
    {
        "Rotten Cotton Candy",
        {
            {"pitch_semitones",7},{"pitch_fine",0.25f},{"pitch_crunch",0.45f},{"pitch_bits",11},
            {"formant_shift",-4},{"formant_amount",0.65f},
            {"sugar_rate",2},{"sugar_depth",5},{"sugar_chaos",0.5f},{"sugar_hold",0.3f},
            {"steal_prob",0.2f},{"steal_length",0.2f},{"steal_decay",0.55f},{"steal_reverse",0},
            {"chorus_rate",1.2f},{"chorus_depth",10},{"chorus_crunch",0.4f},{"chorus_mix",0.45f},
            {"output_gain",0},{"dry_wet",0.95f}
        }
    },
    {
        "Feedback Junkie",
        {
            {"pitch_semitones",12},{"pitch_fine",0.5f},{"pitch_crunch",0.9f},{"pitch_bits",7},
            {"formant_shift",8},{"formant_amount",0.9f},
            {"sugar_rate",8},{"sugar_depth",20},{"sugar_chaos",0.95f},{"sugar_hold",0.05f},
            {"steal_prob",0.8f},{"steal_length",0.08f},{"steal_decay",0.2f},{"steal_reverse",1},
            {"chorus_rate",4},{"chorus_depth",20},{"chorus_crunch",0.9f},{"chorus_mix",0.7f},
            {"output_gain",-3},{"dry_wet",1}
        }
    },
    {
        "Casio Damaged",
        {
            {"pitch_semitones",3},{"pitch_fine",0},{"pitch_crunch",0.8f},{"pitch_bits",8},
            {"formant_shift",5},{"formant_amount",0.75f},
            {"sugar_rate",1.5f},{"sugar_depth",6},{"sugar_chaos",0.6f},{"sugar_hold",0.4f},
            {"steal_prob",0.25f},{"steal_length",0.3f},{"steal_decay",0.45f},{"steal_reverse",0},
            {"chorus_rate",2},{"chorus_depth",14},{"chorus_crunch",0.8f},{"chorus_mix",0.55f},
            {"output_gain",0},{"dry_wet",0.9f}
        }
    },
};

// ─────────────────────────────────────────────────────────────────────────────
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& apvts)
    : apvts_ (apvts)
{
    buildFactoryPresets();
    refreshUserPresets();
}

void PresetManager::buildFactoryPresets()
{
    factory_.clear();
    for (auto& fd : FACTORY_PRESETS)
    {
        // Snapshot the APVTS, then override each param
        auto stateTree = apvts_.copyState();
        for (auto& pp : fd.params)
        {
            if (auto* param = apvts_.getParameter (pp.id))
                param->setValueNotifyingHost (param->convertTo0to1 (pp.value));
        }
        Preset p;
        p.name     = fd.name;
        p.category = "Factory";
        p.state    = apvts_.copyState();
        factory_.push_back (std::move (p));

        // Restore
        apvts_.replaceState (stateTree);
    }
}

juce::File PresetManager::getUserPresetDir() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile (USER_PRESET_DIR);
}

void PresetManager::refreshUserPresets()
{
    userPresets_.clear();
    auto dir = getUserPresetDir();
    if (!dir.isDirectory()) return;

    for (auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.xml"))
    {
        if (auto xml = juce::XmlDocument::parse (f))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            if (tree.isValid())
            {
                Preset p;
                p.name     = f.getFileNameWithoutExtension();
                p.category = "User";
                p.state    = tree;
                userPresets_.push_back (std::move (p));
            }
        }
    }
    if (onPresetListChanged) onPresetListChanged();
}

int PresetManager::getNumPresets() const
{
    return static_cast<int> (factory_.size() + userPresets_.size());
}

const Preset& PresetManager::getPreset (int i) const
{
    int fi = static_cast<int> (factory_.size());
    if (i < fi) return factory_[i];
    return userPresets_[i - fi];
}

juce::StringArray PresetManager::getPresetNames() const
{
    juce::StringArray names;
    for (auto& p : factory_)     names.add (p.name);
    for (auto& p : userPresets_) names.add (p.name + " *");
    return names;
}

void PresetManager::applyPreset (const Preset& p)
{
    apvts_.replaceState (p.state.createCopy());
}

void PresetManager::loadPreset (int index)
{
    index = juce::jlimit (0, getNumPresets() - 1, index);
    currentIndex_ = index;
    applyPreset (getPreset (index));
}

void PresetManager::loadNextPreset()
{
    loadPreset ((currentIndex_ + 1) % getNumPresets());
}

void PresetManager::loadPrevPreset()
{
    loadPreset ((currentIndex_ - 1 + getNumPresets()) % getNumPresets());
}

void PresetManager::saveUserPreset (const juce::String& name)
{
    auto dir = getUserPresetDir();
    dir.createDirectory();

    Preset p;
    p.name     = name;
    p.category = "User";
    p.state    = apvts_.copyState();

    auto file = dir.getChildFile (name + ".xml");
    if (auto xml = p.state.createXml())
        xml->writeTo (file);

    refreshUserPresets();
}

void PresetManager::deleteUserPreset (int index)
{
    int fi = static_cast<int> (factory_.size());
    if (index < fi) return; // can't delete factory
    int ui = index - fi;
    if (ui < 0 || ui >= static_cast<int> (userPresets_.size())) return;

    auto dir = getUserPresetDir();
    dir.getChildFile (userPresets_[ui].name + ".xml").deleteFile();
    refreshUserPresets();
}

juce::ValueTree PresetManager::getFullState() const
{
    return apvts_.copyState();
}

void PresetManager::setFullState (const juce::ValueTree& state)
{
    apvts_.replaceState (state);
}
