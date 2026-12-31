#include "app/SynthHost.h"

#include "engine/TableBank.h"

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace misstables
{

SynthHost::SynthHost()
    : synth (std::make_unique<Synth> (factor))
{
    synth->setOutputCeiling (true); // plafond de sortie en crete vraie (slice 31.C) ; le rendu hors ligne s'en passe
    restoreAudio();
    devices.addAudioCallback (this);
    devices.addMidiInputDeviceCallback ({}, this); // toutes les entrees cochees dans « Audio / MIDI... »
    devices.addChangeListener (this);
    keys.addListener (this);

    // Port virtuel : mr-brain, un sequenceur ou un clavier logiciel y envoient leurs notes.
    virtualIn = juce::MidiInput::createNewDevice (virtualPortName, this);
    if (virtualIn != nullptr)
        virtualIn->start();
    // Port de sortie du meme nom : les ecrans de la fenetre, pour la MK2 de mr-brain (slice 21.D).
    virtualOut = juce::MidiOutput::createNewDevice (virtualPortName);
    reader = std::thread ([this] { readLoop(); }); // lecture des patchs demandes par leur nom (slice 28.B)
    relayer = std::thread ([this] { relayLoop(); });
}

void SynthHost::sendOut (const juce::MidiMessage& message)
{
    // Un seul envoi a la fois : le fil du relais (notes et CC des sequences) et le fil
    // des messages (ecrans, etats) partagent le port, et `sendMessageNow` de JUCE
    // n'est pas protege. Deux envois croises ont fait tomber MIDIServer et l'app
    // (essai du 2026-12-31).
    const std::lock_guard<std::mutex> lock (outLock);
    if (virtualOut != nullptr)
        virtualOut->sendMessageNow (message);
}

void SynthHost::relayLoop()
{
    using Kind = host::Player::Relay::Kind;
    std::vector<host::Player::Relay> waiting;
    waiting.reserve (256);
    while (! relayQuit.load())
    {
        for (host::Player::Relay next; waiting.size() < 256 && player.popRelay (next);)
            waiting.push_back (next);
        const double now = host::nowMs(); // l'horloge des evenements du rendu
        std::size_t kept = 0;
        for (const auto& relay : waiting) // dans l'ordre de la file : un verrou part avant sa note
        {
            if (kept > 0 || relay.dueMs > now)
            {
                waiting[kept++] = relay;
                continue;
            }
            if (virtualOut == nullptr)
                continue;
            const int channel = relay.track + 1;
            if (relay.kind == Kind::noteOn)
                sendOut (juce::MidiMessage::noteOn (channel, relay.data1, (juce::uint8) relay.data2));
            else if (relay.kind == Kind::noteOff)
                sendOut (juce::MidiMessage::noteOff (channel, relay.data1));
            else if (relay.kind == Kind::cc)
                sendOut (juce::MidiMessage::controllerEvent (channel, relay.data1, relay.data2));
            else
            {
                const std::uint8_t body[] = { host::remote::sysexId, host::remote::sysexSeqFreeCc, relay.track, relay.data1 };
                sendOut (juce::MidiMessage::createSysExMessage (body, (int) sizeof body));
            }
        }
        waiting.resize (kept);
        std::this_thread::sleep_for (std::chrono::milliseconds (1));
    }
}

void SynthHost::sendScreenChunk (const std::uint8_t* data, int size)
{
    if (virtualOut != nullptr)
        sendOut (juce::MidiMessage::createSysExMessage (data, size));
}

SynthHost::~SynthHost()
{
    if (virtualIn != nullptr)
        virtualIn->stop();
    {
        const std::lock_guard<std::mutex> lock (remoteLock);
        remoteQuit = true;
    }
    remoteWake.notify_one();
    if (reader.joinable())
        reader.join();
    relayQuit.store (true);
    if (relayer.joinable())
        relayer.join();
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
    if (auto xml = devices.createStateXml())
    {
        settingsFolder().createDirectory();
        xml->writeTo (settingsFolder().getChildFile ("audio.xml"));
    }
}

void SynthHost::setFocus (int part)
{
    part = (int) index (part);
    if (part == focus)
        return;
    keys.allNotesOff (0); // les relachements partent encore a la partie quittee
    testNote (false);
    focus = part;
    liveFocus.store (part);
}

void SynthHost::clearSecond()
{
    setFocus (0);
    if (! secondOn)
        return;
    {
        const juce::SpinLock::ScopedLockType lock (swapLock);
        synth->clearPart (1);
    }
    secondOn = false;
    parts[1] = PartState {};
    {
        // Partie 2 eteinte : le bus a ete rechoisi sans elle (slice 28.A).
        const juce::SpinLock::ScopedLockType lock (swapLock);
        showBus();
    }
    state.parts[1].patch.clear();
}

void SynthHost::setChannel (int part, int channel)
{
    auto& kept = state.parts[index (part)].channel;
    kept = host::validChannel (channel, kept);
    host::Event event { host::Event::Kind::channel, kept, 0.0f, host::nowMs() };
    event.part = (int) index (part);
    push (event);
}

juce::String SynthHost::restore (const host::Session& saved, const juce::File& firstPatch)
{
    for (int part = 0; part < numParts; ++part)
    {
        const auto& from = saved.parts[index (part)];
        setChannel (part, from.channel);
        state.parts[index (part)].level = from.level;
        state.parts[index (part)].pan = from.pan;
    }
    state.gainDb = saved.gainDb;
    outputGain.store (host::gainFactor (state.gainDb));
    {
        const juce::SpinLock::ScopedLockType lock (swapLock);
        for (int part = 0; part < numParts; ++part)
        {
            synth->setLevel (part, state.parts[index (part)].level);
            synth->setPan (part, state.parts[index (part)].pan);
        }
    }
    juce::String error;
    for (int part = 0; part < numParts; ++part)
    {
        // Le chemin garde reste garde meme si son fichier manque aujourd'hui (disque
        // absent, patch deplace) : un lancement rate n'efface pas la session.
        const auto& path = saved.parts[index (part)].patch;
        state.parts[index (part)].patch = path;
        const auto kept = path.empty() ? juce::File() : juce::File (juce::String::fromUTF8 (path.c_str()));
        // Chemin de la ligne de commande pour la partie 1 : s'il est refuse (fichier
        // introuvable, patch mal forme), l'erreur s'affiche et le patch garde est repris.
        if (part == 0 && firstPatch != juce::File())
        {
            error = loadPatch (part, firstPatch);
            if (error.isEmpty())
                continue;
        }
        if (kept.existsAsFile())
            if (const auto refused = loadPatch (part, kept); refused.isNotEmpty() && error.isEmpty())
                error = refused;
    }
    return error;
}

juce::String SynthHost::loadPatch (int part, const juce::File& fileToLoad)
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
    adopt (part, std::move (read), fileToLoad, true);
    return {};
}

