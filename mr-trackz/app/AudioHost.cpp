#include "app/AudioHost.h"

#include "app/ProjectStore.h"

#include "engine/Messages.h"

namespace mrtrackz
{

namespace
{
    constexpr char dt2Hint[] = "Digitakt"; // sous-chaine du nom des ports MIDI et audio de la DT2
    constexpr int scanMs = 1000;
}

//==============================================================================
void AudioHost::Queue::push (const Event& e) noexcept
{
    const auto scope = fifo.write (1);
    if (scope.blockSize1 > 0)
        items[(std::size_t) scope.startIndex1] = e;
}

bool AudioHost::Queue::pop (Event& e) noexcept
{
    const auto scope = fifo.read (1);
    if (scope.blockSize1 == 0)
        return false;
    e = items[(std::size_t) scope.startIndex1];
    return true;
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
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("mr-trackz")
        .getChildFile ("audio.xml");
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
    Event e;
    e.timeMs = juce::Time::getMillisecondCounterHiRes();

    if (source == clockIn.get())
    {
        if (message.isMidiClock())         e.kind = Event::Kind::tick;
        else if (message.isMidiStart())    e.kind = Event::Kind::start;
        else if (message.isMidiStop())     e.kind = Event::Kind::stop;
        else if (message.isMidiContinue()) e.kind = Event::Kind::resume;
        else if (message.isProgramChange()) // pattern en cours : banque * 16 + rang, comme dans mk-brain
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
    Event e;
    e.kind = Event::Kind::control;
    e.controller = controller;
    e.value = value;
    e.timeMs = juce::Time::getMillisecondCounterHiRes();
    directQueue.push (e);
}

//==============================================================================
void AudioHost::audioDeviceAboutToStart (juce::AudioIODevice* device)
{
    sampleRate = device->getCurrentSampleRate();
    engine.prepare (sampleRate);
    scratchL.assign ((std::size_t) device->getCurrentBufferSizeSamples() * 4, 0.0f);
    scratchR = scratchL;
    publish();
}

void AudioHost::drain (Queue& queue, double nowMs) noexcept
{
    Event e;
    while (queue.pop (e))
    {
        switch (e.kind)
        {
            // le tic est replace a son instant d'arrivee, avant le debut de ce bloc
            case Event::Kind::tick:    engine.clockTick ((double) engine.now() + (e.timeMs - nowMs) * sampleRate * 0.001); break;
            case Event::Kind::start:   engine.clockStart(); break;
            case Event::Kind::stop:    engine.clockStop(); break;
            case Event::Kind::resume:  engine.clockContinue(); break;
            case Event::Kind::control: engine.control (e.controller, e.value); break;
            case Event::Kind::program: engine.programChange (e.value); break;
        }
    }
}

void AudioHost::audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                                  float* const* outputs, int numOutputs,
                                                  int numSamples,
                                                  const juce::AudioIODeviceCallbackContext&)
{
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    if (toEngine.pending.load()) // projet lu par l'hote
    {
        engine.loadProject (toEngine.data, toEngine.request.number);
        toEngine.pending.store (false);
    }
    drain (clockQueue, nowMs);
    drain (mk2Queue, nowMs);
    drain (directQueue, nowMs);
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

    publish();
}

void AudioHost::publish() noexcept
{
    const auto s = engine.status();
    bpm.store (s.bpm);
    clockRunning.store (s.clockRunning);
    countedFromStart.store (s.countedFromStart);
    lengthBars.store (s.lengthBars);
    loop.store (s.loop);
    loopBars.store (s.loopBars);
    recapturePending.store (s.recapturePending);
    fader.store (s.fader);
    loopBpm.store (s.loopBpm);
    loopPhase.store (s.loopPhase);
    barsSinceFade.store (s.barsSinceFade);
    program.store (s.program);
    for (std::size_t i = 0; i < params.size(); ++i)
        params[i].store (s.params[i]);
    heldSide.store (s.heldSide);
    sceneMask.store (s.sceneMask);
    for (std::size_t side = 0; side < 2; ++side)
    {
        scene[side].store (s.scene[side]);
        lockMask[side].store (s.lockMask[side]);
        for (std::size_t i = 0; i < locks[side].size(); ++i)
            locks[side][i].store (s.locks[side][i]);
    }
    menuPage.store ((int) s.menu.page);
    menuCursor.store (s.menu.cursor);
    menuProject.store (s.menu.project);
    menuEditing.store (s.menu.editing);
    menuConfirming.store (s.menu.confirming);
    for (std::size_t i = 0; i < menuValues.size(); ++i)
        menuValues[i].store (s.menu.values[i]);
    if (s.overviewGeneration != overviewGeneration.load())
    {
        const auto& source = engine.overview();
        for (std::size_t i = 0; i < source.size(); ++i)
            peaks[i].store (source[i]);
        overviewGeneration.store (s.overviewGeneration);
    }
}

void AudioHost::overview (Overview& out) const noexcept
{
    for (std::size_t i = 0; i < out.size(); ++i)
        out[i] = peaks[i].load();
}

Status AudioHost::status() const noexcept
{
    Status s;
    s.bpm = bpm.load();
    s.clockRunning = clockRunning.load();
    s.countedFromStart = countedFromStart.load();
    s.lengthBars = lengthBars.load();
    s.loop = loop.load();
    s.loopBars = loopBars.load();
    s.recapturePending = recapturePending.load();
    s.fader = fader.load();
    s.loopBpm = loopBpm.load();
    s.loopPhase = loopPhase.load();
    s.overviewGeneration = overviewGeneration.load();
    s.barsSinceFade = barsSinceFade.load();
    s.program = program.load();
    for (std::size_t i = 0; i < params.size(); ++i)
        s.params[i] = params[i].load();
    s.heldSide = heldSide.load();
    s.sceneMask = sceneMask.load();
    for (std::size_t side = 0; side < 2; ++side)
    {
        s.scene[side] = scene[side].load();
        s.lockMask[side] = lockMask[side].load();
        for (std::size_t i = 0; i < locks[side].size(); ++i)
            s.locks[side][i] = locks[side][i].load();
    }
    s.menu.page = (menu::Page) menuPage.load();
    s.menu.cursor = menuCursor.load();
    s.menu.project = menuProject.load();
    s.menu.editing = menuEditing.load();
    s.menu.confirming = menuConfirming.load();
    for (std::size_t i = 0; i < menuValues.size(); ++i)
        s.menu.values[i] = menuValues[i].load();
    return s;
}

} // namespace mrtrackz
