#pragma once

#include "engine/Config.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

// Sequenceur `SEQ` (ARBITRAGES.md, « Slice 33 », tranche 33.A) : une sequence
// par track, 8 pages de 16 pas en doubles croches, longueur par track. Sans
// JUCE : commun a l'app Mac et, plus tard, a l'hote du Pi 5.
//
// 33.D.1 : verrous des parties. Un pas verrouille jusqu'a maxLocks reglages
// du patch ; a la lecture la valeur est posee avant la note, sans rampe, et
// vaut jusqu'au trig suivant, qui rend la valeur de jeu s'il ne verrouille
// pas le meme reglage. Le geste (pad tenu + encodeur) vient avec la 33.D.2.
// 33.B : gestes des pads de pas (poser, retirer, pression) et etat de la page
// affichee pour les LED de la MK2.
// 33.A : un pas porte ses notes, sa velocite, sa duree et sa pression ; seules
// les sequences des deux parties du synthe sont jouees. Probabilite,
// conditions, micro-decalage et retrig viennent avec la 33.C, les verrous avec
// la 33.D, les tracks de la DT2 avec la 33.G.
namespace misstables::host::seq
{
    inline constexpr int pageSteps = 16;                   // une page = une mesure
    inline constexpr int maxPages = 8;
    inline constexpr int maxSteps = pageSteps * maxPages;  // 8 x 16 = 128, la taille d'un pattern de la DT2
    inline constexpr int dtTracks = 16;                    // tracks de la DT2, rangs 0 a 15
    inline constexpr int tracks = dtTracks + numParts;     // 16 + 2 = 18 ; les parties aux rangs 16 et 17
    inline constexpr int maxNotes = 4;                     // notes d'un pas (accord), comme le Digitone
    inline constexpr double ticksPerStep = 6.0;            // 24 tops par noire / 4 doubles croches
    inline constexpr float minLength = 1.0f / 16.0f;       // duree la plus courte d'un pas, en pas
    inline constexpr float maxLength = static_cast<float>(maxSteps);
    inline constexpr int maxLocks = 32;                    // reglages distincts verrouilles par sequence (proposition 17)
    // Courbe de pression d'un trig (slice 34.A) : curvePerStep points par pas,
    // sur la duree de la note, 128 x 4 = 512 points au plus. Les points des
    // trigs d'une sequence sont ranges bout a bout dans sa reserve (curveRoom).
    inline constexpr int curvePerStep = 4;
    inline constexpr int maxCurve = maxSteps * curvePerStep;
    inline constexpr int curveRoom = 2048;
    // Swing du sequenceur (slice 34.C), en % : 50 = droit, 75 = le plus balance.
    inline constexpr int swingMin = 50, swingMax = 75;

    // Multiplicateur de vitesse d'une track (33.H), les sept valeurs du menu
    // PAGE SETUP du Digitone II. Duree d'un pas en tics de clock : 6 / facteur,
    // toujours entiere (1/8X : 48 tics, 3/4X : 8, 1X : 6, 2X : 3).
    inline constexpr int speeds = 7;
    inline constexpr std::array<int, speeds> speedTicks{48, 24, 12, 8, 6, 4, 3};
    inline constexpr std::array<const char*, speeds> speedNames{"1/8X", "1/4X", "1/2X", "3/4X", "1X", "3/2X", "2X"};
    inline constexpr int speedDefault = 4; // 1X

    // Conditions d'un trig (33.C), celles de la case `COND` du Digitone II
    // (manuel OS 1.12, 10.12.3) : 0 aucune, puis PRE, /PRE, NEI, /NEI, 1ST,
    // /1ST, LST, /LST, les 35 `A:B` (B de 2 a 8, A de 1 a B) et leurs 35
    // contraires.
    inline constexpr int condNone = 0, condPre = 1, condNotPre = 2, condNei = 3, condNotNei = 4;
    inline constexpr int condFirst = 5, condNotFirst = 6, condLast = 7, condNotLast = 8, condRatio = 9;
    inline constexpr int ratios = 35;
    inline constexpr int conds = condRatio + 2 * ratios; // 79
    inline constexpr int fillNone = 0, fillOn = 1, fillOff = 2; // case `FILL`
    inline constexpr int microMax = 23; // micro-decalage, en 24es de pas, de -23 a 23
    // Cadences du retrig (case `RATE`) : 1/16 = un coup par pas, 1/32 = deux.
    inline constexpr int retrigRates = 16;
    inline constexpr std::array<int, retrigRates> retrigDens{1, 2, 3, 4, 5, 6, 8, 12, 16, 20, 24, 32, 40, 48, 64, 80};
    inline constexpr int retrigRateDefault = 11; // 1/32

    // Crans des cases `LEN` des pages `TRIG` (33.C.2), en pas : de 1/8 a 1 par
    // huitiemes (8 crans), jusqu'a 4 par quarts (12), jusqu'a 16 par pas (12),
    // jusqu'a 128 par demi-mesures (14), soit 8 + 12 + 12 + 14 = 46 crans. Le
    // manuel du Digitone ne donne pas sa table (« 0,125 a INF ») : crans poses
    // ici. Pour le retrig, le dernier cran (maxLength) vaut `INF`.
    inline constexpr int lengthNotches = 46;
    constexpr float lengthAt(int rank) noexcept
    {
        return rank < 8 ? 0.125f * static_cast<float>(rank + 1)
             : rank < 20 ? 1.0f + 0.25f * static_cast<float>(rank - 7)
             : rank < 32 ? 4.0f + static_cast<float>(rank - 19)
                         : 16.0f + 8.0f * static_cast<float>(rank - 31);
    }
    // Cran le plus proche d'une duree (un fichier ecrit a la main peut en porter une autre).
    constexpr int lengthRank(float length) noexcept
    {
        int best = 0;
        float gap = lengthAt(0) > length ? lengthAt(0) - length : length - lengthAt(0);
        for (int rank = 1; rank < lengthNotches; ++rank)
        {
            const float here = lengthAt(rank) > length ? lengthAt(rank) - length : length - lengthAt(rank);
            if (here < gap)
            {
                gap = here;
                best = rank;
            }
        }
        return best;
    }

    // Cases des pages `TRIG1`, `TRIG2` et `SETUP` (33.C.2), pour turnTrig.
    namespace field
    {
        inline constexpr int note = 0, velocity = 1, length = 2, prob = 3, fill = 4, cond = 5;
        inline constexpr int retrig = 6, fade = 7, retrigLength = 8, rate = 9, micro = 10;
        inline constexpr int steps = 11, speed = 12; // page `SETUP` : longueur et vitesse de la track
        inline constexpr int count = 13;
        // `LENGTH` tournee SHIFT tenu (comme `FUNC` sur le Digitone) : la
        // longueur va au multiple de 16 suivant ou precedent. Hors des tables
        // des pages : un geste de turnTrig seulement.
        inline constexpr int pages = count;
    }

    // `A:B` d'une condition : vrai si `cond` en est une, `a` de 1 a `b`, `b`
    // de 2 a 8, `negated` pour `/A:B`.
    constexpr bool ratioOf(int cond, int& a, int& b, bool& negated) noexcept
    {
        if (cond < condRatio || cond >= conds)
            return false;
        negated = cond >= condRatio + ratios;
        int rank = (cond - condRatio) % ratios;
        for (b = 2; rank >= b; ++b)
            rank -= b;
        a = rank + 1;
        return true;
    }

    constexpr int trackOfPart(int part) noexcept { return dtTracks + part; }

    // Tracks de la DT2 dont la sequence est jouee et emise vers mr-brain, qui
    // la relaie (33.G, arbitre le 2026-12-30) : 1 a 12 et 15. Les 13 et 14
    // sont les parties du synthe, la 16 (kick fantome) n'est pas jouee.
    constexpr bool relayed(int track) noexcept { return (track >= 0 && track < 12) || track == 14; }

    // Sequence qu'une track montre et edite (slice 33, question 2) : les
    // tracks 13 et 14 de la DT2 (rangs 12 et 13) sequencent deja le synthe,
    // elles montrent la sequence de la partie 1 et de la partie 2. -1 : hors
    // des 18 tracks.
    constexpr int shownTrack(int track) noexcept
    {
        return track < 0 || track >= tracks ? -1 : track == 12 || track == 13 ? trackOfPart(track - 12) : track;
    }

    // Etat d'un pas de la page affichee, pour les LED de la MK2 (33.B).
    inline constexpr std::uint8_t stepBeyond = 0; // au-dela de la longueur
    inline constexpr std::uint8_t stepEmpty = 1;
    inline constexpr std::uint8_t stepTrig = 2;
    inline constexpr std::uint8_t stepLocked = 3; // trig qui porte au moins un verrou (33.D.2)

    // La page que mr-brain affiche : publiee par le fil audio a chaque bloc.
    struct PageView
    {
        std::int8_t track = -1;  // track demandee, de 0 a 17 ; -1 : aucune page demandee
        std::int8_t page = 0;    // de 0 a 7
        std::uint8_t length = 0; // longueur de la sequence, de 1 a 128
        std::int8_t head = -1;   // pas en cours de la sequence, de 0 a 127 ; -1 : a l'arret
        std::array<std::uint8_t, pageSteps> steps{};

        friend bool operator==(const PageView&, const PageView&) = default;
    };

