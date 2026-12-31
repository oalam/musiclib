#pragma once

#include "engine/Icons.h"
#include "engine/Patch.h"
#include "host/TableCatalog.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Facade d'edition sans JUCE ni materiel (SPEC.md, « 8.C : fenetre du Mac et
// clavier ») : la page de module affichee, le passage d'un module et d'une
// page a l'autre, et la course des 8 encodeurs. Elle ne touche ni au patch ni
// au moteur : elle rend le reglage a ecrire, l'hote l'applique. Commune a
// l'app Mac et, plus tard, a mr-brain et a l'hote du Pi 5.
namespace misstables::host
{
    class Facade
    {
    public:
        // Pas bruts d'encodeur pour toute la plage d'un reglage continu
        // (4,3 s a 240 pas par seconde), et par cran d'un reglage a choix.
        static constexpr int course = 1024;
        static constexpr int notch = 64;
        // Reglage fin (Maj tenue) : la course d'un reglage continu 8 fois plus longue.
        static constexpr int fineDivider = 8;

        Facade();

        // Modules dans l'ordre du signal puis de la modulation : OP 1 a OP 4,
        // SRC, MATRIX, MIXER, FILTER, RESO, AMP, ENV, LFO, STEPS, MOD, FX, FXSET (le menu
        // des reglages des effets, slice 26.B, que la page BUS termine). SRC et RESO
        // n'ont pas de pad sur la MK2 (SPEC.md, repartition des 16 pads) : leur
        // place y reste a choisir.
        int moduleCount() const { return static_cast<int>(modules_.size()); }
        std::string_view moduleName() const { return modules_[static_cast<std::size_t>(module_)].name; }
        // La page affichee : celle du module courant, a son exemplaire courant.
        const icon::Page& page() const;

        // Module suivant (+1) ou precedent (-1), en boucle. Chaque module
        // garde la page qu'il montrait.
        void stepModule(int direction);
        // Page ou exemplaire suivant du module (OP1, OP1ENV puis OP1MUT, LFO1 a LFO4), en boucle.
        void stepPage(int direction);

        // Zones des boutons d'ecran de la MK2 (ARBITRAGES.md, « Slice 21 »,
        // 21.A), dans l'ordre du signal : OP (OP 1 a OP 4), MATRIX, SRC (SRC,
        // MIXER), FILTER (FILTER, RESO), AMP, ENV, LFO (LFO, STEPS, MOD), FX
        // (FX, FXSET). VOICE, PERF et PART du cadrage n'ont pas encore de module.
        static constexpr int zoneCount = 8;
        static std::string_view zoneName(int zone);
        // Zone du module affiche, de 0 a 7.
        int zone() const;
        // Bouton d'ecran `zone` (0 a 7). Depuis une autre zone : le module que
        // la zone montrait la derniere fois (le premier au depart), a la page
        // qu'il avait. Appui repete : l'exemplaire suivant de MATRIX, FILTER,
        // ENV et LFO (leurs pages), puis le module suivant de la zone, en
        // boucle ; OP, SRC, MIXER, RESO, AMP, STEPS, MOD, FX et FXSET gardent leur page, que
        // stepPage parcourt. Hors de 0 a 7 : rien, sauf modZone (plus bas).
        // Zone FX (slice 26.B) : depuis une autre zone, toujours les 8 cases ;
        // depuis le menu des reglages, retour aux 8 cases. Tant que mr-brain
        // n'envoie pas SHIFT + bouton d'ecran 8 (a cadrer de son cote),
        // l'appui repete sur les 8 cases ouvre le menu des reglages.
        // Zone MOD elargie (33.C.2, bouton MOD de la MK2 en mode SEQ, arbitre le
        // 2026-12-31) : `zone` = modZone parcourt les enveloppes ENV 1 a 3
        // puis LFO, STEPS et MOD comme une seule zone, en boucle. Depuis une
        // autre zone : celle des deux (ENV ou LFO) vue la derniere fois, LFO
        // au depart.
        static constexpr int modZone = zoneCount;
        void pressZone(int zone);

