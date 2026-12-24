#include "app/SynthHost.h"

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace misstables
{

SynthHost::SynthHost()
    : synth (std::make_unique<Synth> (factor))
{
    restoreAudio();
    devices.addAudioCallback (this);
    devices.addMidiInputDeviceCallback ({}, this); // toutes les entrees cochees dans « Audio / MIDI... »
    devices.addChangeListener (this);
    keys.addListener (this);

    // Port virtuel : mr-brain, un sequenceur ou un clavier logiciel y envoient leurs notes.
    virtualIn = juce::MidiInput::createNewDevice (virtualPortName, this);
    if (virtualIn != nullptr)
        virtualIn->start();
}

SynthHost::~SynthHost()
{
    if (virtualIn != nullptr)
        virtualIn->stop();
    keys.removeListener (this);
    devices.removeChangeListener (this);
    devices.removeMidiInputDeviceCallback ({}, this);
    devices.removeAudioCallback (this);
}

juce::File SynthHost::settingsFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Application Support").getChildFile ("miss-tables");
}

void SynthHost::restoreAudio()
{
    if (auto saved = juce::parseXML (settingsFolder().getChildFile ("audio.xml")))
    {
        devices.initialise (0, 2, saved.get(), true);
        return;
    }
    // Premier lancement : la sortie courante du Mac, a 48 kHz.
    devices.initialise (0, 2, nullptr, true);
    auto setup = devices.getAudioDeviceSetup();
    setup.sampleRate = sampleRate;
    devices.setAudioDeviceSetup (setup, false);
}

void SynthHost::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (auto state = devices.createStateXml())
    {
        settingsFolder().createDirectory();
        state->writeTo (settingsFolder().getChildFile ("audio.xml"));
    }
}

juce::String SynthHost::loadPatch (const juce::File& fileToLoad)
{
    Patch read;
    try
    {
        read = loadPatchFile (fileToLoad.getFullPathName().toStdString());
    }
    catch (const PatchError& e)
    {
        return e.what();
    }
    fileBus = read.bus;
    {
        const juce::SpinLock::ScopedLockType lock (swapLock);
        synth->loadPatch (read);
        // Un patch sans objet "bus" laisse le bus du moteur tel quel : la copie
        // montre ce qui sonne.
        BusParams now {};
        for (std::size_t b = 0; b < now.size(); ++b)
            now[b] = synth->bus ((int) b);
        read.bus = now;
    }
    patch = std::move (read);
    file = fileToLoad;
    dirty = false;
    busDirty = false;
    return {};
}

void SynthHost::setParam (int id, float value)
{
    if (id < 0 || id >= icon::idCount)
        return;
    dirty = true;
    if (icon::isBus (id))
    {
        if (! patch.bus)
            patch.bus = defaultBus();
        (*patch.bus)[(std::size_t) (id - icon::busFirst)] = value;
        busDirty = true;
        push ({ host::Event::Kind::bus, id - icon::busFirst, value, host::nowMs() });
        return;
    }
    patch.params[(std::size_t) id] = value;
    push ({ host::Event::Kind::param, id, value, host::nowMs() });
}

void SynthHost::watch (const std::array<int, Live::cases>& ids)
{
    watched = ids;
    for (std::size_t k = 0; k < ids.size(); ++k)
        push ({ host::Event::Kind::watch, (int) k, (float) ids[k], host::nowMs() });
}

juce::String SynthHost::savePatch (const juce::File& target)
{
    // Le texte de depart : le fichier du patch, relu a l'instant ; sans fichier, un objet vide.
    const bool hasFile = file.existsAsFile();
    const auto text = hasFile ? file.loadFileAsString().toStdString() : std::string ("{}");
    Patch toWrite = patch;
    if (! busDirty) // bus non touche : le fichier garde ce qu'il en disait
        toWrite.bus = fileBus;
    if (! hasFile)
        toWrite.name = target.getFileNameWithoutExtension().toStdString();
    const auto tables = std::filesystem::absolute ((hasFile ? file : target).getFullPathName().toStdString())
                            .parent_path().parent_path() / "tables";
    std::string out;
    try
    {
        out = updatePatchJson (text, toWrite, tables);
    }
    catch (const PatchError& e)
    {
        return e.what();
    }
    if (! target.replaceWithText (juce::String::fromUTF8 (out.c_str()), false, false, "\n"))
        return "cannot write " + target.getFullPathName();
    patch.name = toWrite.name;
    file = target;
    dirty = false;
    if (busDirty)
        fileBus = patch.bus;
    busDirty = false;
    return {};
}