void SynthHost::adopt (int part, Patch read, const juce::File& fileToLoad, bool engine)
{
    auto& target = parts[index (part)];
    target.fileBus = read.bus;
    target.ownBus = read.bus;
    target.patch = std::move (read);
    target.file = fileToLoad;
    target.dirty = false;
    target.busDirty = false;
    {
        const juce::SpinLock::ScopedLockType lock (swapLock);
        if (engine)
        {
            synth->loadPatch ((int) index (part), target.patch);
            player.forgetLocks ((int) index (part)); // verrous de pas en cours (33.D) : valeurs de l'ancien patch
        }
        // Le moteur rechoisit le bus entre les deux patchs (slice 28.A) ; les
        // copies montrent ce qui sonne.
        showBus();
    }
    target.saved = target.patch;
    if (index (part) == 1)
        secondOn = true;
    state.parts[index (part)].patch = fileToLoad.getFullPathName().toStdString();
    if (index (part) == 0)
    {
        // Racine des noms de patch (slice 28.B) : le dossier « patches » au-dessus du
        // patch de la partie 1 ; a defaut, le dossier au-dessus de sa famille.
        auto root = fileToLoad.getParentDirectory();
        while (root.getFileName() != "patches" && ! root.isRoot())
            root = root.getParentDirectory();
        const std::lock_guard<std::mutex> lock (remoteLock);
        patchRoot = root.getFileName() == "patches" ? root : fileToLoad.getParentDirectory().getParentDirectory();
    }
}

