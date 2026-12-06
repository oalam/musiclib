#include "engine/SampleCache.h"

#include <catch2/catch_test_macros.hpp>

using mrsoundz::SampleCache;

namespace
{
    /** Ecrit un WAV flottant 32 bits : canal c, echantillon i -> (i % 100) / 100, signe selon le canal. */
    juce::File writeWav (const juce::File& dir, const juce::String& name, int channels, int frames, double rate)
    {
        juce::AudioBuffer<float> buffer (channels, frames);
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < frames; ++i)
                buffer.setSample (ch, i, (ch == 0 ? 1.0f : -1.0f) * (float) (i % 100) / 100.0f);

        const auto file = dir.getChildFile (name);
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        REQUIRE (stream != nullptr);
        juce::WavAudioFormat wav;
        const auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                             .withSampleRate (rate)
                                                             .withNumChannels (channels)
                                                             .withBitsPerSample (32)
                                                             .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        REQUIRE (writer != nullptr);
        REQUIRE (writer->writeFromAudioSampleBuffer (buffer, 0, frames));
        return file;
    }

    struct TempDir
    {
        juce::File dir = juce::File::createTempFile ("mr-soundz-tests");
        TempDir() { dir.createDirectory(); }
        ~TempDir() { dir.deleteRecursively(); }
    };

    mrsoundz::SampleData::Ptr waitFor (SampleCache& cache, const juce::File& file)
    {
        for (int i = 0; i < 400; ++i)
        {
            if (auto data = cache.get (file))
                return data;
            juce::Thread::sleep (5);
        }
        return nullptr;
    }
}

TEST_CASE ("decode rend les echantillons du fichier", "[engine][cache]")
{
    const TempDir tmp;
    const auto file = writeWav (tmp.dir, "a.wav", 2, 1000, 44100.0);
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    const auto data = SampleCache::decode (file, formats, 1 << 20);
    REQUIRE (data != nullptr);
    REQUIRE (data->sampleRate == 44100.0);
    REQUIRE (data->buffer.getNumChannels() == 2);
    REQUIRE (data->buffer.getNumSamples() == 1000);
    REQUIRE (data->buffer.getSample (0, 37) == 0.37f);
    REQUIRE (data->buffer.getSample (1, 37) == -0.37f);
}

TEST_CASE ("decode refuse un fichier absent, illisible ou trop gros", "[engine][cache]")
{
    const TempDir tmp;
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    REQUIRE (SampleCache::decode (tmp.dir.getChildFile ("absent.wav"), formats, 1 << 20) == nullptr);

    const auto junk = tmp.dir.getChildFile ("junk.wav");
    junk.replaceWithText ("ceci n'est pas un wav");
    REQUIRE (SampleCache::decode (junk, formats, 1 << 20) == nullptr);

    const auto big = writeWav (tmp.dir, "big.wav", 1, 1000, 48000.0);   // 4000 octets decodes
    REQUIRE (SampleCache::decode (big, formats, 3999) == nullptr);
    REQUIRE (SampleCache::decode (big, formats, 4000) != nullptr);
}

TEST_CASE ("preload decode en arriere-plan", "[engine][cache]")
{
    const juce::ScopedJuceInitialiser_GUI juce_runtime;
    const TempDir tmp;
    const auto file = writeWav (tmp.dir, "a.wav", 1, 500, 48000.0);

    SampleCache cache;
    REQUIRE (cache.get (file) == nullptr);
    cache.preload (file);
    cache.preload (file);   // deja en cours : sans effet

    const auto data = waitFor (cache, file);
    REQUIRE (data != nullptr);
    REQUIRE (data->buffer.getNumSamples() == 500);
    REQUIRE (cache.bytesUsed() == 2000);
}

TEST_CASE ("le plus ancien sort quand le budget est depasse", "[engine][cache]")
{
    const juce::ScopedJuceInitialiser_GUI juce_runtime;
    const TempDir tmp;
    const auto a = writeWav (tmp.dir, "a.wav", 1, 500, 48000.0);   // 2000 octets chacun
    const auto b = writeWav (tmp.dir, "b.wav", 1, 500, 48000.0);
    const auto c = writeWav (tmp.dir, "c.wav", 1, 500, 48000.0);

    SampleCache cache (4500);
    cache.preload (a);
    REQUIRE (waitFor (cache, a) != nullptr);
    cache.preload (b);
    REQUIRE (waitFor (cache, b) != nullptr);
    REQUIRE (cache.get (a) != nullptr);   // a redevient le plus recent
    cache.preload (c);
    REQUIRE (waitFor (cache, c) != nullptr);

    REQUIRE (cache.get (b) == nullptr);
    REQUIRE (cache.get (a) != nullptr);
    REQUIRE (cache.bytesUsed() == 4000);
}