    struct Step
    {
        std::array<std::uint8_t, maxNotes> notes{}; // numeros MIDI, de 0 a 127
        std::uint8_t count = 0;                     // nombre de notes ; 0 : pas de trig
        std::uint8_t velocity = 100;                // de 1 a 127
        std::uint8_t pressure = 0;                  // `AT`, de 0 a 127 : pression rendue a la note
        float length = 1.0f;                        // `LEN`, en pas (1 = une double croche)
        // 33.C, page `TRIG` :
        std::uint8_t prob = 100;                    // `PROB`, de 0 a 100 %
        std::uint8_t cond = condNone;               // `COND`
        std::uint8_t fill = fillNone;               // `FILL` : fillOn joue en fill, fillOff hors fill
        std::int8_t micro = 0;                      // micro-decalage, de -microMax a microMax 24es de pas
        std::uint8_t retrig = 0;                    // `RTRG` : 1 = le trig se repete
        std::uint8_t retrigRate = retrigRateDefault; // `RATE`, rang de retrigDens
        std::int8_t retrigFade = 0;                 // `VFAD`, de -64 (fondu sortant) a 64 (fondu entrant)
        float retrigLength = 1.0f;                  // `LEN` du retrig, en pas ; maxLength : `INF`, jusqu'au trig suivant
        std::uint32_t locked = 0;                   // bit i : le reglage Sequence::lockParams[i] est verrouille sur ce pas
        std::array<float, maxLocks> locks{};        // valeurs des verrous, en unites du patch
        // Courbe de pression (34.A) : curveCount points a partir du rang
        // curveAt de Sequence::curves ; 0 : pas de courbe, `AT` vaut.
        std::uint16_t curveAt = 0;
        std::uint16_t curveCount = 0;

        bool trig() const noexcept { return count > 0; }
        // Egalite exacte voulue sur les flottants : l'app compile avec -Wfloat-equal.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"
        friend bool operator==(const Step&, const Step&) = default;
#pragma GCC diagnostic pop
    };

    // Valeurs des prochains trigs poses sur une track (33.C.2, proposition 12
    // de la slice 33) : la page `TRIG` les regle quand aucun pad de pas n'est
    // tenu. La note et la velocite viennent de la frappe ; `FILL`, `COND` et
    // le micro-decalage ne se posent que sur un trig, comme sur le Digitone.
    struct Next
    {
        float length = 1.0f;
        std::uint8_t prob = 100;
        std::uint8_t retrig = 0;
        std::uint8_t retrigRate = retrigRateDefault;
        std::int8_t retrigFade = 0;
        float retrigLength = 1.0f;

        // Egalite exacte, ecrite sans `==` sur les flottants (l'app compile avec -Wfloat-equal).
        friend bool operator==(const Next& a, const Next& b) noexcept
        {
            const auto same = [](float x, float y) { return !(x < y) && !(y < x); };
            return same(a.length, b.length) && a.prob == b.prob && a.retrig == b.retrig && a.retrigRate == b.retrigRate
                && a.retrigFade == b.retrigFade && same(a.retrigLength, b.retrigLength);
        }
    };

    struct Sequence
    {
        int length = pageSteps; // de 1 a maxSteps
        std::uint8_t speed = speedDefault; // rang de speedTicks (33.H)
        Next next{};
        std::array<Step, maxSteps> steps{};
        // Reglages verrouilles par au moins un pas (rang de param) ; -1 : place libre.
        std::array<std::int16_t, maxLocks> lockParams = freeLocks();
        // Points des courbes de pression de ses trigs (34.A), de 0 a 127 ;
        // curveUsed : la place prise, restes de courbes effacees compris.
        std::array<std::uint8_t, curveRoom> curves{};
        std::uint16_t curveUsed = 0;

        static constexpr std::array<std::int16_t, maxLocks> freeLocks() noexcept
        {
            std::array<std::int16_t, maxLocks> free{};
            for (auto& id : free)
                id = -1;
            return free;
        }

        // Pages que la longueur couvre : 16 pas = 1, 17 pas = 2.
        int pages() const noexcept { return (length + pageSteps - 1) / pageSteps; }
        friend bool operator==(const Sequence&, const Sequence&) = default;
    };

    using Set = std::array<Sequence, tracks>;

    // Points de la courbe de pression d'un pas de `s` ; nullptr sans courbe.
    inline const std::uint8_t* curveOf(const Sequence& s, const Step& step) noexcept
    {
        return step.curveCount > 0 && step.curveAt + step.curveCount <= curveRoom ? s.curves.data() + step.curveAt : nullptr;
    }

    // Tasse la reserve des courbes : seules restent celles que les pas
    // portent encore. Deux pas copies l'un de l'autre gardent la meme.
    inline void packCurves(Sequence& s) noexcept
    {
        std::array<std::uint8_t, curveRoom> packed{};
        std::array<std::uint16_t, maxSteps> from{}, to{};
        int spans = 0, used = 0;
        for (Step& step : s.steps)
        {
            if (curveOf(s, step) == nullptr)
            {
                step.curveAt = step.curveCount = 0;
                continue;
            }
            int known = 0;
            while (known < spans && from[static_cast<std::size_t>(known)] != step.curveAt)
                ++known;
            if (known == spans)
            {
                from[static_cast<std::size_t>(spans)] = step.curveAt;
                to[static_cast<std::size_t>(spans++)] = static_cast<std::uint16_t>(used);
                std::copy_n(s.curves.begin() + step.curveAt, step.curveCount, packed.begin() + used);
                used += step.curveCount;
            }
            step.curveAt = to[static_cast<std::size_t>(known)];
        }
        s.curves = packed;
        s.curveUsed = static_cast<std::uint16_t>(used);
    }

    // Pose une courbe sur `step`, un pas de `s` ; `points` hors de la reserve
    // de `s`. Elle remplace celle que le pas portait. Reserve pleine, meme
    // tassee : la courbe est coupee a la place qui reste (faux si aucune).
    inline bool putCurve(Sequence& s, Step& step, const std::uint8_t* points, int count) noexcept
    {
        step.curveAt = step.curveCount = 0;
        count = std::min(count, maxCurve);
        if (points == nullptr || count <= 0)
            return false;
        if (s.curveUsed + count > curveRoom)
            packCurves(s);
        count = std::min(count, curveRoom - static_cast<int>(s.curveUsed));
        if (count <= 0)
            return false;
        std::copy_n(points, count, s.curves.begin() + s.curveUsed);
        step.curveAt = s.curveUsed;
        step.curveCount = static_cast<std::uint16_t>(count);
        s.curveUsed = static_cast<std::uint16_t>(s.curveUsed + count);
        return true;
    }

    // Jeu de depart : 18 sequences de 16 pas, sans trig.
    inline bool blank(const Set& set) noexcept
    {
        for (const Sequence& s : set)
        {
            if (s.length != pageSteps || s.speed != speedDefault || !(s.next == Next{}))
                return false;
            for (const Step& step : s.steps)
                if (step.trig())
                    return false;
        }
        return true;
    }

    // Verrous du pad de pas tenu, pour les cases de la page (33.D.2) : publies
    // par le fil audio a chaque bloc.
    struct LockView
    {
        std::int8_t part = -1;    // partie du premier pad tenu sur un trig d'une partie ; -1 : aucun
        std::uint8_t refused = 0; // compte tournant des verrous refuses (plafond de maxLocks)
        std::uint32_t locked = 0; // bit i : params[i] est verrouille sur ce pas
        std::array<std::int16_t, maxLocks> params = Sequence::freeLocks();
        std::array<float, maxLocks> values{};

        friend bool operator==(const LockView&, const LockView&) = default;
    };

    // Ce que les pages `TRIG` et `SETUP` montrent (33.C.2) : publie par le fil
    // audio a chaque bloc. Pad de pas tenu sur un trig de la track affichee :
    // les valeurs de ce pas ; sinon celles des prochains trigs (Next), le
    // reste au depart d'un pas.
    struct TrigView
    {
        std::int8_t track = -1;  // track affichee, de 0 a 17 ; -1 : aucune page demandee
        std::int16_t step = -1;  // pas du premier pad tenu sur un trig, de 0 a 127 ; -1 : aucun
        std::uint8_t length = 0; // longueur de la sequence, de 1 a 128
        std::uint8_t speed = speedDefault;
        Step values{};

        friend bool operator==(const TrigView&, const TrigView&) = default;
    };

    // Place du reglage `param` dans la table des verrous de la sequence, prise
    // au besoin : une place libre, sinon une place qu'aucun pas n'utilise
    // plus. -1 : les maxLocks places portent d'autres reglages (plafond).
    inline int lockSlot(Sequence& s, int param) noexcept
    {
        if (param < 0 || param > std::numeric_limits<std::int16_t>::max())
            return -1;
        std::uint32_t used = 0;
        for (const Step& step : s.steps)
            used |= step.locked;
        int free = -1;
        for (int slot = 0; slot < maxLocks; ++slot)
        {
            const bool taken = (used >> slot & 1u) != 0 && s.lockParams[static_cast<std::size_t>(slot)] >= 0;
            if (taken && s.lockParams[static_cast<std::size_t>(slot)] == param)
                return slot;
            if (!taken && free < 0)
                free = slot;
        }
        if (free >= 0)
            s.lockParams[static_cast<std::size_t>(free)] = static_cast<std::int16_t>(param);
        return free;
    }