//==============================================================================
// Slice 28.B : patch demande par son nom.
void SynthHost::requestPatch (const host::remote::PatchRequest& request)
{
    const std::lock_guard<std::mutex> lock (remoteLock);
    auto& want = wanted[index (request.part)];
    if (request.kind == host::remote::PatchRequest::Kind::apply)
    {
        if (want.ready)
            applyReady (request.part);
        else if (want.reading)
            want.apply = true; // lecture pas finie : applique des qu'elle l'est
        return;
    }
    ++want.serial; // la demande d'avant est abandonnee
    want.name = request.name;
    want.ready.reset();
    want.apply = false;
    want.reading = true;
    toRead.push_back ({ (int) index (request.part), want.serial, request.name });
    remoteWake.notify_one();
}

void SynthHost::applyReady (int part)
{
    auto& want = wanted[index (part)];
    {
        const juce::SpinLock::ScopedLockType lock (swapLock);
        synth->loadPatch ((int) index (part), *want.ready);
        player.forgetLocks ((int) index (part));
    }
    adopted.push_back ({ (int) index (part), std::move (want.ready), want.file, {} });
    want.ready.reset();
    want.apply = false;
}

void SynthHost::readLoop()
{
    std::unique_lock<std::mutex> lock (remoteLock);
    for (;;)
    {
        remoteWake.wait (lock, [this] { return remoteQuit || ! toRead.empty() || ! seqJobs.empty(); });
        if (remoteQuit)
            return;
        // Fichier des sequences (slice 33.F) : lu ou ecrit hors du verrou.
        if (! seqJobs.empty())
        {
            SeqJob job = std::move (seqJobs.front());
            seqJobs.pop_front();
            lock.unlock();
            if (job.write)
            {
                const bool written = host::seq::saveBank (job.file, job.bank);
                lock.lock();
                if (! written)
                {
                    seqStore.failed();
                    adopted.push_back ({ 0, std::nullopt, {}, "sequences: cannot write " + juce::String (job.file.filename().string()) });
                }
                continue;
            }
            host::seq::Bank bank;
            std::string error = host::seq::loadBank (job.file, bank);
            auto inPlace = std::make_unique<host::seq::Set>(); // 324 Kio : pas sur la pile du fil
            lock.lock();
            seqReading.clear();
            std::uint32_t edits = 0;
            {
                const juce::SpinLock::ScopedLockType swap (swapLock);
                *inPlace = player.sequencer().set();
                edits = player.sequencer().edits();
            }
            if (! error.empty())
                adopted.push_back ({ 0, std::nullopt, {}, "sequences: " + juce::String (error) });
            if (const auto* next = seqStore.opened (job.file, std::move (bank), std::move (error), *inPlace, edits))
            {
                const juce::SpinLock::ScopedLockType swap (swapLock);
                player.setSequences (*next);
            }
            continue;
        }
        if (toRead.empty())
            continue;
        const ReadJob job = toRead.front();
        toRead.pop_front();
        const int part = job.part;
        const int serial = job.serial;
        const auto file = patchRoot.getChildFile (juce::String (job.name) + ".json");
        const bool rooted = patchRoot != juce::File();
        lock.unlock();
        std::optional<Patch> read;
        juce::String error;
        if (! rooted)
            error = "patch by name: no patches folder (load a patch in part 1 first)";
        else
            try
            {
                read = loadPatchFile (file.getFullPathName().toStdString());
            }
            catch (const PatchError& e)
            {
                error = e.what();
            }
        lock.lock();
        auto& want = wanted[index (part)];
        if (serial != want.serial)
            continue; // une demande plus recente l'a remplacee
        want.reading = false;
        if (! read)
        {
            want.apply = false;
            adopted.push_back ({ part, std::nullopt, file, error });
            continue;
        }
        want.ready = std::move (read);
        want.file = file;
        if (want.apply)
            applyReady (part);
    }
}

