#pragma once

#include "engine/SampleData.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>

#include <functional>
#include <vector>

namespace mrsoundz
{

/** Samples decodes gardes en memoire, decodage sur des threads de travail.

    Jamais appele depuis le thread audio. Les plus anciens sortent du cache
    quand le budget memoire est depasse ; un sample encore joue reste vivant
    par son compteur de references. */
class SampleCache final
{
public:
    explicit SampleCache (juce::int64 maxBytes = 512 * 1024 * 1024);
    ~SampleCache();

    /** Decodage synchrone. Nul si le fichier est absent, illisible ou trop long. */
    static SampleData::Ptr decode (const juce::File&, juce::AudioFormatManager&, juce::int64 maxBytes);

    /** Sample deja en cache, sinon nul. */
    SampleData::Ptr get (const juce::File&);

    /** Lance le decodage en arriere-plan s'il n'est ni fait ni en cours. */
    void preload (const juce::File&);

    /** Appele sur le thread message a la fin d'un decodage. */
    std::function<void (const juce::File&, bool ok)> onLoaded;

    juce::int64 bytesUsed() const;

private:
    struct Item
    {
        juce::File file;
        SampleData::Ptr data;
        juce::uint64 stamp = 0;
    };

    void store (const juce::File&, SampleData::Ptr);

    const juce::int64 maxBytes;
    juce::AudioFormatManager formats;
    juce::CriticalSection lock;
    std::vector<Item> items;
    juce::Array<juce::File> inFlight;
    juce::uint64 clock = 0;
    juce::ThreadPool pool { 2 };

    JUCE_DECLARE_WEAK_REFERENCEABLE (SampleCache)
    JUCE_DECLARE_NON_COPYABLE (SampleCache)
};

} // namespace mrsoundz