    // Verrouille `param` a `value` sur le pas `step` (de 0 a 127). Faux :
    // pas hors plage, ou plafond atteint ; rien ne change.
    inline bool setLock(Sequence& s, int step, int param, float value) noexcept
    {
        if (step < 0 || step >= maxSteps)
            return false;
        const int slot = lockSlot(s, param);
        if (slot < 0)
            return false;
        Step& target = s.steps[static_cast<std::size_t>(step)];
        target.locked |= 1u << slot;
        target.locks[static_cast<std::size_t>(slot)] = value;
        return true;
    }

    // Lecture des sequences sur la position de la clock du moteur (tics, 24
    // par noire). Du fil audio seulement, sans allocation.
    //
    // Transport : Start arme (les notes en cours sont relachees), le top qui
    // suit porte le pas 1. Stop relache les notes et garde la place ; Continue
    // arme la reprise, le top qui suit repart du pas ou la lecture s'est
    // arretee. Sans Start, rien ne joue.
    //
    // `Sink` : ce qui recoit les notes, le moteur (Synth) ou un faux de test :
    // noteOn(part, note, velocite de 0 a 1), noteOff(part, note),
    // pressure(part, note, valeur de 0 a 1) ; pour les verrous, param(part,
    // rang) rend la valeur de jeu et setParam(part, rang, valeur) la pose.
    // Tracks de la DT2 (33.G) : trackOn(track, note, velocite de 1 a 127),
    // trackOff(track, note), trackCc(track, cc, valeur de 0 a 127) pour un
    // verrou, trackFree(track, cc) quand le verrou cesse (mr-brain rend la
    // valeur de la track).
    class Sequencer
    {
    public:
        void load(const Set& set) noexcept { set_ = set; }
        const Set& set() const noexcept { return set_; }

        // Compte tournant des retouches (33.F) : chaque geste qui change une
        // sequence l'avance, load() non. L'hote le compare a sa marque pour
        // dire le pattern `UNSAVED`.
        std::uint32_t edits() const noexcept { return edits_; }

        bool running() const noexcept { return state_ == State::running; }

        template <class Sink>
        void start(Sink& sink) noexcept
        {
            release(sink);
            for (auto& rec : recs_)
                rec.track = -1;
            skip_ = noSkip();
            cursors_.fill(0);
            judged_.fill(false);
            passed_.fill(false);
            last_ = -1.0;
            frozen_ = 0.0;
            state_ = State::armed;
        }

        template <class Sink>
        void stop(Sink& sink, double position) noexcept
        {
            release(sink);
            if (state_ == State::running)
                frozen_ = position - origin_;
            state_ = State::stopped;
        }

        void resume() noexcept
        {
            if (state_ == State::stopped)
                state_ = State::armed;
        }

        // Un top de la clock, la position du moteur recalee : une lecture
        // armee part d'ici.
        void top(double position) noexcept
        {
            if (state_ != State::armed)
                return;
            origin_ = position - frozen_;
            state_ = State::running;
        }

        // Position du moteur du prochain evenement (pas ou relachement) ;
        // l'infini a l'arret.
        double next() const noexcept
        {
            if (state_ != State::running)
                return std::numeric_limits<double>::infinity();
            double tick = std::numeric_limits<double>::infinity();
            for (int track = 0; track < tracks; ++track)
                if (played(track))
                {
                    tick = std::fmin(tick, stepTick(track, cursors_[static_cast<std::size_t>(track)]));
                    if (repeats_[static_cast<std::size_t>(track)].on)
                        tick = std::fmin(tick, repeats_[static_cast<std::size_t>(track)].next);
                }
            for (int i = 0; i < offCount_; ++i)
                tick = std::fmin(tick, offs_[static_cast<std::size_t>(i)].tick);
            for (const Press& press : presses_)
                if (press.on)
                    tick = std::fmin(tick, press.next);
            return origin_ + tick;
        }

        // Joue ce qui est du a `position` : les relachements, puis les pas,
        // chaque track a sa vitesse (33.H). Une position qui a saute plusieurs
        // pas d'une track ne joue que le dernier.
        template <class Sink>
        void fire(Sink& sink, double position) noexcept
        {
            if (state_ != State::running)
                return;
            const double now = position - origin_ + slack;
            for (int i = 0; i < offCount_;)
            {
                const Off off = offs_[static_cast<std::size_t>(i)];
                if (off.tick > now)
                {
                    ++i;
                    continue;
                }
                noteOff(sink, off.track, off.note);
                offs_[static_cast<std::size_t>(i)] = offs_[static_cast<std::size_t>(--offCount_)];
            }
            last_ = now;
            for (int part = 0; part < numParts; ++part)
                glide(sink, part, now);
            for (int part = 0; part < numParts; ++part)
                advance(sink, trackOfPart(part), now);
            for (int track = 0; track < dtTracks; ++track)
                if (relayed(track))
                    advance(sink, track, now);
        }

        // Swing (slice 34.C), de swingMin a swingMax %, commun aux 18
        // sequences : les pas pairs (rang impair compte depuis le Start) sont
        // retardes. A 60 %, un pas pair tombe a 60 % de la paire de pas, soit
        // (60 - 50) / 50 = 0,2 pas de retard. Hors du fichier des sequences :
        // mr-brain l'envoie (swing de la MK2).
        void setSwing(int percent) noexcept { swing_ = std::clamp(percent, swingMin, swingMax); }
        int swing() const noexcept { return swing_; }