void SynthHost::sendPatchNames (int ticksPerSecond)
{
    if (virtualOut == nullptr)
        return;
    std::filesystem::path root;
    {
        const std::lock_guard<std::mutex> lock (remoteLock);
        root = patchRoot.getFullPathName().toStdString();
    }
    const bool all = ++nameTicks >= ticksPerSecond; // redite : mr-brain a pu etre relance
    if (all)
        nameTicks = 0;
    for (int part = 0; part < numParts; ++part)
    {
        const auto& each = parts[index (part)];
        const bool on = partOn (part);
        const auto name = on && each.file != juce::File()
                              ? host::remote::patchNameOf (root, each.file.getFullPathName().toStdString())
                              : std::string {};
        const int now = ! on ? host::remote::stateOff : each.dirty ? host::remote::stateEdited : host::remote::stateSaved;
        auto body = host::remote::patchNameSysex (part, now, name);
        if (! all && body == namesSent[index (part)])
            continue;
        sendOut (juce::MidiMessage::createSysExMessage (body.data(), (int) body.size()));
        namesSent[index (part)] = std::move (body);
    }
}

// Slice 33.F : fichier, pattern, enregistrement des sequences. Fil du port MIDI.
void SynthHost::requestSeq (const host::remote::SeqFileRequest& request)
{
    using Kind = host::remote::SeqFileRequest::Kind;
    const std::lock_guard<std::mutex> lock (remoteLock);
    if (request.kind == Kind::file)
    {
        const std::filesystem::path file (request.path);
        if (seqStore.wants (file) && file != seqReading)
        {
            seqReading = file;
            seqJobs.push_back ({ false, file, {} });
            remoteWake.notify_one();
        }
        return;
    }
    auto inPlace = std::make_unique<host::seq::Set>(); // 324 Kio : pas sur la pile du fil
    std::uint32_t edits = 0;
    {
        const juce::SpinLock::ScopedLockType swap (swapLock);
        *inPlace = player.sequencer().set();
        edits = player.sequencer().edits();
    }
    if (request.kind == Kind::pattern)
    {
        if (const auto* next = seqStore.arrive (request.program, *inPlace, edits))
        {
            const juce::SpinLock::ScopedLockType swap (swapLock);
            player.setSequences (*next);
        }
        return;
    }
    const bool done = request.kind == Kind::store ? seqStore.store (*inPlace, edits) : seqStore.erase (*inPlace, edits);
    if (! done)
    {
        adopted.push_back ({ 0, std::nullopt, {}, "sequences: no project file, or no pattern yet" });
        return;
    }
    seqJobs.push_back ({ true, seqStore.file(), seqStore.bank() });
    remoteWake.notify_one();
}

void SynthHost::sendSeqState (int ticksPerSecond)
{
    if (virtualOut == nullptr)
        return;
    const bool all = ++seqStateTicks >= ticksPerSecond; // redite : mr-brain a pu etre relance
    if (all)
        seqStateTicks = 0;
    std::vector<std::uint8_t> body;
    {
        const std::lock_guard<std::mutex> lock (remoteLock);
        body = host::remote::seqStateSysex ((int) seqStore.state (seqEdits.load()), seqStore.program());
    }
    if (! all && body == seqStateSent)
        return;
    sendOut (juce::MidiMessage::createSysExMessage (body.data(), (int) body.size()));
    seqStateSent = std::move (body);
}

void SynthHost::sendSeqPage (int ticksPerSecond)
{
    if (virtualOut == nullptr)
        return;
    const bool all = ++seqTicks >= ticksPerSecond; // redite : mr-brain a pu etre relance
    if (all)
        seqTicks = 0;
    auto body = host::remote::seqPageSysex (seqCell.read());
    if (body.empty() || (! all && body == seqSent))
        return;
    sendOut (juce::MidiMessage::createSysExMessage (body.data(), (int) body.size()));
    seqSent = std::move (body);
}

bool SynthHost::adoptRemote (juce::String& error)
{
    std::vector<Adopted> taken;
    {
        const std::lock_guard<std::mutex> lock (remoteLock);
        taken.swap (adopted);
    }
    for (auto& each : taken)
    {
        if (each.patch)
            adopt (each.part, std::move (*each.patch), each.file, false);
        else
            error = each.error;
    }
    return ! taken.empty();
}

