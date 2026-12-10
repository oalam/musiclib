#include "app/AudioHost.h"

#include "app/ProjectStore.h"

#include "engine/Messages.h"

namespace misstrack
{

namespace
{
    constexpr char dt2Hint[] = "Digitakt"; // sous-chaine du nom des ports MIDI et audio de la DT2
    constexpr int scanMs = 1000;
}

//==============================================================================
AudioHost::AudioHost()
{
    if (const int last = projectStore::last(); last >= 0) // projet repris au lancement
        requestLoad (last);
    restoreAudio();
    devices.addAudioCallback (this);
    devices.addChangeListener (this);
    timerCallback();
    startTimer (scanMs);
}

AudioHost::~AudioHost()
{
    stopTimer();
    devices.removeChangeListener (this);
    devices.removeAudioCallback (this);
    clockIn.reset();
    mk2In.reset();
}

juce::File AudioHost::settingsFile()
{
    const auto target = projectStore::folder().getChildFile ("audio.xml");
    // Jusqu'a la v0.25.2 le reglage etait dans `~/Library/mr-trackz` : il suit, une fois.
    const auto old = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                         .getChildFile ("mr-trackz").getChildFile ("audio.xml");
    if (old != target && old.existsAsFile() && ! target.existsAsFile() && target.getParentDirectory().createDirectory().wasOk())
        old.moveFileTo (target);
    return target;
}

void AudioHost::restoreAudio()
{
    if (auto saved = juce::parseXML (settingsFile()))
    {
        devices.initialise (2, 2, saved.get(), true);
        return;
    }

    // Premier lancement : jamais le micro du Mac en entree (larsen). La DT2
    // si elle est la, sinon aucune entree tant que rien n'est choisi.
    devices.initialise (2, 2, nullptr, true);
    auto setup = devices.getAudioDeviceSetup();
    setup.inputDeviceName.clear();
    if (auto* type = devices.getCurrentDeviceTypeObject())
        for (const auto& name : type->getDeviceNames (true))
            if (name.containsIgnoreCase (dt2Hint))
                setup.inputDeviceName = name;
    setup.useDefaultInputChannels = true;
    setup.sampleRate = 48000.0;
    devices.setAudioDeviceSetup (setup, false);
}

void AudioHost::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (auto state = devices.createStateXml())
    {
        settingsFile().getParentDirectory().createDirectory();
        state->writeTo (settingsFile());
    }
}

juce::String AudioHost::audioSummary() const
{
    auto* device = devices.getCurrentAudioDevice();
    if (device == nullptr)
        return "no device";
    const auto setup = devices.getAudioDeviceSetup();
    const auto in = setup.inputDeviceName.isEmpty() ? juce::String ("no input") : setup.inputDeviceName;
    return in + " -> " + setup.outputDeviceName + ", "
        + juce::String (device->getCurrentSampleRate(), 0) + " Hz, block "
        + juce::String (device->getCurrentBufferSizeSamples());
}

//==============================================================================
void AudioHost::requestLoad (int number)
{
    if (toEngine.pending.load()) // la case est encore au fil audio
        return;
    if (! projectStore::load (number, toEngine.data))
        return;
    toEngine.request = { ProjectRequest::Kind::load, number };
    toEngine.pending.store (true);
    projectStore::setLast (number);
}

void AudioHost::serviceProjects()
{
    if (! fromEngine.pending.load())
        return;
    const int number = fromEngine.request.number;
    if (fromEngine.request.kind == ProjectRequest::Kind::load)
        requestLoad (number);
    else if (projectStore::save (number, fromEngine.data))
        projectStore::setLast (number);
    fromEngine.pending.store (false);
}

void AudioHost::timerCallback()
{
    connect (clockIn, dt2Hint, false);
    connect (mk2In, mk2PortName, true);
}

void AudioHost::connect (std::unique_ptr<juce::MidiInput>& port, const juce::String& nameHint, bool exact)
{
    const auto available = juce::MidiInput::getAvailableDevices();

    if (port != nullptr)
    {
        for (const auto& info : available)
            if (info.identifier == port->getIdentifier())
                return; // toujours la
        port.reset();
    }

    for (const auto& info : available)
    {
        const bool match = exact ? info.name == nameHint : info.name.containsIgnoreCase (nameHint);
        if (! match)
            continue;
        port = juce::MidiInput::openDevice (info.identifier, this);
        if (port != nullptr)
        {
            port->start();
            return;
        }
    }
}

