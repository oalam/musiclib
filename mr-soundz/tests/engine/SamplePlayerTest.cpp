#include "engine/SamplePlayer.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

using mrsoundz::SampleData;
using mrsoundz::SamplePlayer;

namespace
{
    /** Rampe connue : canal c, echantillon i -> (i + 1) / n, signe inverse sur le canal 1. */
    SampleData::Ptr ramp (int channels, int frames, double rate)
    {
        SampleData::Ptr data (new SampleData());
        data->sampleRate = rate;
        data->buffer.setSize (channels, frames);
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < frames; ++i)
                data->buffer.setSample (ch, i, (ch == 0 ? 1.0f : -1.0f) * (float) (i + 1) / (float) frames);
        return data;
    }

    juce::AudioBuffer<float> renderBlock (SamplePlayer& player, int frames, int channels = 2)
    {
        juce::AudioBuffer<float> out (channels, frames);
        out.clear();
        player.render (out);
        return out;
    }
}

TEST_CASE ("rendu exact d'un sample a la frequence de la sortie", "[engine][player]")
{
    SamplePlayer player;
    player.prepare (48000.0);
    const auto sample = ramp (2, 300, 48000.0);
    player.play (sample);

    const auto first = renderBlock (player, 256);
    REQUIRE (player.isPlaying());
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < 256; ++i)
            REQUIRE (first.getSample (ch, i) == sample->buffer.getSample (ch, i));

    const auto second = renderBlock (player, 256);
    for (int i = 0; i < 44; ++i)
        REQUIRE (second.getSample (0, i) == sample->buffer.getSample (0, 256 + i));
    for (int i = 44; i < 256; ++i)
        REQUIRE (second.getSample (0, i) == 0.0f);

    REQUIRE_FALSE (player.isPlaying());
}

TEST_CASE ("sans ordre, le lecteur ne touche pas la sortie", "[engine][player]")
{
    SamplePlayer player;
    player.prepare (48000.0);
    const auto out = renderBlock (player, 64);
    REQUIRE (out.getMagnitude (0, 64) == 0.0f);
    REQUIRE_FALSE (player.isPlaying());
}

TEST_CASE ("lecture depuis un point du sample", "[engine][player]")
{
    SamplePlayer player;
    player.prepare (1000.0);
    const auto sample = ramp (1, 1000, 1000.0);
    player.play (sample, 0.5);

    const auto out = renderBlock (player, 16);
    REQUIRE (out.getSample (0, 0) == sample->buffer.getSample (0, 500));
    REQUIRE_THAT (player.positionSeconds(), Catch::Matchers::WithinAbs (0.516, 1e-9));
}

TEST_CASE ("un sample mono sort sur les deux canaux", "[engine][player]")
{
    SamplePlayer player;
    player.prepare (48000.0);
    player.play (ramp (1, 64, 48000.0));

    const auto out = renderBlock (player, 64);
    for (int i = 0; i < 64; ++i)
        REQUIRE (out.getSample (0, i) == out.getSample (1, i));
    REQUIRE (out.getSample (1, 63) == 1.0f);
}

TEST_CASE ("stop coupe par un fondu puis le silence", "[engine][player]")
{
    SamplePlayer player;
    player.prepare (48000.0);
    SampleData::Ptr data (new SampleData());
    data->sampleRate = 48000.0;
    data->buffer.setSize (1, 4800);
    for (int i = 0; i < 4800; ++i)
        data->buffer.setSample (0, i, 1.0f);

    player.play (data);
    renderBlock (player, 256);
    player.stop();

    const auto fade = renderBlock (player, 256, 1);
    REQUIRE_FALSE (player.isPlaying());
    REQUIRE (fade.getSample (0, 0) == 1.0f);
    for (int i = 1; i < SamplePlayer::fadeLength; ++i)
        REQUIRE (fade.getSample (0, i) < fade.getSample (0, i - 1));
    for (int i = SamplePlayer::fadeLength; i < 256; ++i)
        REQUIRE (fade.getSample (0, i) == 0.0f);

    REQUIRE (renderBlock (player, 256, 1).getMagnitude (0, 256) == 0.0f);
}

TEST_CASE ("un nouveau sample remplace le precedent", "[engine][player]")
{
    SamplePlayer player;
    player.prepare (48000.0);
    const auto first = ramp (1, 48000, 48000.0);
    SampleData::Ptr second (new SampleData());
    second->sampleRate = 48000.0;
    second->buffer.setSize (1, 1024);
    second->buffer.clear();

    player.play (first);
    renderBlock (player, 256);
    player.play (second);
    renderBlock (player, 256);   // fondu du premier termine (128 < 256)

    // Le second est silencieux : seul un reste du premier ferait du signal.
    REQUIRE (renderBlock (player, 256, 1).getMagnitude (0, 256) == 0.0f);
    REQUIRE (player.isPlaying());
}