std::filesystem::path SynthHost::tableFolder() const
{
    const auto& file = parts[index (focus)].file;
    if (file == juce::File())
        return {};
    if (file != folderFor) // appele a chaque passage du minuteur : le disque n'est relu que si le patch change
    {
        folderFor = file;
        folderFound = tableFolderOf (file.getFullPathName().toStdString());
    }
    return folderFound;
}

void SynthHost::collectTables()
{
    auto& bank = tableBank();
    for (int i = factoryTableCount(); i < bank.count(); ++i)
    {
        if (! bank.owned (i))
            continue;
        bool cited = false;
        for (const auto& each : parts)
            for (int o = 0; o < numOps; ++o)
                cited = cited || (int) each.patch.params[(std::size_t) param::ofOp (o, op::table)] == i
                              || (int) each.saved.params[(std::size_t) param::ofOp (o, op::table)] == i; // l'etat sauve y revient (slice 14.D)
        if (cited)
            continue;
        // Le moteur ne rend pas sous ce verrou ; la memoire est rendue apres.
        std::unique_ptr<const Wavetable> gone;
        {
            const juce::SpinLock::ScopedLockType lock (swapLock);
            if (synth->usesTable (i))
                continue;
            synth->forgetTable (&bank.at (i));
            gone = bank.release (i);
        }
    }
}

void SynthHost::pushFocused (host::Event::Kind kind, int note, float value) noexcept
{
    host::Event event { kind, note, value, host::nowMs() };
    event.part = focus;
    push (event);
}

void SynthHost::lockHeldSteps (int id, float value) noexcept
{
    host::Event event;
    event.kind = host::Event::Kind::seqLock;
    event.part = -1; // les pads tenus des parties
    event.note = id;
    event.velocity = value;
    push (event);
}

void SynthHost::turnTrig (int field, int notches) noexcept
{
    host::Event event;
    event.kind = host::Event::Kind::seqTrig;
    event.note = field;
    event.velocity = (float) notches;
    event.timeMs = host::nowMs();
    push (event);
}

void SynthHost::setParam (int id, float value)
{
    if (id < 0 || id >= icon::editCount || ! partOn (focus))
        return;
    auto& target = parts[index (focus)];
    const bool wasDirty = target.dirty;
    target.dirty = true;
    if (icon::isRouteSource (id) || icon::isRouteDest (id))
    {
        // Source ou destination d'une route (slice 8.H) : hors de la table des
        // parametres. La copie et le moteur appliquent la meme regle (setRoute).
        const bool source = icon::isRouteSource (id);
        const int route = id - (source ? icon::routeSourceFirst : icon::routeDestFirst);
        const Route now = target.patch.routes[(std::size_t) route];
        const int nextSource = source ? (int) value : now.source;
        const int nextDest = source ? now.dest : (int) value;
        setRoute (target.patch, route, nextSource, nextDest);
        host::Event event { host::Event::Kind::route, route, (float) nextSource, host::nowMs() };
        event.part = focus;
        event.extra = nextDest;
        push (event);
        return;
    }
    if (icon::isMatrix (id) || icon::isMatrixType (id))
    {
        // Case, sortie ou type de la matrice (slice 8.G) : dans l'emplacement
        // le plus proche de la position. Le moteur recoit l'emplacement avec
        // l'evenement, pour ne pas le recalculer sur une position en retard.
        const int slot = target.patch.matrices.nearest (target.patch.params[(std::size_t) param::matrixPosition]);
        const int sub = icon::isMatrixType (id) ? mtx::typeFirst + (id - icon::matrixTypeFirst) : id - icon::matrixFirst;
        setMatrix (target.patch, slot, sub, value);
        host::Event event { host::Event::Kind::matrix, sub, value, host::nowMs() };
        event.part = focus;
        event.extra = slot;
        push (event);
        return;
    }
    if (icon::isStep (id))
    {
        // Pas d'un LFO (slice 11.B) : hors de la table des parametres.
        setStep (target.patch, id - icon::stepFirst, value);
        pushFocused (host::Event::Kind::step, id - icon::stepFirst, value);
        return;
    }
    if (icon::isLevel (id))
    {
        // Niveau du patch (slice 22.B) : hors de la table des parametres.
        target.patch.levelDb = value;
        pushFocused (host::Event::Kind::level, 0, value);
        return;
    }
    if (icon::isBus (id))
    {
        // Le bus est commun : les deux copies suivent. La retouche va au patch
        // qui fait foi ; sans porteur, a celui de la partie visee, qui le
        // devient (slice 28.A). Le moteur applique la meme regle (setBus).
        for (auto& each : parts)
        {
            if (! each.patch.bus)
                each.patch.bus = defaultBus();
            (*each.patch.bus)[(std::size_t) (id - icon::busFirst)] = value;
        }
        const int owner = busOwner();
        auto& carrier = owner < 0 ? target : parts[(std::size_t) owner];
        if (&carrier != &target)
        {
            target.dirty = wasDirty;
            carrier.dirty = true;
        }
        carrier.ownBus = target.patch.bus;
        carrier.busDirty = true;
        pushFocused (host::Event::Kind::bus, id - icon::busFirst, value);
        return;
    }
    target.patch.params[(std::size_t) id] = value;
    pushFocused (host::Event::Kind::param, id, value);
}

