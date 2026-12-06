#include "engine/SampleCache.h"

#include <algorithm>

namespace mrsoundz
{

SampleCache::SampleCache (juce::int64 maxBytesToUse)
    : maxBytes (maxBytesToUse)
{
    formats.registerBasicFormats();
}

SampleCache::~SampleCache()
{
    pool.removeAllJobs (true, 5000);
}

SampleData::Ptr SampleCache::decode (const juce::File& file, juce::AudioFormatManager& formatManager,
                                     juce::int64 maxBytesAllowed)
{
    if (! file.existsAsFile())
        return nullptr;

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0 || reader->numChannels == 0)
        return nullptr;

    const auto bytes = reader->lengthInSamples * (juce::int64) reader->numChannels * (juce::int64) sizeof (float);
    if (bytes > maxBytesAllowed || reader->lengthInSamples > std::numeric_limits<int>::max())
        return nullptr;

    SampleData::Ptr data (new SampleData());
    data->sampleRate = reader->sampleRate;
    data->buffer.setSize ((int) reader->numChannels, (int) reader->lengthInSamples);
    if (! reader->read (&data->buffer, 0, (int) reader->lengthInSamples, 0, true, true))
        return nullptr;

    return data;
}

SampleData::Ptr SampleCache::get (const juce::File& file)
{
    const juce::ScopedLock sl (lock);
    for (auto& item : items)
    {
        if (item.file == file)
        {
            item.stamp = ++clock;
            return item.data;
        }
    }
    return nullptr;
}

void SampleCache::preload (const juce::File& file)
{
    {
        const juce::ScopedLock sl (lock);
        if (inFlight.contains (file))
            return;
        for (const auto& item : items)
            if (item.file == file)
                return;
        inFlight.add (file);
    }

    pool.addJob ([this, file]
    {
        // Un seul sample ne prend pas plus de la moitie du budget.
        auto data = decode (file, formats, maxBytes / 2);
        const bool ok = data != nullptr;
        if (ok)
            store (file, std::move (data));

        {
            const juce::ScopedLock sl (lock);
            inFlight.removeFirstMatchingValue (file);
        }

        juce::MessageManager::callAsync ([weak = juce::WeakReference<SampleCache> (this), file, ok]
        {
            if (weak != nullptr && weak->onLoaded != nullptr)
                weak->onLoaded (file, ok);
        });
    });
}

void SampleCache::store (const juce::File& file, SampleData::Ptr data)
{
    const juce::ScopedLock sl (lock);
    items.push_back ({ file, std::move (data), ++clock });

    auto used = [this]
    {
        juce::int64 total = 0;
        for (const auto& item : items)
            total += item.data->sizeInBytes();
        return total;
    };

    while (items.size() > 1 && used() > maxBytes)
    {
        const auto oldest = std::min_element (items.begin(), items.end(),
                                              [] (const Item& a, const Item& b) { return a.stamp < b.stamp; });
        items.erase (oldest);
    }
}

juce::int64 SampleCache::bytesUsed() const
{
    const juce::ScopedLock sl (lock);
    juce::int64 total = 0;
    for (const auto& item : items)
        total += item.data->sizeInBytes();
    return total;
}

} // namespace mrsoundz