        // Menu des reglages des effets (ARBITRAGES.md, slice 26, « Pages de
        // reglages ») : SHIFT + bouton FX. openFxPages affiche la page du
        // premier effet reglable de la chaine ; stepPage passe au suivant,
        // dans l'ordre des cases, puis a la page BUS, en boucle. Un effet
        // sans page (KILL, LOFI, GAIN) est saute. closeFxPages (bouton FX
        // seul) : retour aux 8 cases ; rien hors du menu. Les pages suivent
        // le patch par follow.
        void openFxPages();
        void closeFxPages();
        bool fxPagesOpen() const { return module_ == fxSet_; }

        // Module STEPS (SPEC.md, slice 11.B) : ses pages suivent le patch,
        // 8 pas par page, pour chaque LFO en forme step, autant de pages que
        // sa liste en demande ; aucun LFO en step : une page vide. A appeler
        // quand le patch change (chargement, forme d'un LFO, nombre de pas).
        // Vrai : la page affichee n'est plus la meme.
        // Module SRC (ARBITRAGES.md, slice 13.B) : ses pages suivent le
        // modele du patch (icon::sourcePages). Quand elles changent, la
        // facade reste sur la page commune si elle y etait (geste MDL) ;
        // sinon a la page de meme rang, ou la derniere avant.
        // Module FXSET (slice 26.B) : ses pages suivent la chaine d'effets du
        // patch (icon::effectPages). La page montree reste si son effet est
        // encore dans la chaine ; sinon celle de meme rang, ou la derniere.
        bool follow(const Patch& patch);

        // Cadre de la page (ARBITRAGES.md, slice 13.B, points 2 et 3) : les
        // points de page et l'encodeur touche, pour icon::drawPage. Sur tous
        // les modules depuis la slice 14.A : un point par page ou exemplaire
        // que stepPage parcourt (OP1, OP1ENV, OP1MUT : 3 ; LFO1 a LFO4 : 4).
        icon::Marks marks() const;
        // Encodeur touche : sa case montre sa valeur a la place de son nom, le
        // bandeau son nom long. Sans effet sur une case vide. Vrai : l'etat a
        // change, la page est a redessiner. Changer de module ou de page relache.
        // La fenetre du Mac n'a pas d'encodeur qui se touche : l'hote appelle
        // touch quand l'encodeur tourne, release 1 s apres le dernier pas.
        bool touch(int encoder);
        bool release();
        int touched() const { return touched_; }