int SynthHost::busOwner() const
{
    return misstables::busOwner (parts[0].ownBus, secondOn ? parts[1].ownBus : std::optional<BusParams> {});
}

void SynthHost::showBus()
{
    BusParams now {};
    for (std::size_t b = 0; b < now.size(); ++b)
        now[b] = synth->bus ((int) b);
    for (auto& each : parts)
        each.patch.bus = now;
}

namespace
{
    // Rang d'une case de page vers la cible d'une entree de la table de CC ; -1 : hors table.
    int ccTargetOfCase (int id)
    {
        if (id >= 0 && id < param::count)
            return id;
        if (icon::isBus (id))
            return ccmap::busFirst + (id - icon::busFirst);
        return icon::isLevel (id) ? ccmap::level : -1;
    }

    // CC fixe d'un reglage (macro, niveau d'une case d'effet) ; -1 : aucun.
    int fixedCcOf (int id)
    {
        if (id >= param::macroFirst && id < param::macroFirst + numMacros)
            return ccmap::firstMacro + (id - param::macroFirst);
        for (int c = 0; c < efx::cases; ++c)
            if (id == param::ofFx (c, efx::value))
                return ccmap::firstCase + c;
        return -1;
    }
}

int SynthHost::assignCc (int id)
{
    if (! partOn (focus))
        return -1;
    if (const int fixed = fixedCcOf (id); fixed >= 0)
        return fixed;
    auto& target = parts[index (focus)];
    const CcTable before = ccTableOf (target.patch);
    const bool own = target.patch.cc.has_value();
    const int number = misstables::assignCc (target.patch, ccTargetOfCase (id));
    if (number < 0 || ! target.patch.cc || (own && *target.patch.cc == before))
        return number; // table pleine, hors table, ou deja assigne (la table par defaut reste celle par defaut)
    target.dirty = true;
    for (int i = 0; i < ccmap::entries; ++i)
    {
        const auto& entry = (*target.patch.cc)[(std::size_t) i];
        if (own && entry == before[(std::size_t) i])
            continue;
        host::Event event { host::Event::Kind::ccEntry, i, (float) entry.number, host::nowMs() };
        event.part = focus;
        event.extra = entry.target;
        push (event);
    }
    return number;
}

int SynthHost::releaseCc (int id)
{
    if (! partOn (focus) || fixedCcOf (id) >= 0)
        return -1;
    auto& target = parts[index (focus)];
    const CcTable before = ccTableOf (target.patch);
    const int number = misstables::releaseCc (target.patch, ccTargetOfCase (id));
    if (number < 0)
        return -1;
    target.dirty = true;
    for (int i = 0; i < ccmap::entries; ++i)
    {
        const auto& entry = (*target.patch.cc)[(std::size_t) i];
        if (entry == before[(std::size_t) i])
            continue;
        host::Event event { host::Event::Kind::ccEntry, i, (float) entry.number, host::nowMs() };
        event.part = focus;
        event.extra = entry.target;
        push (event);
    }
    return number;
}

