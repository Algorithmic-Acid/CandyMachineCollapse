// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#pragma once
#include <JuceHeader.h>
#include <vector>
#include <random>
#include <algorithm>

// ─────────────────────────────────────────────────────────────────────────────
// Voice Stealer – buffer-freeze / glitch effect.
// Maintains a ring-buffer of recent input; at random intervals it "steals"
// a segment and loops it (optionally reversed and with decay).
// Operates at block level; one shared instance for all channels.
// ─────────────────────────────────────────────────────────────────────────────
class VoiceStealer
{
public:
    static constexpr int MAX_CHANNELS = 2;
    static constexpr int MAX_BUF_SEC  = 3; // seconds of history

    void prepare (double sampleRate, int maxBlockSize)
    {
        sr_      = sampleRate;
        bufSize_ = static_cast<int> (sampleRate * MAX_BUF_SEC);
        for (int c = 0; c < MAX_CHANNELS; ++c)
            inputBuf_[c].assign (bufSize_, 0.0f);

        writePos_    = 0;
        stealActive_ = false;
        stealPos_    = 0;
        stealLen_    = 0;
        stealEnv_    = 0.0f;
        rng_.seed (std::random_device{}());
    }

    void reset()
    {
        for (int c = 0; c < MAX_CHANNELS; ++c)
            std::fill (inputBuf_[c].begin(), inputBuf_[c].end(), 0.0f);
        writePos_    = 0;
        stealActive_ = false;
        stealPos_    = 0;
    }

    // Call at start of each block – records the live input
    void recordBlock (const float* const* channelData, int numChannels, int numSamples)
    {
        int ch = std::min (numChannels, MAX_CHANNELS);
        for (int i = 0; i < numSamples; ++i)
        {
            for (int c = 0; c < ch; ++c)
                inputBuf_[c][writePos_] = channelData[c][i];
            writePos_ = (writePos_ + 1) % bufSize_;
        }
    }

    // Evaluate steal trigger and update state – call after recordBlock()
    // prob     : 0–1  probability-per-second of triggering a steal
    // lenSec   : stolen segment length in seconds (0.01 – 1.0)
    // decay    : 0–1  how quickly stolen loop fades
    // reversed : play segment backwards
    void update (int blockSize, float prob, float lenSec, float /*decay*/, bool reversed)
    {
        decayParam_  = juce::jlimit (0.0f, 1.0f, 1.0f - 0.0f); // held for processBlock
        stealReverse_= reversed;

        if (!stealActive_)
        {
            // Probability per block
            float probPerBlock = 1.0f - std::pow (1.0f - prob, static_cast<float> (blockSize) / static_cast<float> (sr_));
            if (uniform01_ (rng_) < probPerBlock && prob > 0.01f)
            {
                // Trigger steal
                stealLen_ = static_cast<int> (juce::jlimit (0.01f, 2.0f, lenSec) * static_cast<float> (sr_));
                stealLen_ = std::min (stealLen_, bufSize_);

                // Capture start = recent past (just before write head)
                stealStart_  = (writePos_ - stealLen_ + bufSize_) % bufSize_;
                stealPos_    = 0;
                stealEnv_    = 1.0f;
                stealActive_ = true;
            }
        }
    }

    bool isActive() const { return stealActive_; }

    // Retrieve one sample from the stolen segment (called per-sample in processBlock)
    float getStolenSample (int channel, float decayParam)
    {
        if (!stealActive_) return 0.0f;

        int ch = std::min (channel, MAX_CHANNELS - 1);

        // Pick sample index (forward or reversed)
        int idx;
        if (stealReverse_)
            idx = (stealStart_ + stealLen_ - 1 - stealPos_ + bufSize_) % bufSize_;
        else
            idx = (stealStart_ + stealPos_) % bufSize_;

        float s = inputBuf_[ch][idx] * stealEnv_;

        // Advance steal playback
        ++stealPos_;
        if (stealPos_ >= stealLen_)
        {
            // Loop or stop depending on decay
            if (stealEnv_ > 0.02f)
            {
                stealPos_ = 0;
                stealEnv_ *= (1.0f - decayParam * 0.1f); // decay per loop
            }
            else
            {
                stealActive_ = false;
            }
        }

        return s;
    }

private:
    double                               sr_         = 44100.0;
    int                                  bufSize_    = 0;
    int                                  writePos_   = 0;
    std::vector<float>                   inputBuf_[MAX_CHANNELS];

    bool                                 stealActive_ = false;
    int                                  stealStart_  = 0;
    int                                  stealPos_    = 0;
    int                                  stealLen_    = 0;
    float                                stealEnv_    = 1.0f;
    float                                decayParam_  = 0.5f;
    bool                                 stealReverse_= false;

    std::mt19937                         rng_;
    std::uniform_real_distribution<float> uniform01_{ 0.0f, 1.0f };
};