void SynthHost::testNote (bool down)
{
    if (down == (heldTestNote >= 0))
        return;
    if (down)
    {
        heldTestNote = lastNote.load();
        push ({ host::Event::Kind::noteOn, heldTestNote, 0.8f, host::nowMs() });
    }
    else
    {
        push ({ host::Event::Kind::noteOff, heldTestNote, 0.0f, host::nowMs() });
        heldTestNote = -1;
    }
}

void SynthHost::setOversampling (int factorToUse)
{
    auto fresh = std::make_unique<Synth> (factorToUse);
    fresh->loadPatch (patch);
    for (std::size_t k = 0; k < watched.size(); ++k) // le nouveau moteur suit la meme page
        fresh->watch ((int) k, watched[k]);
    factor = fresh->oversampling();
    {
        const juce::SpinLock::ScopedLockType lock (swapLock);
        synth.swap (fresh);
    }
}

juce::String SynthHost::audioSummary() const
{
    auto* device = devices.getCurrentAudioDevice();
    if (device == nullptr)
        return "no device";
    return device->getName() + ", " + juce::String (device->getCurrentSampleRate(), 0) + " Hz, block "
        + juce::String (device->getCurrentBufferSizeSamples());
}

juce::String SynthHost::midiSummary() const
{
    juce::StringArray names;
    if (virtualIn != nullptr)
        names.add (juce::String (virtualPortName) + " (virtual)");
    for (const auto& info : juce::MidiInput::getAvailableDevices())
        if (devices.isMidiInputDeviceEnabled (info.identifier))
            names.add (info.name);
    return names.isEmpty() ? juce::String ("none") : names.joinIntoString (", ");
}

//==============================================================================
void SynthHost::push (const host::Event& event) noexcept
{
    const juce::SpinLock::ScopedLockType lock (pushLock);
    queue.push (event); // pleine : l'evenement est perdu
}

void SynthHost::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& message)
{
    const auto* data = message.getRawData();
    const int size = message.getRawDataSize();
    host::Event event;
    if (size >= 1 && host::fromMidi (data[0], size > 1 ? data[1] : 0, size > 2 ? data[2] : 0, host::nowMs(), event))
    {
        if (event.kind == host::Event::Kind::noteOn)
            lastNote.store (event.note);
        push (event);
    }
}

void SynthHost::handleNoteOn (juce::MidiKeyboardState*, int, int note, float velocity)
{
    lastNote.store (note);
    push ({ host::Event::Kind::noteOn, note, velocity, host::nowMs() });
}

void SynthHost::handleNoteOff (juce::MidiKeyboardState*, int, int note, float)
{
    push ({ host::Event::Kind::noteOff, note, 0.0f, host::nowMs() });
}

//==============================================================================
void SynthHost::audioDeviceAboutToStart (juce::AudioIODevice* device)
{
    const auto size = (std::size_t) std::max (device->getCurrentBufferSizeSamples(), 4096);
    scratchL.assign (size, 0.0f);
    scratchR.assign (size, 0.0f);
    rateIs48k.store (std::abs (device->getCurrentSampleRate() - sampleRate) < 1.0);
    lastCallbackMs = 0.0;
}

void SynthHost::audioDeviceIOCallbackWithContext (const float* const*, int,
                                                  float* const* outputs, int numOutputs,
                                                  int numSamples,
                                                  const juce::AudioIODeviceCallbackContext&)
{
    const juce::ScopedNoDenormals noDenormals;
    const double startMs = host::nowMs();
    const int frames = std::min (numSamples, (int) scratchL.size());

    const juce::SpinLock::ScopedTryLockType lock (swapLock);
    if (lock.isLocked())
    {
        // Les evenements arrives depuis le rappel precedent sont joues a leur place dans ce bloc.
        player.render (*synth, queue, scratchL.data(), scratchR.data(), frames,
                       lastCallbackMs > 0.0 ? lastCallbackMs : startMs);
        voices.store (synth->activeVoices());
        Live now;
        synth->live (now);
        liveCell.publish (now);
    }
    else
    {
        std::fill_n (scratchL.begin(), frames, 0.0f);
        std::fill_n (scratchR.begin(), frames, 0.0f);
    }
    lastCallbackMs = startMs;

    for (int channel = 0; channel < numOutputs; ++channel)
    {
        if (outputs[channel] == nullptr)
            continue;
        const auto& from = channel == 1 ? scratchR : scratchL;
        if (channel < 2)
            std::copy_n (from.begin(), frames, outputs[channel]);
        std::fill (outputs[channel] + (channel < 2 ? frames : 0), outputs[channel] + numSamples, 0.0f);
    }

    if (frames > 0)
    {
        const auto ratio = (float) ((host::nowMs() - startMs) / (frames * 1000.0 / sampleRate));
        loadMean.store (loadMean.load() + 0.05f * (ratio - loadMean.load()));
        if (ratio > loadPeak.load())
            loadPeak.store (ratio);
    }
}

} // namespace misstables