void SynthHost::watch (const std::array<int, Live::cases>& ids)
{
    watched = ids;
    for (std::size_t k = 0; k < ids.size(); ++k)
        push ({ host::Event::Kind::watch, (int) k, (float) ids[k], host::nowMs() });
}

juce::String SynthHost::savePatch (const juce::File& target)
{
    if (! partOn (focus))
        return "part 2 is off: nothing to save";
    auto& part = parts[index (focus)];
    // Le texte de depart : le fichier du patch, relu a l'instant ; sans fichier, un objet vide.
    const bool hasFile = part.file.existsAsFile();
    const auto text = hasFile ? part.file.loadFileAsString().toStdString() : std::string ("{}");
    Patch toWrite = part.patch;
    toWrite.bus = part.ownBus; // le bus de ce patch, pas celui qui sonne s'il vient de l'autre partie
    if (! hasFile)
        toWrite.name = target.getFileNameWithoutExtension().toStdString();
    const auto tables = std::filesystem::absolute ((hasFile ? part.file : target).getFullPathName().toStdString())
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
    part.patch.name = toWrite.name;
    part.file = target;
    part.dirty = false;
    part.fileBus = part.ownBus;
    part.busDirty = false;
    part.saved = part.patch;
    state.parts[index (focus)].patch = target.getFullPathName().toStdString();
    return {};
}

void SynthHost::testNote (bool down)
{
    if (down == (heldTestNote >= 0))
        return;
    if (down)
    {
        heldTestNote = lastNote.load();
        pushFocused (host::Event::Kind::noteOn, heldTestNote, 0.8f);
    }
    else
    {
        pushFocused (host::Event::Kind::noteOff, heldTestNote, 0.0f);
        heldTestNote = -1;
    }
}

void SynthHost::setOversampling (int factorToUse)
{
    auto fresh = std::make_unique<Synth> (factorToUse);
    fresh->setOutputCeiling (true);
    for (int part = 0; part < (secondOn ? 2 : 1); ++part)
    {
        Patch own = parts[index (part)].patch; // la copie montre le bus qui sonne : le moteur recoit celui du patch
        own.bus = parts[index (part)].ownBus;
        fresh->loadPatch (part, own);
    }
    for (int part = 0; part < numParts; ++part)
    {
        fresh->setLevel (part, state.parts[index (part)].level);
        fresh->setPan (part, state.parts[index (part)].pan);
    }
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
    // Patch demande par son nom (slice 28.B) : lu sur un fil a part, echange ici.
    if (host::remote::PatchRequest request; message.isSysEx() && host::remote::patchFromSysex (data, size, request))
    {
        requestPatch (request);
        return;
    }
    // Fichier, pattern ou enregistrement des sequences (slice 33.F).
    if (host::remote::SeqFileRequest request; message.isSysEx() && host::remote::seqFileFromSysex (data, size, request))
    {
        requestSeq (request);
        return;
    }
    // Metronome (slice 36) : TEMPO verrouille sur la MK2, mr-brain tient l'horloge.
    if (bool on = false; message.isSysEx() && host::remote::metronomeFromSysex (data, size, on))
    {
        host::Event event;
        event.kind = host::Event::Kind::metronome;
        event.note = on ? 1 : 0;
        event.timeMs = host::nowMs();
        push (event);
        return;
    }
    // Pad de pas ou page du sequenceur (slice 33.B) : joue par le fil audio, a sa place dans la file.
    if (host::remote::SeqRequest step; message.isSysEx() && host::remote::seqFromSysex (data, size, step))
    {
        using Kind = host::remote::SeqRequest::Kind;
        host::Event event;
        switch (step.kind)
        {
            case Kind::press:     event.kind = host::Event::Kind::seqPress; break;
            case Kind::pressure:  event.kind = host::Event::Kind::seqPressure; break;
            case Kind::release:   event.kind = host::Event::Kind::seqRelease; break;
            case Kind::view:      event.kind = host::Event::Kind::seqView; break;
            case Kind::length:    event.kind = host::Event::Kind::seqLength; break;
            case Kind::copyStep:  event.kind = host::Event::Kind::seqCopyStep; break;
            case Kind::copyPage:  event.kind = host::Event::Kind::seqCopyPage; break;
            case Kind::copyTrack: event.kind = host::Event::Kind::seqCopyTrack; break;
            case Kind::clear:     event.kind = host::Event::Kind::seqClear; break;
            case Kind::write:     event.kind = host::Event::Kind::seqWrite; break;
            case Kind::lockCc:    event.kind = host::Event::Kind::seqLock; break;
            case Kind::fill:      event.kind = host::Event::Kind::seqFill; break;
            case Kind::mute:      event.kind = host::Event::Kind::seqMute; break;
            case Kind::speed:     event.kind = host::Event::Kind::seqSpeed; break;
            case Kind::steps:     event.kind = host::Event::Kind::seqSteps; break;
            case Kind::note:      event.kind = host::Event::Kind::seqNote; break;
            case Kind::recOn:     event.kind = host::Event::Kind::seqRecOn; break;
            case Kind::recOff:    event.kind = host::Event::Kind::seqRecOff; break;
            case Kind::shift:     event.kind = host::Event::Kind::seqShift; break;
            case Kind::recPressure: event.kind = host::Event::Kind::seqRecPressure; break;
            case Kind::swing:     event.kind = host::Event::Kind::seqSwing; break;
        }
        event.part = step.track;
        event.note = step.step;
        event.velocity = (float) step.value;
        event.extra = step.note;
        event.extra2 = step.extra;
        event.timeMs = host::nowMs();
        push (event);
        return;
    }
    // Commande de la MK2 (slice 21.A) : pour la fenetre, pas pour le moteur.
    if (host::remote::Command command; size == 3 && host::remote::fromMidi (data[0], data[1], data[2], command))
    {
        const juce::SpinLock::ScopedLockType lock (pushLock);
        commands.push (command); // pleine : la commande est perdue
        return;
    }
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
    pushFocused (host::Event::Kind::noteOn, note, velocity);
}