        struct Change
        {
            int id;
            float value;
        };
        // Encodeur `encoder` (0 a 7) tourne de `steps` pas bruts, valeurs lues
        // dans `patch`. Rend le reglage et sa nouvelle valeur, bornee a sa
        // plage ; rien si la case est vide ou si la valeur ne bouge pas.
        //  - reglage continu : toute la plage en `course` pas ; une frequence
        //    en octaves, une duree d'enveloppe au cube (le debut de la course
        //    est fin : 1 ms et 2 s tiennent sur le meme encodeur) ;
        //  - reglage a choix : un cran tous les `notch` pas, `fine` sans effet.
        //  - pas d'un LFO (icon::stepFirst + lfo::stepId) : un demi-ton entier
        //    par cran ; `fine` : un centieme de demi-ton tous les
        //    `notch / fineDivider` pas. Rien au-dela du nombre de pas.
        //  - `alt` (Ctrl tenue) sur une case d'effet : l'encodeur change
        //    l'effet que la case porte (fxN.type) au lieu de sa valeur.
        //  - table d'un operateur (slice 12.A) : un cran passe a la table
        //    voisine du dossier de la table courante, usine ou dossier de
        //    `tables` ; `alt` : a la premiere table du dossier voisin. La
        //    table est lue ici, dans la banque, hors du fil audio ; un
        //    fichier refuse est saute.
        // `id` suit les rangs des pages (engine/Icons.h) : un reglage du bus
        // vaut icon::busFirst + bus::Param, un pas icon::stepFirst + son rang
        // (lfo::lengthId, lfo::stepId) : l'hote l'ecrit par setStep.
        //  - case a crans d'une machine (slice 13.B) : un cran tous les
        //    `notch` pas, comme un reglage a choix.
        //  - TUNE et PIT (source.pitch, slice 13.C), PIT du resonateur
        //    (resonator.pitch, slice 14.A) : un demi-ton entier par
        //    cran ; `fine` : un centieme de demi-ton tous les
        //    `notch / fineDivider` pas ; `alt` : d'octave en octave.
        //  - case de route du module MOD (ARBITRAGES.md, slice 8.H) : sans
        //    touche, la profondeur, reglage continu de -1 a 1 (rien sur une
        //    route libre) ; `alt` (Ctrl) : la source, un cran tous les
        //    `notch` pas, de NONE (la route est liberee) a la derniere,
        //    id = icon::routeSourceFirst + rang ; `option` (Alt) : le reglage
        //    voisin dans le module de la destination ; `alt` et `option` : le
        //    premier reglage du module voisin ; id = icon::routeDestFirst +
        //    rang, valeur = rang du parametre. Bornes aux deux bouts, `fine`
        //    sans effet, rien sur une route libre. Les durees d'enveloppe,
        //    la profondeur de la route elle-meme et les cases que le modele
        //    de la source ne nomme pas ne sont pas proposees ; un module
        //    sans reglage a proposer est saute.
        //  - case de la matrice (ARBITRAGES.md, slice 8.G), pages MATRIXA,
        //    MATRIXB et MATRIXOUT : sans touche, la profondeur de la case ou
        //    le niveau de sortie, reglage continu de 0 a 1, id =
        //    icon::matrixFirst + rang de mtx ; `alt` (Ctrl) sur une case :
        //    son type, un cran tous les `notch` pas, de PHASE a RING, bornes
        //    aux deux bouts, id = icon::matrixTypeFirst + cellIndex, valeur =
        //    CellType ; `alt` sur une sortie : rien. L'emplacement regle est
        //    le plus proche de matrix.position (MatrixList::nearest) ; aucun
        //    emplacement pris : rien.
        // `option` hors d'une case de route : rien.
        std::optional<Change> turn(int encoder, int steps, bool fine, const Patch& patch, bool alt = false, bool option = false);
        // Vrai si `turn` sans touche regle la case de l'encodeur sur la course
        // d'un reglage continu (`course` pas pour la plage) ; faux si elle
        // avance par crans (choix, TUNE, PIT, pas de STEPS, case a crans d'une
        // machine) ou si elle est vide. Commandes de la MK2 (slice 21.A) : le
        // geste accelere ne vaut que pour un reglage continu.
        bool continuousAt(int encoder, const Patch& patch) const;
        // Vrai sur une page du module MOD : Alt tenue n'y coupe pas l'edition.
        bool routing() const { return module_ == mod_; }

        // Viser en tournant (ARBITRAGES.md, slice 32, 32.B) : DEST tenue, le
        // premier encodeur tourne sur n'importe quelle page devient la cible
        // du LFO. Aucun encodeur ne se tient, ni au clavier du Mac ni sur la
        // MK2 : l'hote arme par une touche tenue (L, AUTO WRITE).
        //  - aim : arme le LFO dont la page affichee porte la case DEST ;
        //    rien sur une autre page. Vrai : l'etat a change.
        //  - changer de module, de zone ou de page ne desarme pas.
        //  - aimAt : la case de l'encodeur devient la cible de la route
        //    principale du LFO, ouverte dans la premiere route libre s'il n'en
        //    a pas (deux reglages : la source, puis la cible). La profondeur
        //    d'une route deja ouverte est gardee. La facade revient a la page
        //    du LFO et n'attend plus de cible : aimHeld reste vrai jusqu'a
        //    endAim, l'hote ne tourne rien d'ici la. Sans valeur : la case
        //    n'est pas une cible proposee (case vide, reglage hors de
        //    icon::offeredDests, 32 routes prises), la visee reste armee.
        //  - endAim (touche relachee) : fin de la visee, la page reste. Vrai :
        //    l'etat a change.
        bool aim();
        bool endAim();
        int aiming() const { return aim_ == Aim::armed ? aimLfo_ : -1; } // rang du LFO arme, -1 : aucun
        bool aimHeld() const { return aim_ != Aim::idle; }
        std::optional<std::vector<Change>> aimAt(int encoder, const Patch& patch);

