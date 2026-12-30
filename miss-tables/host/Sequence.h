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

    constexpr int trackOfPart(int part) noexcept { return dtTracks + part; }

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

        bool trig() const noexcept { return count > 0; }
        friend bool operator==(const Step&, const Step&) = default;
    };

    struct Sequence
    {
        int length = pageSteps; // de 1 a maxSteps
        std::array<Step, maxSteps> steps{};

        // Pages que la longueur couvre : 16 pas = 1, 17 pas = 2.
        int pages() const noexcept { return (length + pageSteps - 1) / pageSteps; }
        friend bool operator==(const Sequence&, const Sequence&) = default;
    };

    using Set = std::array<Sequence, tracks>;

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
    // pressure(part, note, valeur de 0 a 1).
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
                sink.noteOff(off.part, off.note);
                offs_[static_cast<std::size_t>(i)] = offs_[static_cast<std::size_t>(--offCount_)];
            }
            const auto due = static_cast<std::int64_t>(std::floor(now / ticksPerStep));
            if (due < next_)
                return;
            next_ = due;
            for (int part = 0; part < numParts; ++part)
                play(sink, part);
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
        static constexpr int clearStep = 0, clearPage = 1, clearAll = 2;
        void clear(int track, int scope, int index) noexcept
        {
            const int shown = shownTrack(track);
            if (shown < 0 || index < 0)
                return;
            Sequence& s = set_[static_cast<std::size_t>(shown)];
            if (scope == clearStep && index < maxSteps)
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
                out.steps[static_cast<std::size_t>(i)] = step >= length(s) ? stepBeyond : s.steps[static_cast<std::size_t>(step)].trig() ? stepTrig : stepEmpty;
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
            int part = 0;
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
        static constexpr int maxOffs = 32;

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
                sink.noteOff(offs_[static_cast<std::size_t>(i)].part, offs_[static_cast<std::size_t>(i)].note);
            offCount_ = 0;
        }

        template <class Sink>
        void play(Sink& sink, int part) noexcept
        {
            const Sequence& s = set_[static_cast<std::size_t>(trackOfPart(part))];
            const Step& step = s.steps[static_cast<std::size_t>(next_ % length(s))];
            if (!step.trig())
                return;
            const float held = step.length < minLength ? minLength : step.length > maxLength ? maxLength : step.length;
            const double until = (static_cast<double>(next_) + static_cast<double>(held)) * ticksPerStep;
            for (int n = 0; n < step.count && n < maxNotes; ++n)
            {
                const int note = step.notes[static_cast<std::size_t>(n)] & 0x7f;
                // La meme note encore tenue : relachee avant d'etre rejouee.
                for (int i = 0; i < offCount_; ++i)
                    if (offs_[static_cast<std::size_t>(i)].part == part && offs_[static_cast<std::size_t>(i)].note == note)
                    {
                        sink.noteOff(part, note);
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
                    sink.noteOff(offs_[static_cast<std::size_t>(first)].part, offs_[static_cast<std::size_t>(first)].note);
                    offs_[static_cast<std::size_t>(first)] = offs_[static_cast<std::size_t>(--offCount_)];
                }
                sink.noteOn(part, note, static_cast<float>(step.velocity < 1 ? 1 : step.velocity > 127 ? 127 : step.velocity) / 127.0f);
                if (step.pressure > 0)
                    sink.pressure(part, note, static_cast<float>(step.pressure > 127 ? 127 : step.pressure) / 127.0f);
                offs_[static_cast<std::size_t>(offCount_++)] = {part, note, until};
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
        int viewTrack_ = -1;
        int viewPage_ = 0;
    };
}
