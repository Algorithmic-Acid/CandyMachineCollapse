// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor  –  GPL-3.0-or-later

#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <array>

// ─────────────────────────────────────────────────────────────────────────────
// Lo-fi formant colouring via a resonant bandpass filter bank.
// Five second-order IIR bandpass filters at typical vocal formant frequencies,
// all shifted by `shiftSemitones`. One instance per channel.
// ─────────────────────────────────────────────────────────────────────────────
class FormantShifter
{
public:
    static constexpr int NUM_FORMANTS = 5;

    // Base formant centre frequencies (Hz)
    static constexpr float BASE_FREQS[NUM_FORMANTS] = { 700.f, 1100.f, 2500.f, 3500.f, 4800.f };
    static constexpr float FILTER_Q                 = 4.0f;

    void prepare (double sampleRate)
    {
        sr_ = sampleRate;
        updateCoefficients (0.0f);
        for (auto& f : filters_) f.reset();
    }

    void reset()
    {
        for (auto& f : filters_) f.reset();
    }

    // shiftSemitones : amount to move all formant centres (–12 … +12)
    void updateCoefficients (float shiftSemitones)
    {
        float ratio = std::pow (2.0f, shiftSemitones / 12.0f);
        for (int i = 0; i < NUM_FORMANTS; ++i)
        {
            float fc = juce::jlimit (20.0f, static_cast<float> (sr_ * 0.45),
                                     BASE_FREQS[i] * ratio);
            filters_[i].makeBandPass (sr_, fc, FILTER_Q);
        }
    }

    // amount : 0 = dry, 1 = fully formant-coloured
    float process (float input, float amount)
    {
        if (amount < 0.001f) return input;

        float wet = 0.0f;
        for (auto& f : filters_)
            wet += f.process (input);
        wet /= NUM_FORMANTS;

        return input + (wet - input) * amount;
    }

private:
    // ── Simple DF-II Transposed Biquad ────────────────────────────────────────
    struct Biquad
    {
        float b0=1, b1=0, b2=0, a1=0, a2=0;
        float z1=0, z2=0;

        void makeBandPass (double sampleRate, float fc, float Q)
        {
            float omega = juce::MathConstants<float>::twoPi * fc / static_cast<float> (sampleRate);
            float sn    = std::sin (omega);
            float cs    = std::cos (omega);
            float alpha = sn / (2.0f * Q);
            float norm  = 1.0f / (1.0f + alpha);

            b0 =  alpha * norm;
            b1 =  0.0f;
            b2 = -alpha * norm;
            a1 = -2.0f * cs * norm;
            a2 = (1.0f - alpha) * norm;
        }

        float process (float x)
        {
            float y = b0 * x + z1;
            z1      = b1 * x - a1 * y + z2;
            z2      = b2 * x - a2 * y;
            return y;
        }

        void reset() { z1 = z2 = 0.0f; }
    };

    double                     sr_ = 44100.0;
    std::array<Biquad, NUM_FORMANTS> filters_;
};
