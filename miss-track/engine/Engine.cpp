#include "engine/Engine.h"

#include "engine/Messages.h"

#include <algorithm>
#include <cmath>

namespace misstrack
{

namespace
{
    constexpr std::array<int, 3> lengths { 1, 2, 4 };
    constexpr float gainSnap = 1.0e-4f;
    constexpr double halfPi = 1.57079632679489661923;
}

void Engine::prepare (double sampleRate, double slowestBpm)
{
    *this = Engine();
    rate = sampleRate;
    clock.prepare (sampleRate);
    audioClock.prepare (sampleRate);

    splice = std::max (1, (int) std::lround (spliceSeconds * sampleRate));
    const double barSeconds = 4.0 * 60.0 / slowestBpm;
    const auto loopMax = (std::size_t) std::ceil (lengths.back() * barSeconds * sampleRate);
    const auto ringSize = (std::size_t) std::ceil (barsInMemory * barSeconds * sampleRate) + (std::size_t) splice;

    ringL.assign (ringSize, 0.0f);
    ringR.assign (ringSize, 0.0f);
    for (auto& v : voices)
    {
        v.left.assign (loopMax, 0.0f);
        v.right.assign (loopMax, 0.0f);
        v.player.prepare (sampleRate);
        v.cloud.prepare (sampleRate);
    }
    for (int i = 0; i < param::count; ++i)
        rawParams[(std::size_t) i] = param::neutral (i);
    fx.prepare (sampleRate);
    reseedScatter();
    longPress = (std::int64_t) std::llround (longPressSeconds * sampleRate);
    applySettings();
    refreshParams();
    gainCoeff = 1.0f - (float) std::exp (-1.0 / (gainSeconds * sampleRate));
}

void Engine::midiClockSeen() noexcept
{
    lastMidiClock = written;
    if (audioSync) // la clock MIDI reprend la main : les mesures de l'audio ne valent plus
    {
        audioSync = false;
        clock.loseStart();
    }
    if (! audioClock.idle())
        audioClock.reset();
}

void Engine::clockStart() noexcept
{
    midiClockSeen();
    startClock();
}

void Engine::startClock() noexcept
{
    clock.start();
    for (auto& v : voices)
        if (v.active)
            v.player.resync (clock, true);
}

void Engine::clockStop() noexcept
{
    midiClockSeen();
    clock.stop();
}

void Engine::clockContinue() noexcept
{
    midiClockSeen();
    clock.resume();
    for (auto& v : voices)
        if (v.active)
            v.player.resync (clock, false);
}

void Engine::clockTick (double samplePos) noexcept
{
    midiClockSeen();
    advanceClock (samplePos);
}

void Engine::followAudio (const float* inL, const float* inR, int numSamples) noexcept
{
    if (lastMidiClock >= 0 && (double) (written - lastMidiClock) < midiClockTimeoutSeconds * rate)
        return; // la clock MIDI est la : elle a la priorite

    audioClock.process (inL, inR, numSamples, written);
    if (audioClock.takeStart()) // accroche : le prochain tic est une barre de mesure
    {
        audioSync = true;
        startClock();
    }
    double at = 0.0;
    for (int i = 0; i < audioTicksPerBlock && audioClock.nextTick ((double) (written + numSamples), at); ++i)
        advanceClock (at);
}

void Engine::advanceClock (double samplePos) noexcept
{
    clock.tick (samplePos);
    if (clock.running() && clock.onBar())
        ++barsSinceFade;
    if (recapturePending && clock.running() && clock.onBar() && capture (clock.position()))
        recapturePending = false;
}

void Engine::control (int controller, int value) noexcept
{
    // Reclic : tout autre message recu pendant l'appui l'annule (encodeur tourne, ERASE, autre bouton).
    const int reclic = reclicType;
    reclicType = -1;
    const std::array<int, 2> before { scenes.slot (Scenes::a), scenes.slot (Scenes::b) };
    switch (controller)
    {
        case cc::shift:
            shiftHeld = value >= cc::pressed;
            if (! shiftHeld)
                commitPick();
            break;
        case cc::master:
        {
            const int steps = value - cc::relativeCenter;
            // Bouton A ou B tenu : scene de cet emplacement. Un bouton de scene tenu ne donne pas ce
            // parcours : l'encodeur maitre reste le fondu.
            if (heldSide >= 0 && (heldSide == Scenes::a || buttonBHeld))
            {
                scenes.select (heldSide, steps);
                reseedPatterns(); // une scene chargee : nouveaux motifs de trous et de melange
            }
            else if (! shiftHeld)
                moveFader (steps);
            else if (menu.isOpen()) // SELECT, menu ouvert : lignes, ou valeur du reglage en edition
            {
                if (menu.turn (steps))
                    applySettings();
            }
            else // SELECT, menu ferme : longueur de la prochaine capture
                lengthIndex = std::clamp (lengthIndex + steps, 0, (int) lengths.size() - 1);
            break;
        }
        case cc::masterPush:
            pressSelect (value >= cc::pressed);
            break;
        case cc::buttonA:
            holdSide (Scenes::a, value >= cc::pressed);
            break;
        case cc::buttonB:
            buttonBHeld = value >= cc::pressed;
            holdSide (Scenes::b, buttonBHeld || sceneHeld != 0);
            break;
        case cc::capture:
            if (value >= cc::pressed)
                pressCapture();
            break;
        case cc::home: // SHIFT relache dans `mr-brain play` : butee A, la boucle est relachee
            if (value >= cc::pressed)
                moveFader (-faderSteps);
            break;
        case cc::clear:
            if (value >= cc::pressed)
            {
                clearHeld = true;
                clearUsed = false;
                clearSide = heldSide;
            }
            else
            {
                // A ou B tenu, ERASE appuye puis relache sans rien d'autre :
                // l'emplacement est libere, la scene garde ses verrous.
                if (clearHeld && ! clearUsed && clearSide >= 0 && heldSide == clearSide)
                    scenes.release (clearSide);
                clearHeld = false;
            }
            break;
        default:
            if (controller >= cc::encoderFirst && controller <= cc::encoderLast)
                turnEncoder (controller - cc::encoderFirst, value - cc::relativeCenter);
            else if (controller >= cc::sceneFirst && controller <= cc::sceneLast)
                pressScene (controller - cc::sceneFirst, value >= cc::pressed, reclic == controller - cc::sceneFirst);
            else if (controller >= cc::bankFirst && controller <= cc::bankLast && value >= cc::pressed)
                selectBank (controller - cc::bankFirst);
            break;
    }
    // Un reglage bouge sans etre sauve reste local a la scene (demande du 2026-12-19) : des qu'un
    // emplacement change de scene ou se vide, les valeurs courantes reviennent au neutre. Les
    // retouches des verrous, elles, sont deja oubliees par `Scenes`.
    if (before[0] != scenes.slot (Scenes::a) || before[1] != scenes.slot (Scenes::b))
        for (int i = 0; i < param::count; ++i)
            rawParams[(std::size_t) i] = param::neutral (i);
    refreshParams();
}

void Engine::holdSide (int side, bool down) noexcept
{
    if (down ? heldSide != side : heldSide == side) // l'emplacement tenu change : le choix en cours est range
        commitPick();
    sideHeld[(std::size_t) side] = down;
    if (down)
    {
        heldSide = side; // le dernier enfonce l'emporte
        menu.close();    // l'encodeur maitre choisit alors une scene
        selectHeld = false; // un appui de SELECT en cours ne rouvre pas le menu
    }
    else if (heldSide == side)
        heldSide = sideHeld[(std::size_t) (1 - side)] ? 1 - side : -1;
}

void Engine::pressScene (int type, bool down, bool reclic) noexcept
{
    const unsigned bit = 1u << type;
    if (down)
    {
        const int index = bank * Scenes::types + type;
        if (scenes.slot (Scenes::b) == index)
            reclicType = type; // deja en place : le relachement dira s'il faut changer de banque
        else
        {
            commitPick(); // le choix en cours vaut pour la scene qui s'en va
            scenes.place (Scenes::b, index);
            reseedPatterns();
        }
        sceneHeld |= bit;
    }
    else
    {
        if ((sceneHeld & bit) != 0 && reclic)
        {
            commitPick();
            nextVariation (type);
        }
        sceneHeld &= ~bit;
    }
    holdSide (Scenes::b, buttonBHeld || sceneHeld != 0);
}

void Engine::selectBank (int newBank) noexcept
{
    bank = newBank; // la banque reste
    // Une scene en place : la scene du meme type suit dans la nouvelle banque, vierge ou non
    // (demande du 2026-12-19). Emplacement B vide : rien n'est pose.
    if (scenes.empty (Scenes::b))
        return;
    const int index = bank * Scenes::types + scenes.slot (Scenes::b) % Scenes::types;
    if (index == scenes.slot (Scenes::b))
        return;
    commitPick(); // le choix en cours vaut pour la scene qui s'en va
    scenes.place (Scenes::b, index);
    reseedPatterns();
}

void Engine::nextVariation (int type) noexcept
{
    for (int k = 1; k < Scenes::banks; ++k)
    {
        const int next = (bank + k) % Scenes::banks;
        if (scenes.used (next * Scenes::types + type)) // les variations vierges sont sautees
        {
            bank = next;
            scenes.place (Scenes::b, next * Scenes::types + type);
            reseedPatterns();
            return;
        }
    }
}

void Engine::turnPick (int position, int steps) noexcept
{
    // A ou B tenu : le gabarit de cet emplacement. Rien de tenu : le gabarit montre, celui du cote B,
    // ou celui de A si B est vide (les deux vides : le gabarit courant).
    const int side = heldSide >= 0 ? heldSide
                   : (scenes.empty (Scenes::b) && ! scenes.empty (Scenes::a) ? (int) Scenes::a : (int) Scenes::b);
    if (! scenes.editable (side)) // emplacement vide tenu face a une scene : rien a regler
        return;
    if (position != pickCase) // une autre case : le candidat de la premiere est abandonne
    {
        pickCase = position;
        pickSide = side;
        pickParam = scenes.cases (side)[(std::size_t) position];
        pickTravel = 0;
        pickAnchor = param::none;
        for (int i = position - 1; i >= 0 && pickParam == param::none && pickAnchor == param::none; --i)
            pickAnchor = scenes.cases (side)[(std::size_t) i];
    }
    // Liste : case vide, puis les parametres dans leur ordre, sans ceux que tiennent deja les autres
    // cases du gabarit (pas de doublon a l'ecran) ; butees aux deux bouts.
    const auto& cases = scenes.cases (pickSide);
    auto following = [this, &cases] (int from, int direction) noexcept
    {
        for (int p = from + direction; p >= param::none && p < param::count; p += direction)
        {
            bool taken = false;
            const int owner = p == param::none ? (int) param::none : param::principal (p);
            bool owned = owner == param::none; // un second ne se propose que si son principal tient une autre case
            for (int i = 0; i < param::cases; ++i)
            {
                taken = taken || (p != param::none && i != pickCase && cases[(std::size_t) i] == p);
                owned = owned || (i != pickCase && cases[(std::size_t) i] == owner);
            }
            if (! taken && owned)
                return p;
        }
        return from; // butee
    };
    pickTravel += steps;
    int notches = pickTravel / pickSteps;
    pickTravel -= notches * pickSteps;
    for (; notches != 0; notches -= notches > 0 ? 1 : -1)
    {
        // Case vide : le premier cran donne le parametre qui suit celui de la case d'avant, pas le debut de la liste.
        const bool fromAnchor = pickParam == param::none && notches > 0 && pickAnchor != param::none
                             && following (pickAnchor, 1) != pickAnchor;
        pickParam = following (fromAnchor ? pickAnchor : pickParam, notches > 0 ? 1 : -1);
    }
    // En butee, les pas pousses contre elle ne s'accumulent pas : le premier cran du retour part de la butee.
    if (pickTravel != 0 && following (pickParam, pickTravel > 0 ? 1 : -1) == pickParam)
        pickTravel = 0;
}

void Engine::commitPick() noexcept
{
    if (pickCase >= 0)
    {
        scenes.assign (pickSide, pickCase, pickParam);
        scenes.prune (pickSide); // un principal sorti du gabarit emporte son second
    }
    pickCase = -1;
    pickParam = param::none;
    pickTravel = 0;
}

void Engine::reseedScatter() noexcept
{
    scatterPattern = SlicePlayer::drawScatter (scatterState);
    for (auto& v : voices)
        v.player.setScatterPattern (scatterPattern);
}

void Engine::reseedPatterns() noexcept
{
    fx.reseedDrop();
    reseedScatter();
}

void Engine::turnEncoder (int position, int steps) noexcept
{
    if (shiftHeld) // SHIFT + encoder, avec ou sans A ou B tenu : choix du parametre de la case
    {
        turnPick (position, steps);
        return;
    }

    // L'encodeur tient le parametre de sa case : gabarit de la scene tenue, sinon gabarit montre.
    const int index = (heldSide >= 0 ? scenes.cases (heldSide) : scenes.shown())[(std::size_t) position];
    if (index == param::none) // case vide
        return;
    if (index == param::drop) // DROP retouche, verrou ou valeur courante : nouveau motif de trous
        fx.reseedDrop();
    if (index == param::scat) // SCAT retouche : nouveau motif de melange (SCAT2 ne le retire pas)
        reseedScatter();

    if (heldSide >= 0) // A ou B tenu : verrou dans la scene de cet emplacement
    {
        const bool start = editsStart();
        if (clearHeld) // CLEAR : le depart seul cote A, tout le verrou cote B
        {
            if (start)
                scenes.clearStart (index);
            else
                scenes.clear (heldSide, index);
            clearUsed = true;
        }
        else if (start)
        {
            // Un premier depart part de ce que vaut le cote A, la valeur courante. Sans arrivee,
            // elle est creee a la valeur courante aussi : un depart n'existe jamais seul.
            auto& raw = rawParams[(std::size_t) index];
            if (! scenes.locked (Scenes::b, index))
                scenes.lock (Scenes::b, index, raw);
            scenes.setStart (index, (scenes.hasStart (index) ? scenes.startValue (index) : raw) + steps);
        }
        else // un premier verrou part de la valeur jouee, sans la modulation du LFO : on verrouille ce qu'on entend
        {
            const int from = scenes.locked (heldSide, index) ? scenes.lockValue (heldSide, index)
                                                             : (int) std::lround (steadyRaw[(std::size_t) index]);
            scenes.lock (heldSide, index, from + steps);
        }
        return;
    }

    auto& raw = rawParams[(std::size_t) index];
    if (clearHeld) // ERASE tenu : le parametre revient au neutre, et ses verrous a leur valeur de la banque
    {
        clearUsed = true;
        raw = param::neutral (index);
        scenes.forget (Scenes::a, index);
        scenes.forget (Scenes::b, index);
    }
    else // l'encodeur seul deplace ce qu'on entend : la valeur courante et, en retouche passagere, les verrous en place
    {
        raw = std::clamp (raw + steps, 0, param::course);
        scenes.nudge (Scenes::a, index, steps);
        scenes.nudge (Scenes::b, index, steps);
    }
}

void Engine::refreshParams() noexcept
{
    // LFO : chaque cote a le sien (cible, profondeur et vitesse lues de ce cote), ajoute a la
    // valeur de sa cible avant le fader. Sans tempo connu il est hors circuit.
    std::array<int, 2> target { param::none, param::none };
    std::array<float, 2> swing {};
    lfoOn = false;
    for (int side = 0; side < 2; ++side)
    {
        const float depth = param::value (param::lfo, scenes.sideValue (side, param::lfo, rawParams[param::lfo]));
        target[(std::size_t) side] = scenes.lfoTarget (side);
        if (target[(std::size_t) side] == param::none || depth == 0.0f)
            continue;
        lfoOn = true;
        if (! clock.hasTempo())
            continue;
        const float rate01 = param::value (param::lfo2, scenes.sideValue (side, param::lfo2, rawParams[param::lfo2]));
        const int period = param::lfoTicks[(std::size_t) param::notch (rate01, param::lfoRates)];
        swing[(std::size_t) side] = depth * (float) param::lfoReach
                                  * param::lfoShape (menu.values()[menu::lfoWave], blockTick - (double) motionOrigin, period);
    }

    ParamValues values;
    for (int i = 0; i < param::count; ++i)
    {
        const std::array<float, 2> shift { target[0] == i ? swing[0] : 0.0f, target[1] == i ? swing[1] : 0.0f };
        steadyRaw[(std::size_t) i] = scenes.blend (i, rawParams[(std::size_t) i], scenePos);
        playedRaw[(std::size_t) i] = scenes.blend (i, rawParams[(std::size_t) i], scenePos, shift);
        values[(std::size_t) i] = param::value (i, playedRaw[(std::size_t) i]);
    }
    fx.setTargets (values);
    fx.setOrder (scenes.order());
    for (auto& v : voices) // vitesse et retrig se jouent dans le lecteur, pas dans les effets
    {
        v.player.setSpeed (values[param::spd]);
        v.player.setRetrig (values[param::rtrg]);
        v.player.setRetrigDrop (values[param::rtrg2]);
        v.player.setScatter (values[param::scat], values[param::scat2]);
        v.cloud.set (values[param::grain], values[param::grain2]);
    }
}

void Engine::pressSelect (bool down) noexcept
{
    if (! down)
    {
        // L'appui du menu agit au relachement : un appui long (cf. process) a
        // deja tout referme et ne valide rien en passant.
        if (selectHeld)
        {
            selectHeld = false;
            switch (menu.press())
            {
                case menu::Action::clearSceneB: scenes.clearAll (Scenes::b); break;
                case menu::Action::loadProject: projectRequest = { ProjectRequest::Kind::load, menu.view().project }; break;
                case menu::Action::saveProject: projectRequest = { ProjectRequest::Kind::save, menu.view().project }; break;
                case menu::Action::none: break;
            }
        }
        return;
    }
    if (clearHeld && ! shiftHeld) // ERASE tenu + appui : valeurs courantes au neutre, emplacements du lancement ; la banque n'est pas touchee
    {
        clearUsed = true;
        for (int i = 0; i < param::count; ++i)
            rawParams[(std::size_t) i] = param::neutral (i);
        scenes.release (Scenes::a); // retour a l'etat du lancement : scene 01 en B, A vide
        scenes.place (Scenes::b, 0);
        scenes.resetLoose();
        return;
    }
    if (! shiftHeld) // sans SHIFT l'encodeur maitre est le crossfader, son appui ne fait rien
        return;
    selectHeld = true; // SHIFT compte a l'enfoncement, il peut etre lache avant le poussoir
    selectSince = written;
}

ProjectRequest Engine::takeProjectRequest() noexcept
{
    const auto request = projectRequest;
    projectRequest = {};
    return request;
}

ProjectData Engine::project() const noexcept
{
    ProjectData data;
    data.bank = scenes.stored();
    data.slots = { scenes.slot (Scenes::a), scenes.slot (Scenes::b) };
    data.settings = menu.values();
    data.current = rawParams;
    return data;
}

void Engine::loadProject (const ProjectData& data, int number) noexcept
{
    scenes.restore (data.bank, data.slots);
    scenes.release (Scenes::a); // l'emplacement A n'est plus expose (SPEC.md, « Slice 13 ») : un projet qui y porte une scene le perd
    menu.setValues (data.settings);
    menu.setProject (number);
    for (std::size_t i = 0; i < rawParams.size(); ++i)
        rawParams[i] = std::clamp (data.current[i], 0, param::course);
    applySettings();
    refreshParams();
    reseedPatterns();
}

void Engine::applySettings() noexcept
{
    const auto& v = menu.values();
    fx.setDelayTicks (menu::delayTicks[(std::size_t) v[menu::delayTime]]);
    fx.setDelayFeedback ((float) v[menu::delayFeedback] / 100.0f);
    fx.setResonance ((double) v[menu::resonance] / 100.0);
    fx.setTailLowCut ((double) menu::lowCutHz[(std::size_t) v[menu::lowCut]]);
    fx.setNoiseLevel ((float) v[menu::noiseLevel] / 100.0f);
    fx.setNoiseTicks (menu::noiseTicks[(std::size_t) v[menu::noiseTime]]);
    fx.setNoiseQ (menu::noiseQ[(std::size_t) v[menu::noiseRes]]);
    fx.setFlangerFeedback ((float) v[menu::flangerFeedback] / 100.0f);
    for (auto& voice : voices)
    {
        voice.player.setRetrigTicks (menu::retrigTicks[(std::size_t) v[menu::retrigDivision]]);
        voice.player.setRoll (v[menu::retrigMode] == 1);
    }
}

void Engine::moveFader (int steps) noexcept
{
    const int before = fader;
    fader = std::clamp (fader + steps, 0, faderSteps);
    if (fader == before)
        return;
    barsSinceFade = 0;

    const double x = (double) fader / faderSteps; // puissance constante
    targetA = fader == faderSteps ? 0.0f : (float) std::cos (x * halfPi);
    targetB = fader == 0 ? 0.0f : (float) std::sin (x * halfPi);

    if (before == 0) // sortie de la butee A : le LFO et le cycle ROLL repartent de la barre de mesure en cours ; le tirage de NOISE repart de sa graine
    {
        setMotionOrigin (std::max<std::int64_t> (clock.lastBar(), 0));
        fx.restartNoise();
    }

    if (before == 0 && ! hasLoop) // sortie de la butee A : capture automatique
        capture (clock.lastBar());
    else if (fader == 0) // retour en butee A : la boucle est relachee
        release();
}

void Engine::setMotionOrigin (std::int64_t tick) noexcept
{
    motionOrigin = tick;
    fx.setMotionOrigin ((double) tick);
    for (auto& v : voices)
        v.player.setRollOrigin (tick);
}

void Engine::pressCapture() noexcept
{
    if (fader == 0 || ! hasLoop)
        capture (clock.lastBar()); // en butee A : aussitot, et un nouvel appui remplace
    else
        recapturePending = true;   // boucle audible : a la barre de mesure suivante
}

bool Engine::capture (std::int64_t barPos) noexcept
{
    if (barPos < 0 || ! clock.running() || ! clock.hasTempo())
        return false;

    const int bars = lengths[(std::size_t) lengthIndex];
    const auto length = (std::int64_t) std::llround (bars * ClockFollower::ticksPerBar * clock.samplesPerTick());
    const auto ringSize = (std::int64_t) ringL.size();
    const std::int64_t end = std::min ((std::int64_t) std::llround (clock.timeOf (barPos)), written);
    const std::int64_t begin = end - length;
    const std::int64_t oldest = std::max<std::int64_t> (0, written - ringSize);

    auto& v = voices[(std::size_t) (1 - current)];
    if (length <= splice || length > (std::int64_t) v.left.size() || begin - splice < oldest)
        return false; // pas assez de mesures en memoire, ou tempo sous le plus lent prevu

    auto ringAt = [ringSize] (std::int64_t i) { return (std::size_t) (i % ringSize); };
    for (std::int64_t i = 0; i < length; ++i)
    {
        v.left[(std::size_t) i] = ringL[ringAt (begin + i)];
        v.right[(std::size_t) i] = ringR[ringAt (begin + i)];
    }

    // Point de bouclage : la fin glisse vers ce qui precedait le debut, donc
    // le dernier echantillon rejoint le premier sans saut.
    for (int i = 0; i < splice; ++i)
    {
        const float w = (float) (i + 1) / (float) splice;
        const auto at = (std::size_t) (length - splice + i);
        const std::int64_t before = begin - splice + i;
        v.left[at] += w * (ringL[ringAt (before)] - v.left[at]);
        v.right[at] += w * (ringR[ringAt (before)] - v.right[at]);
    }

    // Apercu pour la fenetre : crete de chaque case.
    for (int b = 0; b < overviewBins; ++b)
    {
        float peak = 0.0f;
        for (std::int64_t i = b * length / overviewBins; i < (b + 1) * length / overviewBins; ++i)
            peak = std::max ({ peak, std::abs (v.left[(std::size_t) i]), std::abs (v.right[(std::size_t) i]) });
        peaks[(std::size_t) b] = peak;
    }
    ++overviewGeneration;

    v.length = (int) length;
    v.cloud.release();
    v.player.begin ((int) length, bars, (int) ((written - end) % length), barPos, clock); // en phase avec la mesure en cours
    v.active = true;

    switchLeft = voices[(std::size_t) current].active ? splice : 0;
    if (switchLeft == 0)
        voices[(std::size_t) current].active = false;
    current = 1 - current;

    hasLoop = true;
    loopBars = bars;
    loopBpm = clock.bpm();
    recapturePending = false;
    return true;
}

void Engine::release() noexcept
{
    hasLoop = false; // la voix s'eteint quand le gain de la boucle est retombe
    recapturePending = false;
}

void Engine::render (Voice& v, float gain, float& l, float& r) noexcept
{
    std::array<SlicePlayer::Tap, 2> taps;
    const int n = v.player.next (written - 1, clock, taps);
    // GRAIN : la nappe figee s'ajoute, la boucle s'efface d'autant (gain 1, exactement, hors circuit).
    std::array<SlicePlayer::Tap, GrainCloud::voices> grains;
    float loopGain = 1.0f;
    const int m = v.cloud.next (v.player.position(), v.length, grains, loopGain);
    for (int i = 0; i < m; ++i)
    {
        const auto& grain = grains[(std::size_t) i];
        l += gain * grain.gain * v.left[(std::size_t) grain.pos];
        r += gain * grain.gain * v.right[(std::size_t) grain.pos];
    }
    for (int i = 0; i < n; ++i)
    {
        const auto& tap = taps[(std::size_t) i];
        const float g = gain * tap.gain * loopGain;
        const auto at = (std::size_t) tap.pos;
        if (tap.frac == 0.0f) // vitesse d'origine : l'echantillon tel quel
        {
            l += g * v.left[at];
            r += g * v.right[at];
        }
        else // vitesse changee : interpolation lineaire vers l'echantillon suivant
        {
            const auto after = at + 1 < (std::size_t) v.length ? at + 1 : 0;
            l += g * (v.left[at] + tap.frac * (v.left[after] - v.left[at]));
            r += g * (v.right[at] + tap.frac * (v.right[after] - v.right[at]));
        }
    }
}

void Engine::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) noexcept
{
    const auto ringSize = (std::int64_t) ringL.size();
    if (ringSize == 0)
        return;

    auto& now = voices[(std::size_t) current];
    auto& old = voices[(std::size_t) (1 - current)];
    followAudio (inL, inR, numSamples);
    if (clock.hasTempo())
    {
        fx.setSamplesPerTick (clock.samplesPerTick());
        // GATE et DROP se calent sur la clock : position du debut du bloc, lue sur la droite du tempo.
        blockTick = (double) clock.position() + ((double) written - clock.timeOf (clock.position())) / clock.samplesPerTick();
        fx.setTick (blockTick);
        if (clock.position() < motionOrigin) // nouveau Start : la clock est repartie de zero, l'origine aussi
            setMotionOrigin (0);
    }
    if (selectHeld && written - selectSince >= longPress) // appui long sur SELECT
    {
        menu.close();
        selectHeld = false;
    }

    // Les parametres suivent le fader en glissant d'un cran au suivant, sans marches.
    const float goal = (float) fader / (float) faderSteps;
    if (scenePos != goal)
    {
        scenePos += (1.0f - (float) std::exp (-(double) numSamples / (sceneGlideSeconds * rate))) * (goal - scenePos);
        if (std::abs (goal - scenePos) < gainSnap)
            scenePos = goal;
        refreshParams();
    }
    else if (lfoOn) // le LFO avance avec la clock : une valeur par bloc
        refreshParams();

    float loopPeak = 0.0f, outPeak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float l = inL[i], r = inR[i];
        const auto w = (std::size_t) (written % ringSize);
        ringL[w] = l;
        ringR[w] = r;
        ++written;

        gainA += gainCoeff * (targetA - gainA);
        gainB += gainCoeff * (targetB - gainB);
        if (std::abs (targetA - gainA) < gainSnap) gainA = targetA;
        if (std::abs (targetB - gainB) < gainSnap) gainB = targetB;

        float loopL = 0.0f, loopR = 0.0f;
        if (now.active)
        {
            float in = 1.0f;
            if (switchLeft > 0) // remplacement : l'ancienne voix s'efface sous la nouvelle
            {
                in = 1.0f - (float) switchLeft / (float) splice;
                render (old, 1.0f - in, loopL, loopR);
                if (--switchLeft == 0) old.active = false;
            }
            render (now, in, loopL, loopR);
            fx.process (loopL, loopR, 0.5f * (l + r));

            if (! hasLoop && gainB == 0.0f && targetB == 0.0f) // relachee et inaudible
            {
                now.active = false;
                old.active = false;
                switchLeft = 0;
                fx.clearTails();
            }
        }

        outL[i] = gainA * l + gainB * loopL;
        outR[i] = gainA * r + gainB * loopR;
        loopPeak = std::max ({ loopPeak, std::abs (loopL), std::abs (loopR) });
        outPeak = std::max ({ outPeak, std::abs (outL[i]), std::abs (outR[i]) });
    }

    // Vu-metre : crete du bloc, qui retombe en 0,3 s ; un bloc qui depasse le plein niveau compte un ecretage.
    const auto fall = (float) std::exp (-(double) numSamples / (meterFallSeconds * rate));
    meterLoop = std::max (loopPeak, meterLoop * fall);
    meterOut = std::max (outPeak, meterOut * fall);
    if (outPeak > 1.0f)
        ++clips;
}

