// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace ParamID;

// ─────────────────────────────────────────────────────────────────────────────
// Parameter layout
// ─────────────────────────────────────────────────────────────────────────────
static juce::NormalisableRange<float> logRange (float lo, float hi, float snap = 0.0f)
{
    auto r = juce::NormalisableRange<float> (lo, hi, snap, 0.5f);
    return r;
}

juce::AudioProcessorValueTreeState::ParameterLayout
CandyMachineCollapseProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // ── Pitch ─────────────────────────────────────────────────────────────────
    p.push_back (std::make_unique<juce::AudioParameterInt>   (PITCH_SEMI,   "Semitones",  -24, 24,    0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (PITCH_FINE,   "Fine",
                     juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (PITCH_CRUNCH, "Crunch",
                     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterInt>   (PITCH_BITS,   "Bit Depth",  4, 16,      16));

    // ── Formant ───────────────────────────────────────────────────────────────
    p.push_back (std::make_unique<juce::AudioParameterFloat> (FORM_SHIFT,   "Formant Shift",
                     juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (FORM_AMT,     "Formant Amt",
                     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),  0.0f));

    // ── Sugar Rush ────────────────────────────────────────────────────────────
    p.push_back (std::make_unique<juce::AudioParameterFloat> (SUG_RATE,  "Sugar Rate",
                     logRange (0.1f, 20.0f), 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (SUG_DEPTH, "Sugar Depth",
                     juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (SUG_CHAOS, "Chaos",
                     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.3f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (SUG_HOLD,  "Hold",
                     juce::NormalisableRange<float> (0.01f, 4.0f, 0.01f), 0.5f));

    // ── Voice Steal ───────────────────────────────────────────────────────────
    p.push_back (std::make_unique<juce::AudioParameterFloat> (STEAL_PROB,  "Steal Prob",
                     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),  0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (STEAL_LEN,   "Steal Length",
                     juce::NormalisableRange<float> (0.01f, 2.0f, 0.01f), 0.2f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (STEAL_DECAY, "Steal Decay",
                     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),  0.5f));
    p.push_back (std::make_unique<juce::AudioParameterBool>  (STEAL_REV,   "Reverse",    false));

    // ── Crusty Chorus ─────────────────────────────────────────────────────────
    p.push_back (std::make_unique<juce::AudioParameterFloat> (CHO_RATE,   "Chorus Rate",
                     logRange (0.1f, 5.0f), 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (CHO_DEPTH,  "Chorus Depth",
                     juce::NormalisableRange<float> (0.0f, 20.0f, 0.1f), 5.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (CHO_CRUNCH, "Chorus Crunch",
                     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (CHO_MIX,    "Chorus Mix",
                     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    // ── Master ────────────────────────────────────────────────────────────────
    p.push_back (std::make_unique<juce::AudioParameterFloat> (OUT_GAIN, "Output Gain",
                     juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (DRY_WET,  "Dry/Wet",
                     juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f));

    return { p.begin(), p.end() };
}

// ─────────────────────────────────────────────────────────────────────────────
CandyMachineCollapseProcessor::CandyMachineCollapseProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_ (*this, nullptr, "CandyMachineCollapse", createParameterLayout())
{
    presetManager_ = std::make_unique<PresetManager> (apvts_);
}

CandyMachineCollapseProcessor::~CandyMachineCollapseProcessor() {}

const juce::String CandyMachineCollapseProcessor::getName() const
{
    return "Candy Machine Collapse";
}

bool CandyMachineCollapseProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
void CandyMachineCollapseProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (int ch = 0; ch < 2; ++ch)
    {
        pitchShifter_[ch].prepare (sampleRate);
        formantShifter_[ch].prepare (sampleRate);
        chorus_[ch].prepare (sampleRate);
    }
    sugarRush_.prepare (sampleRate);
    voiceStealer_.prepare (sampleRate, samplesPerBlock);

    setLatencySamples (pitchShifter_[0].getLatencySamples());

    wasPlaying_    = false;
    transportInit_ = false;
}

void CandyMachineCollapseProcessor::releaseResources()
{
    stopAllDSP();
}

void CandyMachineCollapseProcessor::stopAllDSP()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        pitchShifter_[ch].reset();
        formantShifter_[ch].reset();
        chorus_[ch].reset();
    }
    sugarRush_.reset();
    voiceStealer_.reset();
}

// ─────────────────────────────────────────────────────────────────────────────
// processBlock
// ─────────────────────────────────────────────────────────────────────────────
void CandyMachineCollapseProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                   juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // ── Transport: detect FL Studio stop ─────────────────────────────────────
    bool isPlaying = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
            isPlaying = pos->getIsPlaying();
    }

    if (transportInit_ && wasPlaying_ && !isPlaying)
        stopAllDSP(); // host stopped – silence everything

    wasPlaying_    = isPlaying;
    transportInit_ = true;

    // ── Read parameters ───────────────────────────────────────────────────────
    int   pitchSemi  = static_cast<int> (*apvts_.getRawParameterValue (PITCH_SEMI));
    float pitchFine  = *apvts_.getRawParameterValue (PITCH_FINE);
    float crunch     = *apvts_.getRawParameterValue (PITCH_CRUNCH);
    int   bitDepth   = static_cast<int> (*apvts_.getRawParameterValue (PITCH_BITS));

    float formShift  = *apvts_.getRawParameterValue (FORM_SHIFT);
    float formAmt    = *apvts_.getRawParameterValue (FORM_AMT);

    float sugRate    = *apvts_.getRawParameterValue (SUG_RATE);
    float sugDepth   = *apvts_.getRawParameterValue (SUG_DEPTH);
    float sugChaos   = *apvts_.getRawParameterValue (SUG_CHAOS);
    float sugHold    = *apvts_.getRawParameterValue (SUG_HOLD);

    float stealProb  = *apvts_.getRawParameterValue (STEAL_PROB);
    float stealLen   = *apvts_.getRawParameterValue (STEAL_LEN);
    float stealDecay = *apvts_.getRawParameterValue (STEAL_DECAY);
    bool  stealRev   = *apvts_.getRawParameterValue (STEAL_REV) > 0.5f;

    float choRate    = *apvts_.getRawParameterValue (CHO_RATE);
    float choDepth   = *apvts_.getRawParameterValue (CHO_DEPTH);
    float choCrunch  = *apvts_.getRawParameterValue (CHO_CRUNCH);
    float choMix     = *apvts_.getRawParameterValue (CHO_MIX);

    float outGainDb  = *apvts_.getRawParameterValue (OUT_GAIN);
    float dryWet     = *apvts_.getRawParameterValue (DRY_WET);

    // Update formant coefficients (cheaply throttled via param value hash)
    for (int ch = 0; ch < 2; ++ch)
        formantShifter_[ch].updateCoefficients (formShift);

    // ── Voice stealer: record live input before processing ────────────────────
    const float* ptrs[2] = {
        buffer.getNumChannels() > 0 ? buffer.getReadPointer (0) : nullptr,
        buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : nullptr
    };
    if (ptrs[0]) voiceStealer_.recordBlock (ptrs, buffer.getNumChannels(), buffer.getNumSamples());

    // Trigger steal decision
    voiceStealer_.update (buffer.getNumSamples(), stealProb, stealLen, stealDecay, stealRev);

    int numCh      = std::min (buffer.getNumChannels(), 2);
    int numSamples = buffer.getNumSamples();

    // ── Per-sample processing ─────────────────────────────────────────────────
    for (int i = 0; i < numSamples; ++i)
    {
        // Sugar Rush pitch offset
        float sugarSemis = sugarRush_.update (sugRate, sugDepth, sugChaos, sugHold);

        // Total semitone offset → pitch ratio
        float totalSemis = static_cast<float> (pitchSemi) + pitchFine + sugarSemis;
        float pitchRatio = std::pow (2.0f, totalSemis / 12.0f);

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            float  dry  = data[i];

            // Maybe replace with stolen buffer
            float input = voiceStealer_.isActive()
                        ? voiceStealer_.getStolenSample (ch, stealDecay)
                        : dry;

            // Pitch shift
            float pitched = pitchShifter_[ch].process (input, pitchRatio, crunch, bitDepth);

            // Formant coloring
            float coloured = formantShifter_[ch].process (pitched, formAmt);

            // Crusty chorus
            float wet = chorus_[ch].process (coloured, choRate, choDepth, choCrunch, choMix);

            // Dry/wet blend
            float out = dry * (1.0f - dryWet) + wet * dryWet;

            // Output gain
            out *= juce::Decibels::decibelsToGain (outGainDb);

            data[i] = out;
        }
    }

    // Mono duplicate if needed
    if (buffer.getNumChannels() == 1 && numCh == 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);
}

// ─────────────────────────────────────────────────────────────────────────────
juce::AudioProcessorEditor* CandyMachineCollapseProcessor::createEditor()
{
    return new CandyMachineCollapseEditor (*this);
}

void CandyMachineCollapseProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void CandyMachineCollapseProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts_.state.getType()))
        apvts_.replaceState (juce::ValueTree::fromXml (*xml));
}

// ─────────────────────────────────────────────────────────────────────────────
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CandyMachineCollapseProcessor();
}
