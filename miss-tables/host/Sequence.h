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
        std::uint32_t locked = 0;                   // bit i : le reglage Sequence::lockParams[i] est verrouille sur ce pas
        std::array<float, maxLocks> locks{};        // valeurs des verrous, en unites du patch

        bool trig() const noexcept { return count > 0; }
        friend bool operator==(const Step&, const Step&) = default;
    };

    struct Sequence
    {
        int length = pageSteps; // de 1 a maxSteps
        std::array<Step, maxSteps> steps{};
        // Reglages verrouilles par au moins un pas (rang de param) ; -1 : place libre.
        std::array<std::int16_t, maxLocks> lockParams = freeLocks();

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

        bool running() const noexcept { return state_ == State::running; }

        template <class Sink>
        void start(Sink& sink) noexcept
        {
            release(sink);
            next_ = 0;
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
            double tick = static_cast<double>(next_) * ticksPerStep;
            for (int i = 0; i < offCount_; ++i)
                tick = std::fmin(tick, offs_[static_cast<std::size_t>(i)].tick);
            return origin_ + tick;
        }

        // Joue ce qui est du a `position` : les relachements, puis le pas.
        // Une position qui a saute plusieurs pas ne joue que le dernier.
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
            const auto due = static_cast<std::int64_t>(std::floor(now / ticksPerStep));
            if (due < next_)
                return;
            next_ = due;
            for (int part = 0; part < numParts; ++part)
                play(sink, trackOfPart(part));
            for (int track = 0; track < dtTracks; ++track)
                if (relayed(track))
                    play(sink, track);
            ++next_;
        }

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
                *target = *source;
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
        }

        // La sequence entiere de `from` (pas et longueur) recopiee sur `to`.
        void copyTrack(int from, int to) noexcept
        {
            const int source = shownTrack(from), target = shownTrack(to);
            if (source >= 0 && target >= 0 && source != target)
                set_[static_cast<std::size_t>(target)] = set_[static_cast<std::size_t>(source)];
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
            return setLock(set_[static_cast<std::size_t>(shown)], step, param, value);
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
                    hold.fresh = true;
                else
                    ++refused_;
            }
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
        // (mr-brain la connait), duree d'un pas, pression 0. Pas pose : il
        // reste, le relachement dira s'il est retire.
        void press(int track, int step, int velocity, int note, double timeMs) noexcept
        {
            Step* target = stepAt(track, step);
            if (target == nullptr)
                return;
            const bool fresh = !target->trig();
            if (fresh)
            {
                *target = Step{};
                target->notes[0] = static_cast<std::uint8_t>(note < 0 ? 0 : note > 127 ? 127 : note);
                target->count = 1;
                target->velocity = static_cast<std::uint8_t>(velocity < 1 ? 1 : velocity > 127 ? 127 : velocity);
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
            if (kept > target->pressure)
                target->pressure = static_cast<std::uint8_t>(kept);
        }

        // Pad relache. Appui bref sur un pas qui etait deja pose : retire.
        void release(int track, int step, double timeMs) noexcept
        {
            Hold* hold = holdOf(shownTrack(track), step);
            if (hold == nullptr)
                return;
            Step* target = stepAt(track, step);
            if (target != nullptr && !hold->fresh && timeMs - hold->sinceMs < briefMs)
                *target = Step{};
            hold->track = -1;
        }

        // Dernier pas joue par la sequence d'une track, de 0 a sa longueur
        // - 1 ; -1 a l'arret ou avant le premier pas.
        int playing(int track) const noexcept
        {
            if (state_ != State::running || next_ < 1 || track < 0 || track >= tracks)
                return -1;
            return static_cast<int>((next_ - 1) % length(set_[static_cast<std::size_t>(track)]));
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

        // Pas que la sequence d'une track jouera au prochain passage, de 0 a
        // sa longueur - 1 ; -1 a l'arret.
        int head(int track) const noexcept
        {
            if (state_ != State::running || track < 0 || track >= tracks)
                return -1;
            return static_cast<int>(next_ % length(set_[static_cast<std::size_t>(track)]));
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

        static std::int64_t length(const Sequence& s) noexcept { return s.length < 1 ? 1 : s.length > maxSteps ? maxSteps : s.length; }

        template <class Sink>
        void release(Sink& sink) noexcept
        {
            for (int i = 0; i < offCount_; ++i)
                noteOff(sink, offs_[static_cast<std::size_t>(i)].track, offs_[static_cast<std::size_t>(i)].note);
            offCount_ = 0;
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

        // Le pas du de la sequence `track` (rang de 0 a 17) : ses verrous, puis ses notes.
        template <class Sink>
        void play(Sink& sink, int track) noexcept
        {
            const Sequence& s = set_[static_cast<std::size_t>(track)];
            const Step& step = s.steps[static_cast<std::size_t>(next_ % length(s))];
            if (!step.trig())
                return;
            applyLocks(sink, track, s, step);
            const float held = step.length < minLength ? minLength : step.length > maxLength ? maxLength : step.length;
            const double until = (static_cast<double>(next_) + static_cast<double>(held)) * ticksPerStep;
            const int velocity = step.velocity < 1 ? 1 : step.velocity > 127 ? 127 : step.velocity;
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
                    if (step.pressure > 0)
                        sink.pressure(track - dtTracks, note, static_cast<float>(step.pressure > 127 ? 127 : step.pressure) / 127.0f);
                }
                else
                    sink.trackOn(track, note, velocity);
                offs_[static_cast<std::size_t>(offCount_++)] = {track, note, until};
            }
        }

        Set set_{};
        State state_ = State::stopped;
        std::int64_t next_ = 0; // rang du prochain pas, compte depuis le Start
        double origin_ = 0.0;   // position du moteur au pas 1
        double frozen_ = 0.0;   // tics joues a l'arret : la reprise repart de la
        std::array<Off, maxOffs> offs_{};
        int offCount_ = 0;
        std::array<Hold, pageSteps> holds_{};
        std::array<Held, tracks> held_{}; // par sequence ; DT2 : `param` = numero de CC
        std::uint8_t refused_ = 0;
        int viewTrack_ = -1;
        int viewPage_ = 0;
    };
}
