#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace mrsoundz
{

/** Un sample decode en entier en memoire. Immuable une fois publie. */
struct SampleData final : juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<SampleData>;

    juce::AudioBuffer<float> buffer;
    double sampleRate = 0.0;

    double lengthSeconds() const noexcept
    {
        return sampleRate > 0.0 ? buffer.getNumSamples() / sampleRate : 0.0;
    }

    juce::int64 sizeInBytes() const noexcept
    {
        return (juce::int64) buffer.getNumChannels() * buffer.getNumSamples() * (juce::int64) sizeof (float);
    }
};

} // namespace mrsoundz
