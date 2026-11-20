#pragma once

#include <JuceHeader.h>
#include <cmath>

// AI-assisted portfolio update. Linked-channel peak protection for deck recordings
// and the final mix. This is an emergency sample-peak limiter, not a mastering DSP.
class PeakLimiter
{
public:
    void prepare(double sampleRate)
    {
        gain = 1.0f;
        release = static_cast<float>(1.0 - std::exp(-1.0 / (0.05 * sampleRate)));
    }

    void process(const juce::AudioSourceChannelInfo& info)
    {
        if (info.buffer == nullptr)
            return;

        auto* const* channels = info.buffer->getArrayOfWritePointers();
        const int numChannels = info.buffer->getNumChannels();

        for (int sample = info.startSample; sample < info.startSample + info.numSamples; ++sample)
        {
            float peak = 0.0f;
            for (int channel = 0; channel < numChannels; ++channel)
            {
                if (!std::isfinite(channels[channel][sample]))
                    channels[channel][sample] = 0.0f;

                peak = juce::jmax(peak, std::abs(channels[channel][sample]));
            }

            const float requiredGain = peak > ceiling ? ceiling / peak : 1.0f;
            // Immediate attack, 50 ms release; both stereo channels use one gain.
            gain = juce::jmin(requiredGain, gain + release * (1.0f - gain));

            for (int channel = 0; channel < numChannels; ++channel)
                channels[channel][sample] *= gain;
        }
    }

    static constexpr float ceiling = 0.98f;

private:
    float gain = 1.0f;
    float release = 1.0f;
};
