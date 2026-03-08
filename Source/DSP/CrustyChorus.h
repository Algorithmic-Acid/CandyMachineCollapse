// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>
#include <cmath>
#include <random>

// ─────────────────────────────────────────────────────────────────────────────
// Crusty Chorus – lo-fi 3-voice chorus.
// Each voice has its own stepped LFO (quantised modulation for that
// "broken tape" character), slight pitch detuning, and optional bit-crush
// on the wet signal.  One instance per channel.
// ─────────────────────────────────────────────────────────────────────────────
class CrustyChorus
{
public:
    static constexpr int NUM_VOICES   = 3;
    static constexpr int MAX_DELAY_MS = 40; // ms

    void prepare (double sampleRate)
    {
        sr_      = sampleRate;
        int maxD = static_cast<int> (sampleRate * MAX_DELAY_MS / 1000.0) + 16;
        for (int v = 0; v < NUM_VOICES; ++v)
        {
            delayBuf_[v].assign (maxD, 0.0f);
            writePos_[v] = 0;
            lfoPhase_[v] = static_cast<float> (v) / NUM_VOICES;  // stagger
        }
        rng_.seed (54321u);
    }

    void reset()
    {
        for (int v = 0; v < NUM_VOICES; ++v)
        {
            std::fill (delayBuf_[v].begin(), delayBuf_[v].end(), 0.0f);
            writePos_[v] = 0;
        }
    }

    // rate   : LFO Hz (0.1 – 5)
    // depth  : max delay modulation in ms (0 – 20)
    // crunch : 0–1 – adds stepped LFO + wet bit-crush
    // mix    : 0=dry, 1=wet
    float process (float input, float rate, float depth, float crunch, float mix)
    {
        if (mix < 0.001f)
        {
            // Still need to advance state
            for (int v = 0; v < NUM_VOICES; ++v)
            {
                delayBuf_[v][writePos_[v]] = input;
                writePos_[v] = (writePos_[v] + 1) % static_cast<int> (delayBuf_[v].size());
                lfoPhase_[v] += static_cast<float> (rate / sr_);
                if (lfoPhase_[v] >= 1.0f) lfoPhase_[v] -= 1.0f;
            }
            return input;
        }

        float wet = 0.0f;

        for (int v = 0; v < NUM_VOICES; ++v)
        {
            // LFO: sine → stepped (crunchy) as crunch increases
            float lfoSine  = std::sin (juce::MathConstants<float>::twoPi * lfoPhase_[v]);
            float steps    = 4.0f + crunch * 12.0f; // 4 to 16 steps
            float lfoStep  = std::round (lfoSine * steps) / steps;
            float lfo      = lfoSine + crunch * (lfoStep - lfoSine);

            // Delay time in samples
            float baseDelay = (static_cast<float> (v + 1) * 5.0f); // 5/10/15 ms base
            float delayMs   = baseDelay + lfo * depth;
            float delaySamp = delayMs * static_cast<float> (sr_) / 1000.0f;
            delaySamp       = juce::jlimit (1.0f, static_cast<float> (delayBuf_[v].size() - 2), delaySamp);

            // Write input
            int bufSize = static_cast<int> (delayBuf_[v].size());
            delayBuf_[v][writePos_[v]] = input;

            // Read with linear interpolation
            float frac   = delaySamp - std::floor (delaySamp);
            int   readA  = (writePos_[v] - static_cast<int> (delaySamp) + bufSize) % bufSize;
            int   readB  = (readA - 1 + bufSize) % bufSize;
            float sample = delayBuf_[v][readA] * (1.0f - frac) + delayBuf_[v][readB] * frac;

            // Wet bit-crush
            if (crunch > 0.3f)
            {
                float bits   = 16.0f - crunch * 10.0f; // 16→6 bits
                float steps2 = std::pow (2.0f, bits);
                sample       = std::round (sample * steps2) / steps2;
            }

            wet += sample;

            // Advance state
            writePos_[v] = (writePos_[v] + 1) % bufSize;
            lfoPhase_[v] += static_cast<float> (rate / sr_);
            if (lfoPhase_[v] >= 1.0f) lfoPhase_[v] -= 1.0f;
        }

        wet /= NUM_VOICES;
        return input * (1.0f - mix) + wet * mix;
    }

private:
    double             sr_ = 44100.0;
    std::vector<float> delayBuf_[NUM_VOICES];
    int                writePos_[NUM_VOICES] = {};
    float              lfoPhase_[NUM_VOICES] = {};
    std::mt19937       rng_;
};