Status Engine::status() const noexcept
{
    Status s;
    s.bpm = clock.bpm();
    s.clockRunning = clock.running();
    s.countedFromStart = clock.countedFromStart();
    s.audioSync = audioSync;
    s.lengthBars = lengths[(std::size_t) lengthIndex];
    s.loop = hasLoop;
    s.loopBars = hasLoop ? loopBars : 0;
    s.recapturePending = recapturePending;
    s.fader = fader;
    s.faderSteps = faderSteps;
    const auto& v = voices[(std::size_t) current];
    s.loopBpm = hasLoop ? loopBpm : 0.0;
    s.loopPhase = hasLoop && v.length > 0 ? (float) v.player.position() / (float) v.length : 0.0f;
    s.overviewGeneration = overviewGeneration;
    s.barsSinceFade = barsSinceFade;
    s.program = program;
    for (int i = 0; i < param::count; ++i)
    {
        s.params[(std::size_t) i] = param::value (i, playedRaw[(std::size_t) i]);
        for (int side = 0; side < 2; ++side)
            if (scenes.locked (side, i))
            {
                s.lockMask[(std::size_t) side] |= 1u << i;
                s.locks[(std::size_t) side][(std::size_t) i] = param::value (i, scenes.lockValue (side, i));
            }
        if (scenes.hasStart (i)) // emplacement A vide : son cote montre les departs de la scene en B
        {
            s.lockMask[0] |= 1u << i;
            s.locks[0][(std::size_t) i] = param::value (i, scenes.startValue (i));
        }
    }
    s.cases = heldSide >= 0 ? scenes.cases (heldSide) : scenes.shown();
    s.pickCase = pickCase;
    s.pickParam = pickParam;
    s.loopPeak = meterLoop;
    s.outPeak = meterOut;
    s.clips = clips;
    s.tick = clock.hasTempo() ? blockTick : 0.0;
    s.motionTick = clock.hasTempo() ? blockTick - (double) motionOrigin : 0.0;
    s.dropHoles = fx.dropHoles();
    s.duckGain = fx.duckGain();
    s.noisePos = fx.noisePosition();
    s.chorPhase = fx.chorusPhase();
    for (std::size_t i = 0; i < s.scatSource.size(); ++i) // comme SlicePlayer::eventAt
        if (scatterPattern.move[i] < s.params[param::scat])
        {
            s.scatSource[i] = scatterPattern.source[i];
            if (scatterPattern.flip[i] < s.params[param::scat2])
                s.scatFlip = (std::uint16_t) (s.scatFlip | (1u << i));
        }
    s.scene = { scenes.slot (Scenes::a), scenes.slot (Scenes::b) };
    for (int i = 0; i < Scenes::count; ++i)
        if (scenes.used (i))
            s.sceneMask |= std::uint64_t { 1 } << i;
    s.heldSide = heldSide;
    s.heldStart = editsStart();
    s.bank = bank;
    s.menu = menu.view();
    return s;
}

} // namespace misstrack