        // Geste MDL (slice 13.A, point 5) : les reglages a ecrire avec
        // `change` quand il change le modele de la source et qu'une machine
        // est en jeu, soit chaque case qui n'est pas au defaut du nouveau
        // modele. Vide pour tout autre changement. `patch` : avant `change`.
        static std::vector<Change> alongWith(const Change& change, const Patch& patch);

        // Gestes de page (ARBITRAGES.md, slice 14.D), a la maniere du
        // Digitone. Comme turn, ils rendent les reglages a ecrire, l'hote les
        // applique ; un reglage deja a la valeur visee n'est pas rendu. Restent
        // hors de tous les gestes : une case vide, une route libre, un pas
        // au-dela du nombre de pas, le nombre de pas d'un LFO sans liste.
        // Quand un geste change le modele de la source, les cases de la
        // source suivent : aux defauts du nouveau modele (alongWith), ou a
        // l'etat sauve.
        //  - reset (encodeur + NO) : le reglage de l'encodeur a son defaut,
        //    celui de son modele pour une case de la source ;
        //  - pageDefaults (groupe + PLAY) : les 8 cases de la page ;
        //  - pageSaved (groupe + NO) : les 8 cases a leur valeur dans `saved`,
        //    le patch tel que lu sur le disque ;
        //  - pageRandom (groupe + YES) : tirage des 8 cases, nouveau a chaque
        //    appel (`state` avance). Epargnes : les choix de modele ou de type
        //    (MDL, TYP, MUT1, MUT2), les niveaux en derniere case (LVL, NLVL)
        //    et le nombre de pas d'un LFO. Un reglage continu est tire sur la
        //    course de son encodeur (une frequence en octaves), une table
        //    parmi celles d'usine, une hauteur et un pas en demi-tons entiers.
        std::optional<Change> reset(int encoder, const Patch& patch) const;
        std::vector<Change> pageDefaults(const Patch& patch) const;
        std::vector<Change> pageSaved(const Patch& patch, const Patch& saved) const;
        std::vector<Change> pageRandom(const Patch& patch, std::uint32_t& state) const;

        // Dossier `tables` que l'encodeur TBL parcourt, celui du patch
        // affiche (tableFolderOf). Vide : les tables d'usine seules. Les
        // noms ne sont relus que si le dossier change.
        void setTableFolder(const std::filesystem::path& tables) { catalog_.scan(tables); }
        const TableCatalog& tables() const { return catalog_; }

    private:
        struct Module
        {
            std::string name;
            std::vector<const icon::Page*> pages;
            int shown = 0;
        };
        std::vector<Module> modules_;
        int module_ = 0;
        int lfo_ = 0;   // rang du module LFO : la page LFOnB (LEN) suit les LFO en forme step
        int steps_ = 0; // rang du module STEPS
        int source_ = 0; // rang du module SRC
        int mod_ = 0; // rang du module MOD
        int fx_ = 0; // rang du module FX, les 8 cases
        int fxSet_ = 0; // rang du module FXSET, le menu des reglages des effets
        std::array<int, zoneCount> zoneLast_{}; // module montre par chaque zone a sa derniere visite
        int modLast_ = 6; // zone MOD elargie : la zone (ENV = 5, LFO = 6) vue la derniere fois
        int moduleNamed(std::string_view name) const; // rang d'un module, 0 s'il manque
        int zoneFirst(int zone) const;                // rang du premier module d'une zone
        // Remplace les pages du module `module` ; vrai : la page affichee a change.
        bool replacePages(int module, std::vector<const icon::Page*> pages, bool stayLast);
        std::array<int, 8> rest_{}; // pas en attente d'un cran, par encodeur
        int touched_ = -1; // encodeur touche, -1 : aucun
        enum class Aim { idle, armed, spent }; // spent : cible posee, touche encore tenue
        Aim aim_ = Aim::idle;
        int aimLfo_ = 0; // LFO vise, de 0 a numLfos - 1
        TableCatalog catalog_;

        std::optional<Change> turnTable(int id, int notches, bool folder, float now);
        std::optional<Change> turnRoute(int route, int notches, bool source, bool module, const Patch& patch);
        std::optional<Change> turnLfoDest(int encoder, int lfo, int steps, bool module, const Patch& patch);
    };
}