TEST_CASE ("reechantillonnage quand le fichier et la sortie different", "[engine][player]")
{
    SamplePlayer player;
    player.prepare (48000.0);

    // Sinus de 100 Hz a 24 kHz, joue sur une sortie a 48 kHz : deux fois plus d'echantillons.
    SampleData::Ptr data (new SampleData());
    data->sampleRate = 24000.0;
    data->buffer.setSize (1, 2400);
    for (int i = 0; i < 2400; ++i)
        data->buffer.setSample (0, i, (float) std::sin (juce::MathConstants<double>::twoPi * 100.0 * i / 24000.0));

    player.play (data);
    const auto out = renderBlock (player, 4096, 1);
    REQUIRE (player.isPlaying());
    for (int i = 4; i < 4000; ++i)
    {
        const auto expected = std::sin (juce::MathConstants<double>::twoPi * 100.0 * i / 48000.0);
        REQUIRE_THAT ((double) out.getSample (0, i), Catch::Matchers::WithinAbs (expected, 1e-3));
    }

    renderBlock (player, 4096, 1);
    REQUIRE_FALSE (player.isPlaying());
}

TEST_CASE ("ordres en rafale sans rendu : rien ne fuit", "[engine][player]")
{
    SamplePlayer player;
    player.prepare (48000.0);
    const auto sample = ramp (1, 64, 48000.0);
    for (int i = 0; i < 200; ++i)
        player.play (sample);
    for (int i = 0; i < 200; ++i)
    {
        player.play (sample);
        renderBlock (player, 32);
    }
    player.collectGarbage();
    renderBlock (player, 256);
    player.collectGarbage();

    // Le lecteur a rendu toutes ses references : il ne reste que la notre.
    renderBlock (player, 256);
    player.collectGarbage();
    REQUIRE (sample->getReferenceCount() == 1);
}

TEST_CASE ("boucle : un sample court est relance a chaque periode", "[engine][player][loop]")
{
    SamplePlayer player;
    player.prepare (48000.0);
    player.setLoopPeriod (1000.0 / 48000.0);   // 1000 echantillons
    const auto sample = ramp (1, 300, 48000.0);
    player.play (sample);

    juce::AudioBuffer<float> out (1, 3500);
    out.clear();
    for (int start = 0; start < 3500; start += 250)   // blocs de 250 : la periode tombe en bord et en milieu de bloc
    {
        juce::AudioBuffer<float> block (out.getArrayOfWritePointers(), 1, start, 250);
        player.render (block);
    }

    for (int cycle = 0; cycle < 3; ++cycle)
    {
        for (int i = 0; i < 300; ++i)
            REQUIRE (out.getSample (0, cycle * 1000 + i) == sample->buffer.getSample (0, i));
        for (int i = 300; i < 1000; ++i)
            REQUIRE (out.getSample (0, cycle * 1000 + i) == 0.0f);
    }
    REQUIRE (player.isPlaying());   // en attente du prochain declenchement

    player.setLoopPeriod (0.0);
    renderBlock (player, 256, 1);
    REQUIRE_FALSE (player.isPlaying());
}

TEST_CASE ("boucle : un sample long est coupe et relance, sans derive", "[engine][player][loop]")
{
    SamplePlayer player;
    player.prepare (48000.0);
    player.setLoopPeriod (1000.5 / 48000.0);   // periode non entiere
    const auto sample = ramp (1, 48000, 48000.0);
    player.play (sample);

    juce::AudioBuffer<float> out (1, 4096);
    out.clear();
    for (int start = 0; start < 4096; start += 256)
    {
        juce::AudioBuffer<float> block (out.getArrayOfWritePointers(), 1, start, 256);
        player.render (block);
    }

    // Declenchements a 0, 1001, 2001, 3002 (1000,5 arrondi au-dessus, reste garde).
    for (const int trigger : { 0, 1001, 2001, 3002 })
        for (int i = SamplePlayer::fadeLength; i < 900; ++i)   // fondu de la voix precedente termine
            REQUIRE (out.getSample (0, trigger + i) == sample->buffer.getSample (0, i));

    // Au point de coupure, l'ancienne voix est encore la, en fondu.
    REQUIRE (out.getSample (0, 1001) > sample->buffer.getSample (0, 0));

    player.stop();
    renderBlock (player, 512, 1);
    renderBlock (player, 512, 1);
    player.collectGarbage();
    REQUIRE_FALSE (player.isPlaying());
    REQUIRE (sample->getReferenceCount() == 1);
}

TEST_CASE ("boucle : la relance repart du point de depart choisi", "[engine][player][loop]")
{
    SamplePlayer player;
    player.prepare (1000.0);
    player.setLoopPeriod (0.5);                // 500 echantillons
    const auto sample = ramp (1, 1000, 1000.0);
    player.play (sample, 0.25);

    const auto out = renderBlock (player, 1000, 1);
    REQUIRE (out.getSample (0, 0) == sample->buffer.getSample (0, 250));
    REQUIRE (out.getSample (0, 500 + 200) == sample->buffer.getSample (0, 250 + 200));
}