void AudioHost::handleIncomingMidiMessage (juce::MidiInput* source, const juce::MidiMessage& message)
{
    using host::Event;
    Event e;
    e.timeMs = host::nowMs();

    if (source == clockIn.get())
    {
        if (message.isMidiClock())         e.kind = Event::Kind::tick;
        else if (message.isMidiStart())    e.kind = Event::Kind::start;
        else if (message.isMidiStop())     e.kind = Event::Kind::stop;
        else if (message.isMidiContinue()) e.kind = Event::Kind::resume;
        else if (message.isProgramChange()) // pattern en cours : banque * 16 + rang, comme dans mr-brain
        {
            e.kind = Event::Kind::program;
            e.value = message.getProgramChangeNumber();
        }
        else return;
        clockQueue.push (e);
    }
    else if (source == mk2In.get() && message.isController() && message.getChannel() == 1
             && ! mk2Direct.load())
    {
        e.kind = Event::Kind::control;
        e.controller = message.getControllerNumber();
        e.value = message.getControllerValue();
        mk2Queue.push (e);
    }
}

void AudioHost::pushMk2 (int controller, int value) noexcept
{
    host::Event e;
    e.kind = host::Event::Kind::control;
    e.controller = controller;
    e.value = value;
    e.timeMs = host::nowMs();
    directQueue.push (e);
}

void AudioHost::pushKeyboard (int controller, int value) noexcept
{
    host::Event e;
    e.kind = host::Event::Kind::control;
    e.controller = controller;
    e.value = value;
    e.timeMs = host::nowMs();
    keyQueue.push (e);
}

//==============================================================================
void AudioHost::audioDeviceAboutToStart (juce::AudioIODevice* device)
{
    sampleRate = device->getCurrentSampleRate();
    engine.prepare (sampleRate);
    scratchL.assign ((std::size_t) device->getCurrentBufferSizeSamples() * 4, 0.0f);
    scratchR = scratchL;
    cell.publish (engine);
}

void AudioHost::audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                                  float* const* outputs, int numOutputs,
                                                  int numSamples,
                                                  const juce::AudioIODeviceCallbackContext&)
{
    const double blockMs = host::nowMs();
    if (toEngine.pending.load()) // projet lu par l'hote
    {
        engine.loadProject (toEngine.data, toEngine.request.number);
        toEngine.pending.store (false);
    }
    host::drain (clockQueue, engine, blockMs, sampleRate);
    host::drain (mk2Queue, engine, blockMs, sampleRate);
    host::drain (directQueue, engine, blockMs, sampleRate);
    host::drain (keyQueue, engine, blockMs, sampleRate);
    if (const auto request = engine.takeProjectRequest();
        request.kind != ProjectRequest::Kind::none && ! fromEngine.pending.load())
    {
        fromEngine.request = request;
        if (request.kind == ProjectRequest::Kind::save)
            fromEngine.data = engine.project();
        fromEngine.pending.store (true);
    }

    const auto n = (std::size_t) numSamples;
    if (numOutputs < 1 || n > scratchL.size())
    {
        for (int ch = 0; ch < numOutputs; ++ch)
            juce::FloatVectorOperations::clear (outputs[ch], numSamples);
        return;
    }

    // Entree : les deux premiers canaux actifs (le main L / R choisi dans les
    // reglages audio) ; un seul canal est double, aucun donne du silence.
    const float* inL = numInputs > 0 ? inputs[0] : nullptr;
    const float* inR = numInputs > 1 ? inputs[1] : inL;
    if (inL == nullptr)
    {
        juce::FloatVectorOperations::clear (scratchL.data(), numSamples);
        inL = inR = scratchL.data();
    }

    float* outL = outputs[0];
    float* outR = numOutputs > 1 ? outputs[1] : scratchR.data();
    engine.process (inL, inR, outL, outR, numSamples);
    for (int ch = 2; ch < numOutputs; ++ch)
        juce::FloatVectorOperations::clear (outputs[ch], numSamples);

    cell.publish (engine);
}

} // namespace misstrack