        // `FILL` (33.C) : tenu sur la MK2, il vaut pour toutes les sequences.
        void setFill(bool on) noexcept { fill_ = on; }
        // Mute d'une sequence (slice 33.J, MUTE + pad de mr-brain) : elle avance
        // en silence, conditions et tours comptes, et reprend a sa place. Ses
        // trigs ne posent ni notes ni verrous ; une note en cours finit a sa
        // duree, un retrig en cours s'arrete. Garde en memoire, hors du fichier.
        void setMute(int track, bool on) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0)
                return;
            muted_[static_cast<std::size_t>(shown)] = on;
            if (on)
                repeats_[static_cast<std::size_t>(shown)].on = false;
        }
        bool muted(int track) const noexcept
        {
            const int shown = shownTrack(track);
            return shown >= 0 && muted_[static_cast<std::size_t>(shown)];
        }
        bool fill() const noexcept { return fill_; }
        // Tirage des probabilites : graine posee par les tests.
        void seed(std::uint32_t value) noexcept { rng_ = value != 0 ? value : 1; }

        // --- Gestes des pads de pas (33.B, propositions 6 et 7) -----------------
        // `track` : de 0 a 17, les tracks 13 et 14 visent les parties
        // (shownTrack). `step` : de 0 a 127 dans la sequence. Hors plage, ou
        // au-dela de la longueur : sans effet.

        // Appui plus court que briefMs sur un pas deja pose : il est retire.
        static constexpr double briefMs = 250.0;

        // Page que mr-brain affiche : celle que page() decrit.
        void view(int track, int page) noexcept
        {
            if (shownTrack(track) < 0 || page < 0 || page >= maxPages)
                return;
            viewTrack_ = track;
            viewPage_ = page;
        }

        // Longueur en pages (slice 33.B, complement du 2026-12-30) : la
        // sequence de `track` s'arrete a la fin de la page `pages` (1 a 8),
        // soit pages x 16 pas. Une page gagnee est la copie de celle qui la
        // precede, sauf si elle porte deja un trig (des pas gardes d'un
        // raccourcissement) : raccourcir n'efface rien. Hors plage : sans effet.
        void setPages(int track, int pages) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0 || pages < 1 || pages > maxPages)
                return;
            Sequence& s = set_[static_cast<std::size_t>(shown)];
            for (int page = s.pages(); page < pages; ++page)
            {
                const auto first = s.steps.begin() + page * pageSteps;
                if (std::any_of(first, first + pageSteps, [](const Step& step) { return step.trig(); }))
                    continue;
                std::copy(first - pageSteps, first, first);
            }
            s.length = pages * pageSteps;
            ++edits_;
        }

        // Longueur au pas pres, de 1 a 128 (33.H, page `SETUP`). Les pages
        // gagnees sont remplies comme par setPages. Hors plage : sans effet.
        void setLength(int track, int steps) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0 || steps < 1 || steps > maxSteps)
                return;
            Sequence& s = set_[static_cast<std::size_t>(shown)];
            const int pages = (steps + pageSteps - 1) / pageSteps;
            if (pages > s.pages())
                setPages(track, pages);
            s.length = steps;
            ++edits_;
        }

        // Multiplicateur de vitesse de la track : rang de speedTicks, de 0
        // (1/8X) a 6 (2X). La track reste calee sur le Start : son pas en
        // cours est celui que la nouvelle vitesse aurait atteint.
        void setSpeed(int track, int speed) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0 || speed < 0 || speed >= speeds)
                return;
            set_[static_cast<std::size_t>(shown)].speed = static_cast<std::uint8_t>(speed);
            ++edits_;
            // Le rang du prochain pas est compte a l'ancienne vitesse : en
            // ralentissant il restait loin devant la lecture, et la track se
            // taisait jusqu'a ce qu'elle le rattrape (constat du 2026-12-31).
            // Il repart du pas qui suit la position, a la nouvelle vitesse.
            if (state_ == State::running && last_ >= 0.0)
            {
                const Sequence& s = set_[static_cast<std::size_t>(shown)];
                cursors_[static_cast<std::size_t>(shown)] = static_cast<std::int64_t>(std::floor(last_ / ticksOf(s))) + 1;
                repeats_[static_cast<std::size_t>(shown)].on = false;
                skip_[static_cast<std::size_t>(shown)] = -1;
            }
        }

        // --- Copier, vider, ecrire (slice 33.E) ---------------------------------
        // Gestes de mr-brain (sa 40.C). Hors plage : sans effet.

        // Le pas `from` de la sequence de `track` recopie sur le pas `to`,
        // tous deux dans la longueur.
        void copyStep(int track, int from, int to) noexcept
        {
            const Step* source = stepAt(track, from);
            Step* target = stepAt(track, to);
            if (source != nullptr && target != nullptr)
            {
                *target = *source;
                ++edits_;
            }
        }

        // La page `from` recopiee sur la page `to` (0 a 7). Une page cible
        // au-dela de la longueur l'allonge jusqu'a elle (setPages).
        void copyPage(int track, int from, int to) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0 || from < 0 || to < 0 || from >= maxPages || to >= maxPages || from == to)
                return;
            Sequence& s = set_[static_cast<std::size_t>(shown)];
            if (from >= s.pages())
                return;
            if (to >= s.pages())
                setPages(track, to + 1);
            std::copy_n(s.steps.begin() + from * pageSteps, pageSteps, s.steps.begin() + to * pageSteps);
            ++edits_;
        }

        // Decalage d'une page (slice 35) : les pas de la page `page` (0 a 7) qui
        // sont dans la longueur tournent d'un cran, a droite (`right`) ou a
        // gauche, en boucle ; chaque pas garde tout ce qu'il porte. Une note en
        // cours finit a sa duree, rien n'est rejoue. Page au-dela de la
        // longueur, ou un seul pas dans la longueur : sans effet.
        void shiftPage(int track, int page, bool right) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0 || page < 0 || page >= maxPages)
                return;
            Sequence& s = set_[static_cast<std::size_t>(shown)];
            const int count = std::min(pageSteps, static_cast<int>(length(s)) - page * pageSteps);
            if (count < 2)
                return;
            const auto first = s.steps.begin() + page * pageSteps;
            std::rotate(first, right ? first + count - 1 : first + 1, first + count);
            ++edits_;
        }

        // La sequence entiere de `from` (pas et longueur) recopiee sur `to`.
        void copyTrack(int from, int to) noexcept
        {
            const int source = shownTrack(from), target = shownTrack(to);
            if (source >= 0 && target >= 0 && source != target)
            {
                set_[static_cast<std::size_t>(target)] = set_[static_cast<std::size_t>(source)];
                ++edits_;
            }
        }

        // Vider. `scope` : clearStep (le pas `index`, de 0 a 127), clearPage
        // (la page `index`, de 0 a 7), clearAll (tous les pas, pages masquees
        // comprises ; la longueur reste).
        // clearLocks (33.D, proposition 15) : le pas `index` perd ses verrous
        // et garde son trig ; sans verrou, il est vide.
        static constexpr int clearStep = 0, clearPage = 1, clearAll = 2, clearLocks = 3;
        void clear(int track, int scope, int index) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0 || index < 0)
                return;
            Sequence& s = set_[static_cast<std::size_t>(shown)];
            ++edits_;
            if (scope == clearLocks && index < maxSteps && s.steps[static_cast<std::size_t>(index)].locked != 0)
                s.steps[static_cast<std::size_t>(index)].locked = 0;
            else if ((scope == clearStep || scope == clearLocks) && index < maxSteps)
                s.steps[static_cast<std::size_t>(index)] = Step{};
            else if (scope == clearPage && index < maxPages)
                std::fill_n(s.steps.begin() + index * pageSteps, pageSteps, Step{});
            else if (scope == clearAll)
                s.steps.fill(Step{});
        }

        // Une note ecrite sur le pas `step` (de 0 a 127, meme au-dela de la
        // longueur) : copie d'un `ARPG` ou d'une `ASEQ` figes par mr-brain.
        // Pas vide : `velocity` (1 a 127) et la duree, `quarters` quarts de pas
        // (1 a 127), sont poses avec la note. Pas deja ecrit : la note s'ajoute
        // a l'accord, jusqu'a maxNotes ; au-dela, ou deja presente : ignoree.
        void write(int track, int step, int velocity, int quarters, int note) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0 || step < 0 || step >= maxSteps || note < 0 || note > 127)
                return;
            Step& target = set_[static_cast<std::size_t>(shown)].steps[static_cast<std::size_t>(step)];
            if (!target.trig())
            {
                target = Step{};
                target.velocity = static_cast<std::uint8_t>(velocity < 1 ? 1 : velocity > 127 ? 127 : velocity);
                target.length = static_cast<float>(quarters < 1 ? 1 : quarters) / 4.0f;
            }
            else if (target.count >= maxNotes || std::find(target.notes.begin(), target.notes.begin() + target.count, note) != target.notes.begin() + target.count)
                return;
            target.notes[target.count++] = static_cast<std::uint8_t>(note);
            ++edits_;
        }

        // --- Verrous (33.D) ------------------------------------------------------
        // Verrouille le reglage `param` (rang de la table des parametres, que
        // l'appelant a verifie verrouillable) a `value` sur un pas pose d'une
        // partie ; sur une track de la DT2 (33.G), `param` est un numero de CC
        // et `value` sa valeur, de 0 a 127. Faux : pas sans trig ou au-dela de
        // la longueur, CC hors plage, plafond de maxLocks reglages atteint.
        bool lock(int track, int step, int param, float value) noexcept
        {
            const int shown = shownTrack(track);
            Step* target = stepAt(track, step);
            if (shown < 0 || target == nullptr || !target->trig())
                return false;
            if (shown < dtTracks && (param < 0 || param > 127 || value < 0.0f || value > 127.0f))
                return false;
            if (!setLock(set_[static_cast<std::size_t>(shown)], step, param, value))
                return false;
            ++edits_;
            return true;
        }

        // Pad de pas tenu + encodeur (33.D.2) : le reglage est verrouille sur
        // chaque pad tenu d'une partie qui porte un trig. Le pas reste pose
        // au relache, meme bref. Plafond atteint : le refus est compte.
        // `track` < 0 : les pads tenus des parties, `param` = rang du reglage.
        // `track` de 0 a 15 (33.G) : les pads tenus de cette track de la DT2,
        // `param` = numero de CC, `value` de 0 a 127.
        void lockHeld(int track, int param, float value) noexcept
        {
            if (track >= dtTracks || (track >= 0 && (param < 0 || param > 127 || value < 0.0f || value > 127.0f)))
                return;
            for (auto& hold : holds_)
            {
                if (track < 0 ? hold.track < dtTracks : hold.track != track)
                    continue;
                Step* target = stepAt(hold.track, hold.step);
                if (target == nullptr || !target->trig())
                    continue;
                if (setLock(set_[static_cast<std::size_t>(hold.track)], hold.step, param, value))
                {
                    hold.fresh = true;
                    ++edits_;
                }
                else
                    ++refused_;
            }
        }

        // --- Pages `TRIG` et `SETUP` (33.C.2) --------------------------------------
        // Une case tournee de `notches` crans sur la track affichee (view).
        //  - field::steps, field::speed : longueur au pas pres et vitesse de la
        //    track, bornees.
        //  - les autres, pad de pas tenu sur un trig de cette track : la valeur
        //    de chaque pas tenu, qui reste pose au relache, meme bref. `note`
        //    transpose l'accord entier ; `retrig` : un cran vers le haut le met
        //    en service, vers le bas le coupe.
        //  - sans pad tenu : la valeur des prochains trigs (Next) pour length,
        //    prob, retrig, fade, retrigLength et rate ; rien pour les autres.
        void turnTrig(int what, int notches) noexcept
        {
            const int shown = shownTrack(viewTrack_);
            if (shown < 0 || notches == 0 || what < 0 || what > field::pages)
                return;
            Sequence& s = set_[static_cast<std::size_t>(shown)];
            if (what == field::pages)
            {
                const int now = static_cast<int>(length(s));
                const int page = notches > 0 ? now / pageSteps : (now + pageSteps - 1) / pageSteps;
                const int steps = std::clamp((page + notches) * pageSteps, pageSteps, maxSteps);
                if (steps != s.length)
                    setLength(viewTrack_, steps);
                return;
            }
            if (what == field::steps)
            {
                const int steps = std::clamp(static_cast<int>(length(s)) + notches, 1, maxSteps);
                if (steps != s.length)
                    setLength(viewTrack_, steps);
                return;
            }
            if (what == field::speed)
            {
                const int speed = std::clamp(static_cast<int>(s.speed < speeds ? s.speed : speedDefault) + notches, 0, speeds - 1);
                if (speed != s.speed)
                    setSpeed(viewTrack_, speed);
                return;
            }
            bool held = false;
            for (auto& hold : holds_)
            {
                if (hold.track != shown)
                    continue;
                Step* target = stepAt(hold.track, hold.step);
                if (target == nullptr || !target->trig())
                    continue;
                held = true;
                hold.fresh = true;
                if (turnStep(*target, what, notches))
                    ++edits_;
            }
            if (held || what == field::note || what == field::velocity || what == field::fill || what == field::cond || what == field::micro)
                return;
            Step probe;
            probe.length = s.next.length;
            probe.prob = s.next.prob;
            probe.retrig = s.next.retrig;
            probe.retrigRate = s.next.retrigRate;
            probe.retrigFade = s.next.retrigFade;
            probe.retrigLength = s.next.retrigLength;
            if (turnStep(probe, what, notches))
            {
                s.next = {probe.length, probe.prob, probe.retrig, probe.retrigRate, probe.retrigFade, probe.retrigLength};
                ++edits_;
            }
        }

        // Ce que les pages montrent : voir TrigView.
        TrigView trig() const noexcept
        {
            TrigView out;
            const int shown = shownTrack(viewTrack_);
            if (shown < 0)
                return out;
            const Sequence& s = set_[static_cast<std::size_t>(shown)];
            out.track = static_cast<std::int8_t>(viewTrack_);
            out.length = static_cast<std::uint8_t>(length(s));
            out.speed = s.speed < speeds ? s.speed : static_cast<std::uint8_t>(speedDefault);
            out.values.length = s.next.length;
            out.values.prob = s.next.prob;
            out.values.retrig = s.next.retrig;
            out.values.retrigRate = s.next.retrigRate;
            out.values.retrigFade = s.next.retrigFade;
            out.values.retrigLength = s.next.retrigLength;
            for (const auto& hold : holds_)
            {
                if (hold.track != shown || hold.step < 0 || hold.step >= length(s) || !s.steps[static_cast<std::size_t>(hold.step)].trig())
                    continue;
                out.step = static_cast<std::int16_t>(hold.step);
                out.values = s.steps[static_cast<std::size_t>(hold.step)];
                break;
            }
            return out;
        }

        // Note frappee au clavier, pad de pas tenu (NAVIGATE tenu sur la MK2,
        // proposition 8 et question 4 de la slice 33, arbitre le 2026-12-31) :
        // `replace`, la premiere note du geste, remplace les notes du pas ;
        // les suivantes s'ajoutent a l'accord, jusqu'a maxNotes (au-dela, ou
        // deja presente : ignoree). Pas sans trig ou hors longueur : rien.
        void setNote(int track, int step, int note, bool replace) noexcept
        {
            Step* target = stepAt(track, step);
            if (target == nullptr || !target->trig() || note < 0 || note > 127)
                return;
            if (Hold* hold = holdOf(shownTrack(track), step))
                hold->fresh = true;
            const auto end = target->notes.begin() + target->count;
            if (replace)
            {
                target->notes = {};
                target->count = 0;
            }
            else if (target->count >= maxNotes || std::find(target->notes.begin(), end, note) != end)
                return;
            target->notes[target->count++] = static_cast<std::uint8_t>(note);
            ++edits_;
        }

        // Ce que les cases de la page montrent pad tenu.
        LockView locks() const noexcept
        {
            LockView out;
            out.refused = refused_;
            for (const auto& hold : holds_)
            {
                if (hold.track < dtTracks)
                    continue;
                const Sequence& s = set_[static_cast<std::size_t>(hold.track)];
                if (hold.step >= length(s) || !s.steps[static_cast<std::size_t>(hold.step)].trig())
                    continue;
                const Step& step = s.steps[static_cast<std::size_t>(hold.step)];
                out.part = static_cast<std::int8_t>(hold.track - dtTracks);
                out.locked = step.locked;
                out.params = s.lockParams;
                out.values = step.locks;
                break;
            }
            return out;
        }

        // Un reglage change en jeu (encodeur, hors pad tenu) pendant qu'un
        // verrou le tient : la valeur de jeu est gardee pour le trig suivant,
        // le verrou continue de s'entendre. Vrai : l'appelant ne pose rien.
        bool retouch(int part, int param, float value) noexcept
        {
            if (part < 0 || part >= numParts)
                return false;
            Held& held = held_[static_cast<std::size_t>(trackOfPart(part))];
            for (int i = 0; i < held.count; ++i)
                if (held.locks[static_cast<std::size_t>(i)].param == param)
                {
                    held.locks[static_cast<std::size_t>(i)].saved = value;
                    return true;
                }
            return false;
        }

        // Un patch vient d'etre charge dans la partie : les valeurs de jeu
        // gardees sont celles de l'ancien patch, elles ne sont pas rendues.
        void forget(int part) noexcept
        {
            if (part >= 0 && part < numParts)
                held_[static_cast<std::size_t>(trackOfPart(part))].count = 0;
        }

        // Pad frappe. Pas vide : un trig est pose, `velocity` (1 a 127) = la
        // force de la frappe, `note` = la derniere note jouee sur la track
        // (mr-brain la connait), pression 0 ; duree, probabilite et retrig :
        // les valeurs des prochains trigs de la track (Next, 33.C.2). Pas
        // pose : il reste, le relachement dira s'il est retire.
        void press(int track, int step, int velocity, int note, double timeMs) noexcept
        {
            Step* target = stepAt(track, step);
            if (target == nullptr)
                return;
            const bool fresh = !target->trig();
            if (fresh)
            {
                *target = Step{};
                const Next& next = set_[static_cast<std::size_t>(shownTrack(track))].next;
                target->length = next.length;
                target->prob = next.prob;
                target->retrig = next.retrig;
                target->retrigRate = next.retrigRate;
                target->retrigFade = next.retrigFade;
                target->retrigLength = next.retrigLength;
                target->notes[0] = static_cast<std::uint8_t>(note < 0 ? 0 : note > 127 ? 127 : note);
                target->count = 1;
                target->velocity = static_cast<std::uint8_t>(velocity < 1 ? 1 : velocity > 127 ? 127 : velocity);
                ++edits_;
            }
            Hold* hold = holdOf(shownTrack(track), step);
            if (hold == nullptr)
                hold = holdOf(-1, 0); // une place libre
            if (hold != nullptr)
                *hold = {shownTrack(track), step, fresh, timeMs};
        }

        // Pad tenu, appuye plus fort : passe briefMs, la pression la plus
        // forte est gardee dans `AT`. Avant, c'est encore la frappe.
        void pressure(int track, int step, int value, double timeMs) noexcept
        {
            Step* target = stepAt(track, step);
            const Hold* hold = holdOf(shownTrack(track), step);
            if (target == nullptr || hold == nullptr || !target->trig() || timeMs - hold->sinceMs < briefMs)
                return;
            const int kept = value < 0 ? 0 : value > 127 ? 127 : value;
            if (target->curveCount != 0) // 34.A : le pad de pas n'ecrit que `AT`, la courbe s'efface
            {
                target->curveAt = target->curveCount = 0;
                ++edits_;
            }
            if (kept > target->pressure)
            {
                target->pressure = static_cast<std::uint8_t>(kept);
                ++edits_;
            }
        }

        // Pad relache. Appui bref sur un pas qui etait deja pose : retire.
        void release(int track, int step, double timeMs) noexcept
        {
            Hold* hold = holdOf(shownTrack(track), step);
            if (hold == nullptr)
                return;
            Step* target = stepAt(track, step);
            if (target != nullptr && !hold->fresh && timeMs - hold->sinceMs < briefMs)
            {
                *target = Step{};
                ++edits_;
            }
            hold->track = -1;
        }

        // --- Enregistrement en direct (slice 34.B) -------------------------------
        // Note jouee au clavier de la MK2, REC arme en mode `SEQ` ; `position`
        // = la position du moteur a sa reception. Le trig va au pas le plus
        // proche, micro-decalage a 0 (le swing rendra le balancement, 34.C).
        // Pas deja pose : notes, velocite, duree et pression sont remplacees,
        // ses verrous, sa condition, sa probabilite et son `FILL` restent. Les
        // notes jouees sur le meme pas dans le meme tour forment un accord,
        // maxNotes au plus (au-dela : jouee, pas ecrite). Le trig ecrit ne
        // joue qu'au tour suivant : la note sonne deja par le clavier.
        // Lecture arretee : rien.
        void recOn(int track, int note, int velocity, double position) noexcept
        {
            const int shown = shownTrack(track);
            if (state_ != State::running || shown < 0 || note < 0 || note > 127)
                return;
            Sequence& s = set_[static_cast<std::size_t>(shown)];
            const double now = position - origin_;
            // Le pas dont l'instant de lecture, swing compris, est le plus proche (34.C).
            const double steps = now / ticksOf(s);
            const auto base = static_cast<std::int64_t>(std::floor(steps));
            std::int64_t ordinal = std::max<std::int64_t>(0, base + 1);
            for (std::int64_t near = base; near >= base - 1 && near >= 0; --near)
                if (std::fabs(steps - (static_cast<double>(near) + swingOf(near))) < std::fabs(steps - (static_cast<double>(ordinal) + swingOf(ordinal))))
                    ordinal = near;
            Step& target = s.steps[static_cast<std::size_t>(ordinal % length(s))];
            bool chord = false;
            for (const auto& rec : recs_)
                chord = chord || (rec.track == shown && rec.ordinal == ordinal);
            if (chord)
            {
                const auto end = target.notes.begin() + target.count;
                if (target.count >= maxNotes || std::find(target.notes.begin(), end, note) != end)
                    return;
                target.notes[target.count++] = static_cast<std::uint8_t>(note);
            }
            else
            {
                if (!target.trig())
                {
                    target = Step{};
                    target.prob = s.next.prob;
                    target.retrig = s.next.retrig;
                    target.retrigRate = s.next.retrigRate;
                    target.retrigFade = s.next.retrigFade;
                    target.retrigLength = s.next.retrigLength;
                }
                target.notes = {};
                target.notes[0] = static_cast<std::uint8_t>(note);
                target.count = 1;
                target.velocity = static_cast<std::uint8_t>(velocity < 1 ? 1 : velocity > 127 ? 127 : velocity);
                target.pressure = 0;
                target.curveAt = target.curveCount = 0;
                target.micro = 0;
                target.length = s.next.length; // jusqu'au relache, qui pose la duree tenue
            }
            ++edits_;
            skip_[static_cast<std::size_t>(shown)] = ordinal;
            for (auto& rec : recs_)
                if (rec.track < 0)
                {
                    rec.track = shown;
                    rec.note = note;
                    rec.ordinal = ordinal;
                    rec.start = now;
                    rec.held = true;
                    rec.points = 0;
                    break;
                }
        }

        // Pression d'une note tenue en enregistrement (34.A) : un point par
        // quart de pas depuis la frappe, la plus forte pression recue dans le
        // quart ; un quart sans message garde la valeur d'avant. Les notes
        // d'un accord partagent la courbe du pas. Posee sur le trig au relache.
        void recPressure(int track, int note, int value, double position) noexcept
        {
            const int shown = shownTrack(track);
            if (state_ != State::running || shown < 0)
                return;
            const Rec* mine = nullptr;
            for (const auto& rec : recs_)
                if (rec.track == shown && rec.note == note && rec.held)
                    mine = &rec;
            if (mine == nullptr)
                return;
            Rec* lead = leader(shown, mine->ordinal);
            const double steps = (position - origin_ - lead->start) / ticksOf(set_[static_cast<std::size_t>(shown)]);
            const int at = static_cast<int>(std::floor(std::fmax(steps, 0.0) * curvePerStep));
            if (at >= maxCurve)
                return;
            const auto kept = static_cast<std::uint8_t>(value < 0 ? 0 : value > 127 ? 127 : value);
            const std::uint8_t before = lead->points > 0 ? lead->curve[static_cast<std::size_t>(lead->points - 1)] : std::uint8_t{0};
            while (lead->points < at)
                lead->curve[static_cast<std::size_t>(lead->points++)] = before;
            if (lead->points == at)
                lead->curve[static_cast<std::size_t>(lead->points++)] = kept;
            else if (kept > lead->curve[static_cast<std::size_t>(at)])
                lead->curve[static_cast<std::size_t>(at)] = kept;
        }

        // La note jouee en enregistrement est relachee : `LEN` du trig prend le
        // cran le plus proche de la duree tenue, comptee en pas de la track et
        // plafonnee a la longueur de la sequence. Accord : la plus longue des
        // durees tenues.
        void recOff(int track, int note, double position) noexcept
        {
            const int shown = shownTrack(track);
            Rec* mine = nullptr;
            for (auto& rec : recs_)
                if (rec.track == shown && rec.note == note && rec.held && shown >= 0)
                    mine = &rec;
            if (mine == nullptr)
                return;
            mine->held = false;
            bool first = true, pending = false; // premier relache du groupe ; une note du groupe encore tenue
            for (const auto& rec : recs_)
                if (rec.track == shown && rec.ordinal == mine->ordinal && &rec != mine)
                {
                    first = first && rec.held;
                    pending = pending || rec.held;
                }
            Sequence& s = set_[static_cast<std::size_t>(shown)];
            Step& target = s.steps[static_cast<std::size_t>(mine->ordinal % length(s))];
            if (state_ == State::running && target.trig())
            {
                const double steps = (position - origin_ - mine->start) / ticksOf(s);
                const float capped = static_cast<float>(std::fmin(std::fmax(steps, 0.0), static_cast<double>(length(s))));
                const float notch = lengthAt(lengthRank(capped));
                if (first || notch > target.length)
                {
                    target.length = notch;
                    ++edits_;
                }
            }
            if (!pending)
            {
                const auto ordinal = mine->ordinal;
                // 34.A : la courbe du groupe, tenue jusqu'a la fin de la note. Sans
                // pression recue, ou toute a zero : pas de courbe.
                Rec* lead = leader(shown, ordinal);
                if (state_ == State::running && target.trig() && std::any_of(lead->curve.begin(), lead->curve.begin() + lead->points, [](std::uint8_t v) { return v != 0; }))
                {
                    const int count = std::clamp(static_cast<int>(std::lround(static_cast<double>(target.length) * curvePerStep)), 1, maxCurve);
                    const std::uint8_t last = lead->curve[static_cast<std::size_t>(lead->points - 1)];
                    while (lead->points < count)
                        lead->curve[static_cast<std::size_t>(lead->points++)] = last;
                    putCurve(s, target, lead->curve.data(), count);
                    ++edits_;
                }
                for (auto& rec : recs_)
                    if (rec.track == shown && rec.ordinal == ordinal)
                        rec.track = -1;
            }
        }

        // Pas en cours de la sequence d'une track, de 0 a sa longueur - 1 ;
        // -1 a l'arret ou avant le premier pas.
        int playing(int track) const noexcept
        {
            if (state_ != State::running || last_ < 0.0 || track < 0 || track >= tracks)
                return -1;
            const Sequence& s = set_[static_cast<std::size_t>(track)];
            return static_cast<int>(static_cast<std::int64_t>(std::floor(last_ / ticksOf(s))) % length(s));
        }

        // Pas que la sequence d'une track jouera au prochain passage, de 0 a
        // sa longueur - 1 ; -1 a l'arret.
        int head(int track) const noexcept
        {
            if (state_ != State::running || track < 0 || track >= tracks)
                return -1;
            return static_cast<int>(cursors_[static_cast<std::size_t>(track)] % length(set_[static_cast<std::size_t>(track)]));
        }

        // La page affichee, pour les LED : etat de ses 16 pas, longueur, pas en cours.
        PageView page() const noexcept
        {
            PageView out;
            const int shown = shownTrack(viewTrack_);
            if (shown < 0)
                return out;
            const Sequence& s = set_[static_cast<std::size_t>(shown)];
            out.track = static_cast<std::int8_t>(viewTrack_);
            out.page = static_cast<std::int8_t>(viewPage_);
            out.length = static_cast<std::uint8_t>(length(s));
            out.head = static_cast<std::int8_t>(playing(shown));
            for (int i = 0; i < pageSteps; ++i)
            {
                const int step = viewPage_ * pageSteps + i;
                out.steps[static_cast<std::size_t>(i)] = step >= length(s) ? stepBeyond : !s.steps[static_cast<std::size_t>(step)].trig() ? stepEmpty : s.steps[static_cast<std::size_t>(step)].locked != 0 ? stepLocked : stepTrig;
            }
            return out;
        }

    private:
        enum class State { stopped, armed, running };
        struct Off
        {
            int track = 0; // rang de la sequence : 0 a 15 la DT2, 16 et 17 les parties
            int note = 0;
            double tick = 0.0; // depuis le pas 1
        };
        // Un pad de pas tenu.
        struct Hold
        {
            int track = -1;        // sequence visee ; -1 : place libre
            int step = 0;
            bool fresh = false;    // le trig vient d'etre pose par cet appui
            double sinceMs = 0.0;
        };
        // Une note jouee en enregistrement (34.B), gardee jusqu'au relache de
        // toutes les notes posees sur le meme pas dans le meme tour.
        struct Rec
        {
            int track = -1;           // sequence visee ; -1 : place libre
            int note = 0;
            std::int64_t ordinal = 0; // rang du pas vise, compte depuis le Start
            double start = 0.0;       // tics depuis le pas 1 a la frappe
            bool held = false;
            int points = 0;           // 34.A : points de pression recus (le premier du groupe les garde)
            std::array<std::uint8_t, maxCurve> curve{};
        };
        // La premiere note jouee du groupe (meme pas, meme tour) : elle porte sa courbe.
        Rec* leader(int track, std::int64_t ordinal) noexcept
        {
            for (auto& rec : recs_)
                if (rec.track == track && rec.ordinal == ordinal)
                    return &rec;
            return nullptr;
        }
        // Courbe de pression en cours de lecture sur une partie (34.A).
        struct Press
        {
            bool on = false;
            std::int64_t ordinal = 0;                    // le pas qui la porte
            double start = 0.0, next = 0.0, end = 0.0;   // tics depuis le pas 1
        };
        static constexpr int maxOffs = 64; // 2 parties et 13 tracks de la DT2
        // Verrous en cours d'une partie : le reglage et sa valeur de jeu.
        struct Held
        {
            struct Lock
            {
                int param = -1;
                float saved = 0.0f;
            };
            std::array<Lock, maxLocks> locks{};
            int count = 0;
        };

        Step* stepAt(int track, int step) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0 || step < 0 || step >= length(set_[static_cast<std::size_t>(shown)]))
                return nullptr;
            return &set_[static_cast<std::size_t>(shown)].steps[static_cast<std::size_t>(step)];
        }

        // Le pad tenu de ce pas ; track -1 : une place libre. Rien : nullptr.
        Hold* holdOf(int track, int step) noexcept
        {
            for (auto& hold : holds_)
                if (hold.track == track && (track < 0 || hold.step == step))
                    return &hold;
            return nullptr;
        }
        static constexpr double slack = 1.0e-6; // arrondi de la position, en tics

        // Une case de la page `TRIG` tournee sur un pas. Vrai : le pas a change.
        static bool turnStep(Step& t, int what, int n) noexcept
        {
            const auto moved = [n](int now, int low, int high) { return std::clamp(now + n, low, high); };
            const Step before = t;
            switch (what)
            {
                case field::note:
                {
                    int low = 127, high = 0;
                    for (int i = 0; i < t.count; ++i)
                    {
                        low = std::min<int>(low, t.notes[static_cast<std::size_t>(i)]);
                        high = std::max<int>(high, t.notes[static_cast<std::size_t>(i)]);
                    }
                    const int shift = std::clamp(n, -low, 127 - high); // l'accord reste entier
                    for (int i = 0; i < t.count; ++i)
                        t.notes[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(t.notes[static_cast<std::size_t>(i)] + shift);
                    break;
                }
                case field::velocity:     t.velocity = static_cast<std::uint8_t>(moved(t.velocity, 1, 127)); break;
                case field::length:       t.length = lengthAt(moved(lengthRank(t.length), 0, lengthNotches - 1)); break;
                case field::prob:         t.prob = static_cast<std::uint8_t>(moved(t.prob, 0, 100)); break;
                case field::fill:         t.fill = static_cast<std::uint8_t>(moved(t.fill, fillNone, fillOff)); break;
                case field::cond:         t.cond = static_cast<std::uint8_t>(moved(t.cond, condNone, conds - 1)); break;
                case field::retrig:       t.retrig = n > 0 ? 1 : 0; break;
                case field::fade:         t.retrigFade = static_cast<std::int8_t>(moved(t.retrigFade, -64, 64)); break;
                case field::retrigLength: t.retrigLength = lengthAt(moved(lengthRank(t.retrigLength), 0, lengthNotches - 1)); break;
                case field::rate:         t.retrigRate = static_cast<std::uint8_t>(moved(t.retrigRate < retrigRates ? t.retrigRate : retrigRateDefault, 0, retrigRates - 1)); break;
                case field::micro:        t.micro = static_cast<std::int8_t>(moved(t.micro, -microMax, microMax)); break;
                default:                  return false;
            }
            return !(t == before);
        }

        static std::int64_t length(const Sequence& s) noexcept { return s.length < 1 ? 1 : s.length > maxSteps ? maxSteps : s.length; }
        static int ticksOf(const Sequence& s) noexcept { return speedTicks[s.speed < speeds ? s.speed : speedDefault]; }
        // Sequences jouees : les parties, et les tracks de la DT2 relayees.
        static bool played(int track) noexcept { return track >= dtTracks || relayed(track); }

        // Tic (depuis le pas 1) du pas de rang `ordinal` de la track, compte
        // depuis le Start, micro-decalage compris (33.C).
        double stepTick(int track, std::int64_t ordinal) const noexcept
        {
            const Sequence& s = set_[static_cast<std::size_t>(track)];
            const int micro = s.steps[static_cast<std::size_t>(ordinal % length(s))].micro;
            const int kept = micro < -microMax ? -microMax : micro > microMax ? microMax : micro;
            return (static_cast<double>(ordinal) + kept / 24.0 + swingOf(ordinal)) * ticksOf(s);
        }
        // Retard du swing (34.C), en pas : les pas de rang impair seulement.
        double swingOf(std::int64_t ordinal) const noexcept { return ordinal % 2 != 0 ? (swing_ - swingMin) / 50.0 : 0.0; }

        // Valeur de la courbe d'un pas a `quarters` quarts de pas de son debut :
        // en ligne droite entre deux points, le dernier tenu ensuite.
        static float curveValue(const std::uint8_t* points, int count, double quarters) noexcept
        {
            const double at = std::fmin(std::fmax(quarters, 0.0), static_cast<double>(count - 1));
            const int low = static_cast<int>(at);
            const int high = std::min(low + 1, count - 1);
            const double mix = at - low;
            return static_cast<float>((points[low] * (1.0 - mix) + points[high] * mix) / 127.0);
        }

        // Rejoue la courbe de pression en cours d'une partie : une valeur tous
        // les seiziemes de pas, pour chaque note du trig.
        template <class Sink>
        void glide(Sink& sink, int part, double now) noexcept
        {
            Press& press = presses_[static_cast<std::size_t>(part)];
            const Sequence& s = set_[static_cast<std::size_t>(trackOfPart(part))];
            while (press.on && press.next <= now)
            {
                const Step& step = s.steps[static_cast<std::size_t>(press.ordinal % length(s))];
                const std::uint8_t* points = curveOf(s, step);
                if (points == nullptr || !step.trig() || press.next >= press.end)
                {
                    press.on = false;
                    break;
                }
                const float value = curveValue(points, step.curveCount, (press.next - press.start) / ticksOf(s) * curvePerStep);
                for (int n = 0; n < step.count && n < maxNotes; ++n)
                    sink.pressure(part, step.notes[static_cast<std::size_t>(n)] & 0x7f, value);
                press.next += ticksOf(s) / 16.0;
            }
        }

        // Un trig d'une partie vient de jouer a `at` : sa courbe part, celle
        // du trig d'avant cesse. Le premier point est deja parti avec la note.
        void startCurve(int track, const Sequence& s, const Step& step, std::int64_t ordinal, double at) noexcept
        {
            if (track < dtTracks)
                return;
            Press& press = presses_[static_cast<std::size_t>(track - dtTracks)];
            press.on = curveOf(s, step) != nullptr;
            if (!press.on)
                return;
            const float held = step.length < minLength ? minLength : step.length > maxLength ? maxLength : step.length;
            press.ordinal = ordinal;
            press.start = at;
            press.next = at + ticksOf(s) / 16.0;
            press.end = at + std::fmin(static_cast<double>(held), static_cast<double>(step.curveCount) / curvePerStep) * ticksOf(s);
        }

        // Le trig joue-t-il a ce tour (33.C) : condition, `FILL`, probabilite.
        // PRE et /PRE lisent le dernier resultat de la track sans le
        // remplacer ; NEI celui de la track d'avant (la partie 1 pour la
        // partie 2, la track 16 pour la partie 1), faux si elle n'a rien
        // evalue. LST n'est jamais vrai : l'app ne sait pas qu'un pattern
        // va changer.
        bool passes(int track, const Sequence& s, const Step& step, std::int64_t ordinal) noexcept
        {
            const auto self = static_cast<std::size_t>(track);
            const std::int64_t loop = ordinal / length(s);
            bool result = true, counted = false;
            int a = 0, b = 0;
            bool negated = false;
            if (step.cond == condPre || step.cond == condNotPre)
                result = (judged_[self] && passed_[self]) == (step.cond == condPre);
            else if (step.cond == condNei || step.cond == condNotNei)
            {
                const bool neighbour = track > 0 && judged_[self - 1] && passed_[self - 1];
                result = neighbour == (step.cond == condNei);
                counted = true;
            }
            else if (step.cond >= condFirst && step.cond <= condNotLast)
            {
                const bool truth = step.cond <= condNotFirst && loop == 0;
                result = truth == (step.cond == condFirst || step.cond == condLast);
                counted = true;
            }
            else if (ratioOf(step.cond, a, b, negated))
            {
                result = (loop % b == a - 1) != negated;
                counted = true;
            }
            if (step.fill == fillOn || step.fill == fillOff)
            {
                result = result && fill_ == (step.fill == fillOn);
                counted = true;
            }
            if (step.prob < 100)
            {
                rng_ ^= rng_ << 13;
                rng_ ^= rng_ >> 17;
                rng_ ^= rng_ << 5;
                result = result && rng_ % 100u < step.prob;
                counted = true;
            }
            if (counted)
            {
                judged_[self] = true;
                passed_[self] = result;
            }
            return result;
        }

        // Les pas de la track dus a `now` : le dernier seulement apres un saut.
        template <class Sink>
        void advance(Sink& sink, int track, double now) noexcept
        {
            std::int64_t& cursor = cursors_[static_cast<std::size_t>(track)];
            const auto reached = static_cast<std::int64_t>(std::floor(now / ticksOf(set_[static_cast<std::size_t>(track)])));
            if (cursor < reached)
                cursor = reached;
            // Les repetitions du retrig en cours, avant le pas qui l'arrete.
            Repeat& repeat = repeats_[static_cast<std::size_t>(track)];
            while (repeat.on && repeat.next <= now && repeat.next < stepTick(track, cursor) + slack)
            {
                const Sequence& s = set_[static_cast<std::size_t>(track)];
                const Step& step = s.steps[static_cast<std::size_t>(repeat.ordinal % length(s))];
                if (!step.trig() || repeat.next >= repeat.end)
                {
                    repeat.on = false;
                    break;
                }
                // Fondu de velocite sur la duree du retrig : -64 sort jusqu'a 0, 64 entre depuis 0.
                const double span = repeat.end - repeat.start;
                const double along = span > 0.0 && span < 1.0e8 ? (repeat.next - repeat.start) / span : 0.0;
                const double fade = repeat.fade / 64.0;
                const double gain = fade < 0.0 ? 1.0 + fade * along : 1.0 - fade * (1.0 - along);
                const int velocity = static_cast<int>(step.velocity * gain + 0.5);
                notes(sink, track, s, step, velocity < 1 ? 1 : velocity > 127 ? 127 : velocity, repeat.next);
                repeat.next += repeat.interval;
            }
            while (stepTick(track, cursor) <= now)
                play(sink, track, cursor++);
        }

        template <class Sink>
        void release(Sink& sink) noexcept
        {
            for (int i = 0; i < offCount_; ++i)
                noteOff(sink, offs_[static_cast<std::size_t>(i)].track, offs_[static_cast<std::size_t>(i)].note);
            offCount_ = 0;
            for (auto& repeat : repeats_)
                repeat.on = false;
            for (auto& press : presses_)
                press.on = false;
            // Les verrous en cours rendent leur valeur de jeu.
            for (int track = 0; track < tracks; ++track)
            {
                Held& held = held_[static_cast<std::size_t>(track)];
                for (int i = 0; i < held.count; ++i)
                    unlock(sink, track, held.locks[static_cast<std::size_t>(i)]);
                held.count = 0;
            }
        }

        template <class Sink>
        static void noteOff(Sink& sink, int track, int note) noexcept
        {
            if (track >= dtTracks)
                sink.noteOff(track - dtTracks, note);
            else
                sink.trackOff(track, note);
        }

        // Verrous d'un trig, poses avant sa note : un reglage tenu par le trig
        // precedent et que celui-ci ne verrouille pas reprend sa valeur de jeu.
        template <class Sink, class Lock>
        static void unlock(Sink& sink, int track, const Lock& lock) noexcept
        {
            if (track >= dtTracks)
                sink.setParam(track - dtTracks, lock.param, lock.saved);
            else
                sink.trackFree(track, lock.param);
        }

        template <class Sink>
        void applyLocks(Sink& sink, int track, const Sequence& s, const Step& step) noexcept
        {
            Held& held = held_[static_cast<std::size_t>(track)];
            const auto lockedHere = [&](int param) {
                for (int slot = 0; slot < maxLocks; ++slot)
                    if ((step.locked >> slot & 1u) != 0 && s.lockParams[static_cast<std::size_t>(slot)] == param)
                        return true;
                return false;
            };
            for (int i = 0; i < held.count;)
            {
                const Held::Lock lock = held.locks[static_cast<std::size_t>(i)];
                if (lockedHere(lock.param))
                {
                    ++i;
                    continue;
                }
                unlock(sink, track, lock);
                held.locks[static_cast<std::size_t>(i)] = held.locks[static_cast<std::size_t>(--held.count)];
            }
            for (int slot = 0; slot < maxLocks; ++slot)
            {
                const int param = s.lockParams[static_cast<std::size_t>(slot)];
                if ((step.locked >> slot & 1u) == 0 || param < 0)
                    continue;
                bool known = false;
                for (int i = 0; i < held.count && !known; ++i)
                    known = held.locks[static_cast<std::size_t>(i)].param == param;
                if (!known)
                {
                    // Table pleine (sequence remplacee verrous en cours) : le
                    // verrou n'est pas pose, sa valeur de jeu serait perdue.
                    if (held.count == maxLocks)
                        continue;
                    held.locks[static_cast<std::size_t>(held.count++)] = {param, track >= dtTracks ? sink.param(track - dtTracks, param) : 0.0f};
                }
                if (track >= dtTracks)
                    sink.setParam(track - dtTracks, param, step.locks[static_cast<std::size_t>(slot)]);
                else
                    sink.trackCc(track, param, static_cast<int>(step.locks[static_cast<std::size_t>(slot)] + 0.5f));
            }
        }

        // Le pas de rang `ordinal` de la sequence `track` (de 0 a 17) : ses
        // verrous, puis ses notes. Une duree se compte en pas de la track.
        template <class Sink>
        void play(Sink& sink, int track, std::int64_t ordinal) noexcept
        {
            const Sequence& s = set_[static_cast<std::size_t>(track)];
            const Step& step = s.steps[static_cast<std::size_t>(ordinal % length(s))];
            if (!step.trig())
                return;
            // Trig ecrit a ce tour par l'enregistrement en direct (34.B) : la
            // note a deja sonne par le clavier.
            if (skip_[static_cast<std::size_t>(track)] == ordinal)
                return;
            if (!passes(track, s, step, ordinal))
                return;
            if (muted_[static_cast<std::size_t>(track)]) // la condition est jugee, rien ne sort
                return;
            applyLocks(sink, track, s, step);
            const double at = stepTick(track, ordinal);
            Repeat& repeat = repeats_[static_cast<std::size_t>(track)];
            repeat.on = false; // un trig joue arrete le retrig d'avant
            const int velocity = step.velocity < 1 ? 1 : step.velocity > 127 ? 127 : step.velocity;
            if (step.retrig != 0)
            {
                const double step16 = ticksOf(s);
                const float span = step.retrigLength < minLength ? minLength : step.retrigLength;
                repeat.interval = step16 * 16.0 / retrigDens[step.retrigRate < retrigRates ? step.retrigRate : retrigRateDefault];
                repeat.start = at;
                repeat.end = span >= maxLength ? std::numeric_limits<double>::infinity() : at + static_cast<double>(span) * step16;
                repeat.next = at + repeat.interval;
                repeat.fade = step.retrigFade < -64 ? -64 : step.retrigFade > 64 ? 64 : step.retrigFade;
                repeat.ordinal = ordinal;
                repeat.on = repeat.next < repeat.end;
                // Fondu entrant : le premier coup part deja attenue.
                if (repeat.on && repeat.fade > 0 && repeat.end < 1.0e8)
                {
                    const int first = static_cast<int>(velocity * (1.0 - repeat.fade / 64.0) + 0.5);
                    notes(sink, track, s, step, first < 1 ? 1 : first, at);
                    startCurve(track, s, step, ordinal, at);
                    return;
                }
            }
            notes(sink, track, s, step, velocity, at);
            startCurve(track, s, step, ordinal, at);
        }

        // Les notes du pas, enfoncees a `at` (tics depuis le pas 1) pour la duree du pas.
        template <class Sink>
        void notes(Sink& sink, int track, const Sequence& s, const Step& step, int velocity, double at) noexcept
        {
            const float held = step.length < minLength ? minLength : step.length > maxLength ? maxLength : step.length;
            const double until = at + static_cast<double>(held) * ticksOf(s);
            for (int n = 0; n < step.count && n < maxNotes; ++n)
            {
                const int note = step.notes[static_cast<std::size_t>(n)] & 0x7f;
                // La meme note encore tenue : relachee avant d'etre rejouee.
                for (int i = 0; i < offCount_; ++i)
                    if (offs_[static_cast<std::size_t>(i)].track == track && offs_[static_cast<std::size_t>(i)].note == note)
                    {
                        noteOff(sink, track, note);
                        offs_[static_cast<std::size_t>(i)] = offs_[static_cast<std::size_t>(--offCount_)];
                        break;
                    }
                // Table pleine : la note qui finit le plus tot cede.
                if (offCount_ == maxOffs)
                {
                    int first = 0;
                    for (int i = 1; i < offCount_; ++i)
                        if (offs_[static_cast<std::size_t>(i)].tick < offs_[static_cast<std::size_t>(first)].tick)
                            first = i;
                    noteOff(sink, offs_[static_cast<std::size_t>(first)].track, offs_[static_cast<std::size_t>(first)].note);
                    offs_[static_cast<std::size_t>(first)] = offs_[static_cast<std::size_t>(--offCount_)];
                }
                if (track >= dtTracks)
                {
                    sink.noteOn(track - dtTracks, note, static_cast<float>(velocity) / 127.0f);
                    if (const std::uint8_t* points = curveOf(s, step)) // 34.A : la courbe passe devant `AT`
                        sink.pressure(track - dtTracks, note, static_cast<float>(points[0]) / 127.0f);
                    else if (step.pressure > 0)
                        sink.pressure(track - dtTracks, note, static_cast<float>(step.pressure > 127 ? 127 : step.pressure) / 127.0f);
                }
                else
                    sink.trackOn(track, note, velocity);
                offs_[static_cast<std::size_t>(offCount_++)] = {track, note, until};
            }
        }

        // Retrig en cours d'une track (33.C).
        struct Repeat
        {
            bool on = false;
            double next = 0.0, interval = 0.0, start = 0.0, end = 0.0; // tics depuis le pas 1
            int fade = 0;
            std::int64_t ordinal = 0; // le pas qui se repete
        };

        Set set_{};
        State state_ = State::stopped;
        std::array<std::int64_t, tracks> cursors_{}; // par track, rang du prochain pas, compte depuis le Start
        double last_ = -1.0;    // tics depuis le pas 1 au dernier fire ; -1 : rien joue depuis le Start
        double origin_ = 0.0;   // position du moteur au pas 1
        double frozen_ = 0.0;   // tics joues a l'arret : la reprise repart de la
        std::array<Off, maxOffs> offs_{};
        int offCount_ = 0;
        std::array<Hold, pageSteps> holds_{};
        std::array<Held, tracks> held_{}; // par sequence ; DT2 : `param` = numero de CC
        std::uint8_t refused_ = 0;
        std::uint32_t edits_ = 0;
        std::array<Repeat, tracks> repeats_{};
        std::array<bool, tracks> judged_{}; // la track a evalue une condition depuis le Start
        std::array<bool, tracks> passed_{}; // son dernier resultat
        bool fill_ = false;
        std::array<bool, tracks> muted_{};
        std::array<Rec, 16> recs_{};
        std::array<Press, numParts> presses_{};
        int swing_ = swingMin;
        std::array<std::int64_t, tracks> skip_ = noSkip(); // rang du pas a ne pas rejouer a ce tour ; -1 : aucun
        static constexpr std::array<std::int64_t, tracks> noSkip() noexcept
        {
            std::array<std::int64_t, tracks> none{};
            for (auto& ordinal : none)
                ordinal = -1;
            return none;
        }
        std::uint32_t rng_ = 0x2545f491u;
        int viewTrack_ = -1;
        int viewPage_ = 0;
    };
}
