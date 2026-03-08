// CandyMachineCollapse – Candy Machine Collapse Plugin
// Copyright (C) 2024 VoidVendor
// GPL-3.0-or-later – see LICENSE

#pragma once
#include <JuceHeader.h>
#include <vector>
#include <cmath>
#include <random>

// ─────────────────────────────────────────────────────────────────────────────
// Old-sampler-style granular pitch shifter.
// Two overlapping grains with crossfade; crunch drives nearest-neighbour
// interpolation, rectangular windowing, and bit-depth reduction.
// One instance per channel.
// ─────────────────────────────────────────────────────────────────────────────
class CrunchyPitchShifter
{
public:
    static constexpr int NUM_GRAINS    = 2;
    static constexpr int MAX_BUF       = 131072; // ~3 sec @ 44100

    void prepare (double sampleRate)
    {
        sr_          = sampleRate;
        grainLen_    = static_cast<int> (sampleRate * 0.040); // 40 ms
        buf_.assign (MAX_BUF, 0.0f);
        writePos_    = 0;

        for (int g = 0; g < NUM_GRAINS; ++g)
        {
            // Stagger read heads by half a grain
            double offset = static_cast<double> (g) * grainLen_ / NUM_GRAINS;
            readPos_[g]   = static_cast<double> (MAX_BUF) - grainLen_ + offset;
            phase_[g]     = static_cast<float>  (g) / NUM_GRAINS;
        }

        rng_.seed (42);
    }

    void reset()
    {
        std::fill (buf_.begin(), buf_.end(), 0.0f);
        writePos_ = 0;
        for (int g = 0; g < NUM_GRAINS; ++g)
        {
            double offset = static_cast<double> (g) * grainLen_ / NUM_GRAINS;
            readPos_[g]   = static_cast<double> (MAX_BUF) - grainLen_ + offset;
            phase_[g]     = static_cast<float>  (g) / NUM_GRAINS;
        }
    }

    // pitchRatio : 1.0 = unison, 2.0 = +octave, 0.5 = -octave
    // crunch     : 0–1   (0 = linear/hann, 1 = nearest-neighbour/rect/bitcrush)
    // bitDepth   : 4–16
    float process (float input, float pitchRatio, float crunch, int bitDepth)
    {
        buf_[writePos_] = input;

        float out = 0.0f;

        for (int g = 0; g < NUM_GRAINS; ++g)
        {
            // Window: blend Hann→rectangular with crunch
            float hann = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::twoPi * phase_[g]));
            float w    = hann + crunch * (1.0f - hann);

            // Read position wrap
            int   idx  = static_cast<int> (readPos_[g]) % MAX_BUF;
            if (idx < 0) idx += MAX_BUF;

            float sample;
            if (crunch > 0.5f)
            {
                sample = buf_[idx]; // nearest-neighbour
            }
            else
            {
                float frac    = static_cast<float> (readPos_[g] - std::floor (readPos_[g]));
                int   nextIdx = (idx + 1) % MAX_BUF;
                sample = buf_[idx] * (1.0f - frac) + buf_[nextIdx] * frac;

                // Light noise injection proportional to crunch
                if (crunch > 0.0f)
                    sample += noiseDist_ (rng_) * crunch * 0.005f;
            }

            // Bit-depth reduction
            if (bitDepth < 16)
            {
                float steps = std::pow (2.0f, static_cast<float> (bitDepth - 1));
                sample       = std::round (sample * steps) / steps;
            }

            out += w * sample;

            // Advance grain
            readPos_[g] += pitchRatio;
            phase_[g]   += 1.0f / static_cast<float> (grainLen_);

            // Grain finished – snap read head back to near write head
            if (phase_[g] >= 1.0f)
            {
                phase_[g]  -= 1.0f;
                double base = static_cast<double> (writePos_) - grainLen_;
                double offs = static_cast<double> (g) * grainLen_ / NUM_GRAINS;
                readPos_[g] = base + offs;
                while (readPos_[g] < 0.0) readPos_[g] += MAX_BUF;
            }
        }

        writePos_ = (writePos_ + 1) % MAX_BUF;
        return out * 0.5f; // normalise two grains
    }

    // Latency introduced (half a grain)
    int getLatencySamples() const { return grainLen_ / 2; }

private:
    double                              sr_        = 44100.0;
    int                                 grainLen_  = 1764;
    int                                 writePos_  = 0;
    std::vector<float>                  buf_;
    double                              readPos_[NUM_GRAINS] = {};
    float                               phase_[NUM_GRAINS]   = {};
    std::mt19937                        rng_;
    std::uniform_real_distribution<float> noiseDist_{ -1.0f, 1.0f };
};
