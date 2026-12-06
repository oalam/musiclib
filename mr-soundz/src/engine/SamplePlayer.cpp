#include "engine/SamplePlayer.h"

#include <cmath>

namespace mrsoundz
{

namespace
{
    float readFrame (const float* data, juce::int64 length, juce::int64 index) noexcept
    {
        return index >= 0 && index < length ? data[index] : 0.0f;
    }

    /** Interpolation de Hermite (Catmull-Rom) entre data[index] et data[index + 1]. */
    float hermite (const float* data, juce::int64 length, juce::int64 index, float t) noexcept
    {
        const float y0 = readFrame (data, length, index - 1);
        const float y1 = readFrame (data, length, index);
        const float y2 = readFrame (data, length, index + 1);
        const float y3 = readFrame (data, length, index + 2);
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    }
}

SamplePlayer::~SamplePlayer()
{
    // Le thread audio est arrete a ce stade.
    delete pending.exchange (nullptr);
    delete active;
    delete fading;
    delete twin;
    collectGarbage();
}

void SamplePlayer::prepare (double outputSampleRate) noexcept
{
    if (outputSampleRate > 0.0)
        outputRate.store (outputSampleRate);
}

void SamplePlayer::post (Voice* voice)
{
    // Un ordre pas encore lu par le thread audio est remplace, et libere ici.
    delete pending.exchange (voice);
    collectGarbage();
}

void SamplePlayer::play (SampleData::Ptr sample, double startSeconds)
{
    if (sample == nullptr || sample->buffer.getNumSamples() == 0 || sample->sampleRate <= 0.0)
    {
        stop();
        return;
    }

    auto* voice = new Voice();
    voice->startFrames = juce::jlimit (0.0, (double) sample->buffer.getNumSamples(),
                                       startSeconds * sample->sampleRate);
    voice->positionFrames = voice->startFrames;
    voice->spare = new Voice();
    voice->sample = std::move (sample);
    post (voice);
}

void SamplePlayer::stop()
{
    post (new Voice());
}

void SamplePlayer::collectGarbage()
{
    int start1, size1, start2, size2;
    garbageFifo.prepareToRead (garbageFifo.getNumReady(), start1, size1, start2, size2);
    for (int i = 0; i < size1; ++i) delete garbage[(size_t) (start1 + i)];
    for (int i = 0; i < size2; ++i) delete garbage[(size_t) (start2 + i)];
    garbageFifo.finishedRead (size1 + size2);
}

void SamplePlayer::retire (Voice* voice) noexcept
{
    if (voice == nullptr)
        return;

    int start1, size1, start2, size2;
    garbageFifo.prepareToWrite (1, start1, size1, start2, size2);
    if (size1 + size2 == 1)
    {
        garbage[(size_t) (size1 == 1 ? start1 : start2)] = voice;
        garbageFifo.finishedWrite (1);
    }
    else
    {
        // File pleine : 64 voix rendues sans passage du thread message. On
        // prefere une liberation sur le thread audio a une fuite.
        delete voice;
    }
}

bool SamplePlayer::renderVoice (Voice& voice, juce::AudioBuffer<float>& out, int offset, int numFrames,
                                float gain, float gainStep, int& fadeFramesLeft) noexcept
{
    const auto& source = voice.sample->buffer;
    const auto sourceLength = (juce::int64) source.getNumSamples();
    const int sourceChannels = source.getNumChannels();
    const double step = voice.sample->sampleRate / outputRate.load (std::memory_order_relaxed);
    const bool sameRate = juce::approximatelyEqual (step, 1.0);
    const bool isFade = gainStep < 0.0f;
    const int outChannels = out.getNumChannels();

    for (int i = offset; i < offset + numFrames; ++i)
    {
        if (voice.positionFrames >= (double) sourceLength)
            return true;
        if (isFade && fadeFramesLeft <= 0)
            return true;

        const auto index = (juce::int64) voice.positionFrames;
        const auto frac = (float) (voice.positionFrames - (double) index);

        for (int ch = 0; ch < outChannels; ++ch)
        {
            const float* data = source.getReadPointer (ch % sourceChannels);
            const float value = sameRate ? data[index] : hermite (data, sourceLength, index, frac);
            out.getWritePointer (ch)[i] += value * gain;
        }

        voice.positionFrames += step;
        if (isFade)
        {
            gain = juce::jmax (0.0f, gain + gainStep);
            --fadeFramesLeft;
        }
    }

    return voice.positionFrames >= (double) sourceLength || (isFade && fadeFramesLeft <= 0);
}

void SamplePlayer::retrigger() noexcept
{
    if (active == nullptr)
        return;

    if (twin == nullptr)
    {
        // Pas de voix libre (periode plus courte que le fondu) : reprise sur place.
        active->positionFrames = active->startFrames;
        return;
    }

    retire (fading);
    fading = active;
    fadeLeft = fadeLength;

    twin->sample = fading->sample;
    twin->startFrames = fading->startFrames;
    twin->positionFrames = fading->startFrames;
    active = twin;
    twin = nullptr;
}

void SamplePlayer::renderSegment (juce::AudioBuffer<float>& out, int offset, int numFrames, bool looping) noexcept
{
    if (fading != nullptr)
    {
        const float gain = (float) fadeLeft / (float) fadeLength;
        if (renderVoice (*fading, out, offset, numFrames, gain, -1.0f / (float) fadeLength, fadeLeft))
        {
            if (twin == nullptr && active != nullptr && fading->sample == active->sample)
            {
                // Meme sample que la voix active : la voix sert au prochain
                // redeclenchement, sans rien liberer ici.
                fading->sample = nullptr;
                twin = fading;
            }
            else
            {
                retire (fading);
            }
            fading = nullptr;
        }
    }

    if (active != nullptr)
    {
        int unused = 0;
        const bool finished = renderVoice (*active, out, offset, numFrames, 1.0f, 0.0f, unused);
        position.store (active->positionFrames / active->sample->sampleRate, std::memory_order_relaxed);
        // En boucle, un sample termine attend le prochain declenchement.
        if (finished && ! looping)
        {
            retire (active);
            active = nullptr;
        }
    }
}

void SamplePlayer::render (juce::AudioBuffer<float>& out) noexcept
{
    if (auto* next = pending.exchange (nullptr))
    {
        if (active != nullptr)
        {
            // Une coupure deja en cours est abandonnee au profit de la nouvelle.
            retire (fading);
            fading = active;
            fadeLeft = fadeLength;
        }

        retire (twin);
        twin = next->spare;
        next->spare = nullptr;
        elapsed = 0.0;

        if (next->sample != nullptr)
        {
            active = next;
        }
        else
        {
            active = nullptr;
            retire (next);
        }
    }

    // Periode en echantillons de sortie ; jamais plus courte que deux fondus.
    const double seconds = loopPeriod.load (std::memory_order_relaxed);
    const double period = seconds > 0.0
                              ? juce::jmax (2.0 * fadeLength, seconds * outputRate.load (std::memory_order_relaxed))
                              : 0.0;

    const int total = out.getNumSamples();
    int offset = 0;
    while (offset < total)
    {
        const bool looping = period > 0.0 && active != nullptr;
        int count = total - offset;
        if (looping)
            count = juce::jmin (count, juce::jmax (1, (int) std::ceil (period - elapsed)));

        renderSegment (out, offset, count, looping);
        offset += count;

        if (looping)
        {
            elapsed += count;
            if (elapsed >= period)
            {
                elapsed -= period;   // le reste fractionnaire est garde : pas de derive
                retrigger();
            }
        }
    }

    playing.store (active != nullptr, std::memory_order_relaxed);
}

} // namespace mrsoundz