void SynthHost::handleNoteOff (juce::MidiKeyboardState*, int, int note, float)
{
    pushFocused (host::Event::Kind::noteOff, note, 0.0f);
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
        for (int part = 0; part < numParts; ++part)
            voices[index (part)].store (synth->activeVoices (part));
        Live now;
        synth->live (now, liveFocus.load());
        liveCell.publish (now);
        icon::PerfValues heard {};
        for (int part = 0; part < numParts; ++part)
            for (int m = 0; m < numMacros; ++m)
                heard[index (part)][(size_t) m] = synth->param (part, param::ofMacro (m));
        macroCell.publish (heard);
        ScopeFrame trace;
        synth->scope (trace, liveFocus.load());
        scopeCell.publish (trace);
        seqCell.publish (player.sequencer().page());
        lockCell.publish (player.sequencer().locks());
        trigCell.publish (player.sequencer().trig());
        seqEdits.store (player.sequencer().edits(), std::memory_order_relaxed);
    }
    else
    {
        std::fill_n (scratchL.begin(), frames, 0.0f);
        std::fill_n (scratchR.begin(), frames, 0.0f);
    }
    lastCallbackMs = startMs;

    // Garde de sortie : une valeur qui n'est pas un nombre (calcul diverge) ne part jamais vers
    // la carte son, le bloc sort muet. Le niveau, lui, est borne au plein niveau par le limiteur du moteur.
    bool finite = true;
    for (int i = 0; i < frames; ++i)
        finite = finite && std::isfinite (scratchL[(size_t) i]) && std::isfinite (scratchR[(size_t) i]);
    if (! finite)
    {
        std::fill_n (scratchL.begin(), frames, 0.0f);
        std::fill_n (scratchR.begin(), frames, 0.0f);
    }

    // Gain de sortie de l'hote (session.json, "gain") puis ecretage doux : la marge du
    // moteur est rattrapee ici, un accord dense s'arrondit au lieu de depasser le plein niveau.
    const float gain = outputGain.load();
    for (int i = 0; i < frames; ++i)
    {
        scratchL[(size_t) i] = host::softClip (scratchL[(size_t) i] * gain);
        scratchR[(size_t) i] = host::softClip (scratchR[(size_t) i] * gain);
    }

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
