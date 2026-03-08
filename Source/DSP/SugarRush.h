// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#pragma once
#include <JuceHeader.h>
#include <random>
#include <cmath>

// ─────────────────────────────────────────────────────────────────────────────
// Sugar Rush – random pitch-jump modulator.
//   rate  : Hz of jump events (0.1 – 20)
//   depth : peak deviation in semitones (0 – 24)
//   chaos : 0 = smooth LFO, 1 = hard quantised random jumps
//   hold  : minimum seconds between jumps (overridden at chaos=0)
//
// Call update() once per sample; returns pitch offset in semitones.
// ─────────────────────────────────────────────────────────────────────────────
class SugarRush
{
public:
    void prepare (double sampleRate)
    {
        sr_         = sampleRate;
        invSr_      = 1.0 / sampleRate;
        phase_      = 0.0;
        target_     = 0.0f;
        current_    = 0.0f;
        holdTimer_  = 0.0;
        rng_.seed (std::random_device{}());
    }

    void reset()
    {
        phase_     = 0.0;
        target_    = 0.0f;
        current_   = 0.0f;
        holdTimer_ = 0.0;
    }

    // Returns semitone offset to add to base pitch
    float update (float rate, float depth, float chaos, float holdSec)
    {
        if (depth < 0.001f) return 0.0f;

        holdTimer_ += invSr_;

        if (chaos < 0.05f)
        {
            // ── Pure sine LFO ─────────────────────────────────────────────
            phase_ += rate * invSr_;
            if (phase_ >= 1.0) phase_ -= 1.0;
            return depth * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * phase_));
        }

        // ── Random-jump mode ──────────────────────────────────────────────
        bool timeToJump = (holdTimer_ >= static_cast<double> (holdSec));
        if (timeToJump)
        {
            float raw = uniform01_(rng_) * 2.0f - 1.0f; // –1 … +1

            if (chaos > 0.6f)
            {
                // Hard-quantise to semitone steps ("sugar rush" candy snap)
                float semis = std::round (raw * depth);
                target_     = semis;
            }
            else
            {
                target_ = raw * depth;
            }
            holdTimer_ = 0.0;
        }

        // Smooth or snap depending on chaos
        float lerpCoeff = 0.01f + (1.0f - chaos) * 0.15f; // fast at chaos=1
        current_ += (target_ - current_) * lerpCoeff;

        return current_;
    }

private:
    double sr_ = 44100.0, invSr_ = 1.0 / 44100.0;
    double phase_    = 0.0;
    double holdTimer_= 0.0;
    float  target_   = 0.0f;
    float  current_  = 0.0f;

    std::mt19937                        rng_;
    std::uniform_real_distribution<float> uniform01_{ 0.0f, 1.0f };
};
