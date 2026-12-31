#pragma once

#include "engine/Live.h"
#include "engine/Patch.h"
#include "screen/Screen.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

// Vignettes des reglages en pixels (SPEC.md, « Slice 8 ») : un dessin par
// reglage, lu dans le patch, pour les cases des ecrans et pour le manuel
// (outil miss-tables-icons). Memes regles que les vignettes de miss-track :
// 58 x 28, un bit par pixel, pointille au neutre, nom sous le dessin.
// Hors du fil audio : les dessins allouent.
namespace misstables::icon
{
    inline constexpr int width = 58;
    inline constexpr int height = 28;

    // Une case : la vignette, puis le nom et la valeur en clair dessous.
    inline constexpr int caseWidth = 64;
    inline constexpr int caseHeight = 38;
    inline constexpr int nameY = height + 3; // ligne du nom, depuis le haut de la case

    // Rangs de reglage que les pages citent : ceux du patch (0 a param::count),
    // puis ceux du bus delay / reverbe (slice 8.E.2), qui vivent hors de la
    // table des parametres : busFirst + bus::Param.
    inline constexpr int busFirst = param::count;
    inline constexpr int idCount = busFirst + bus::count;
    constexpr bool isBus(int id) { return id >= busFirst && id < idCount; }
    // Pas des LFO (slice 11.B), apres les reglages : stepFirst + lfo::lengthId
    // ou lfo::stepId. Ni parametre ni reglage du bus : l'hote les ecrit par
    // setStep (engine/Patch.h), le moteur n'en publie pas la valeur jouee.
    inline constexpr int stepFirst = idCount;
    // Matrice (ARBITRAGES.md, slice 8.G), apres les pas : matrixFirst + rang
    // de mtx (engine/Matrix.h), les 16 profondeurs puis les 4 niveaux de
    // sortie de l'emplacement que la fenetre regle (MatrixList::nearest).
    // Hors de la table des parametres : l'hote les ecrit par setMatrix.
    inline constexpr int matrixFirst = stepFirst + lfo::stepIds;
    // Niveau du patch (ARBITRAGES.md, slice 22.B), apres la matrice : un
    // seul rang, Patch::levelDb, en dB. Hors de la table des parametres :
    // l'hote l'ecrit par Synth::setPatchLevel.
    inline constexpr int levelId = matrixFirst + mtx::pageIds;
    // DEST et DEP de la page LFOn (ARBITRAGES.md, slice 32) : deux vues sur
    // la route principale du LFO, la premiere dont il est la source
    // (mainRoute). Hors de la table des parametres et sans valeur propre
    // dans le patch : la facade rend leurs changements sur la route
    // (routeSourceFirst, routeDestFirst, param::ofRoute).
    inline constexpr int lfoDestFirst = levelId + 1;
    inline constexpr int lfoDepthFirst = lfoDestFirst + numLfos;
    inline constexpr int allCount = lfoDepthFirst + numLfos;
    constexpr bool isLfoDest(int id) { return id >= lfoDestFirst && id < lfoDepthFirst; }
    constexpr bool isLfoDepth(int id) { return id >= lfoDepthFirst && id < lfoDepthFirst + numLfos; }
    // Route principale du LFO `lfo` (0 a 3) : la premiere dont il est la
    // source, -1 s'il n'en a pas. lfoRoutes : combien de routes partent de lui.
    int mainRoute(const Patch& patch, int lfo);
    int lfoRoutes(const Patch& patch, int lfo);
    constexpr bool isStep(int id) { return id >= stepFirst && id < matrixFirst; }
    constexpr bool isMatrix(int id) { return id >= matrixFirst && id < levelId; }
    constexpr bool isMatrixOut(int id) { return id >= matrixFirst + mtx::outFirst && id < levelId; }
    constexpr bool isLevel(int id) { return id == levelId; }
    // Vrai pour un pas (pas pour le nombre de pas).
    constexpr bool isStepValue(int id) { return isStep(id) && !lfo::isLength(id - stepFirst); }
    // Routes de modulation (ARBITRAGES.md, slice 8.H). Une case de route cite
    // sa profondeur (param::ofRoute) : l'encodeur seul la regle comme tout
    // reglage continu. La source et la destination ne sont ni parametre ni
    // case : rangs hors des pages, que seule la facade rend dans un
    // changement et que l'hote ecrit par setRoute (engine/Patch.h).
    // Valeur : source::Id (-1 : route liberee) ou rang du parametre vise.
    inline constexpr int routeSourceFirst = allCount;
    inline constexpr int routeDestFirst = routeSourceFirst + numRoutes;
    // Type d'une case de la matrice (slice 8.G) : hors des pages, comme la
    // source d'une route ; matrixTypeFirst + cellIndex, valeur = CellType.
    inline constexpr int matrixTypeFirst = routeDestFirst + numRoutes;
    inline constexpr int editCount = matrixTypeFirst + numCells;
    constexpr bool isRouteSource(int id) { return id >= routeSourceFirst && id < routeDestFirst; }
    constexpr bool isRouteDest(int id) { return id >= routeDestFirst && id < matrixTypeFirst; }
    constexpr bool isMatrixType(int id) { return id >= matrixTypeFirst && id < editCount; }
    constexpr bool isRouteDepth(int id) { return id >= param::routeFirst && id < param::routeFirst + numRoutes; }
    // Pages du module MOD : 8 routes par page, MOD1 a MOD4, dans pages().
    // Bandeau « MOD2 9-16 ». Une route libre se dessine vide.
    inline constexpr int routePages = numRoutes / 8;
    // Ce qu'une case de route ecrit : la source (« LFO2 »), puis le module
    // et le reglage de la destination (« FILTER1 », « CUT »), dans les
    // signes de l'ecran. Le reglage porte le nom de sa case sur sa page ; a
    // defaut, la fin de son nom. Route libre : trois chaines vides.
    struct RouteText
    {
        std::string source, module, setting;
    };
    RouteText routeText(const Patch& patch, int route);
    // Module et reglage d'une destination (rang d'un parametre), source vide.
    RouteText destText(const Patch& patch, int dest);
    // Les reglages proposes a la route `route`, par module (destGroups) : sans
    // sa propre profondeur, sans les cases que le modele de la source ne
    // nomme pas. La liste de DEST (slice 32) les enchaine a plat.
    std::vector<std::vector<int>> offeredDests(const Patch& patch, int route);

    // Declaration et valeur d'un reglage, du patch ou du bus (un patch sans
    // objet "bus" : les valeurs par defaut), ou d'un pas. id de 0 a allCount.
    const ParamInfo& infoOf(int id);
    float valueOf(const Patch& patch, int id);
    // Pour la case d'effet fxN.value : le rang de fxN.type, l'effet que la
    // case porte. -1 pour tout autre reglage.
    int effectTypeOf(int id);
    // Rang de la case (0 a 7) dont `id` est le type (fxN.type) ; -1 sinon.
    int fxCaseOfType(int id);

    // Famille de dessin d'un reglage (SPEC.md, « Les dessins, par famille »).
    enum class Kind
    {
        none,     // pas de dessin : la valeur s'ecrit en gros
        wave,     // un cycle de la forme lue par l'operateur, traitements appliques
        tuning,   // la forme repetee selon le ratio
        envelope, // trace ADSR entier, segment du reglage en trait epais
        lfo,      // la forme du LFO
        filter,   // courbe de reponse par famille de type
        matrix,   // grille 4 x 4 et niveaux de sortie
        level,    // barre posee en bas
        pan,      // trait de position
        effect,   // case d'effet ou reglage du bus : le dessin de l'effet (libs/screen/FxIcons.h)
        step,     // un pas de LFO : barre depuis le zero, vers le haut ou le bas
        resonator, // resonateur : courbe d'extinction, pente du spectre, point sur la corde
        model,    // modele de la source ou du resonateur : un pictogramme par modele
        shape,    // dessin propre au reglage : saturation (DRV), profondeur d'enveloppe (ENV) et suivi
                  // de clavier (KEY) d'un filtre, partiels du resonateur (STRC)
        choice    // reglage a choix court (slice 14.C) : pilule d'interrupteur pour deux etats
                  // oui / non (PHS d'un operateur), sinon le mot de la valeur sur une pilule
    };
    Kind kindOf(int id);

    // Pictogramme d'une case de la source, choisi par son libelle, dans le
    // vocabulaire releve sur le Digitone II (DIGITONE.md, « Vocabulaire des
    // pictogrammes ») : le meme dessin veut dire la meme chose d'un modele a
    // l'autre.
    enum class Sign
    {
        fader,   // un niveau : fader vertical dans un cadre, rempli jusqu'a la valeur
        noise,   // niveau d'un bruit : le meme fader rempli de points
        decay,   // une chute : pente qui s'allonge
        peak,    // un filtre ou un formant : bosse qui se deplace du grave a l'aigu
        width,   // une largeur ou une resonance : bosse centree qui s'elargit
        spread,  // un desaccord ou un etalement : lignes qui s'ecartent
        density, // une densite : nuage de points
        mix,     // fondu entre les deux sorties du modele : curseur entre deux bornes
        dial,    // un selecteur ou un reglage sans image propre : cadran a aiguille
        number,  // un numero ou un rapport : la valeur dans un cadre ouvert
        wave,    // une forme d'onde continue (SWRM, MAIN) : sinus, triangle, scie, carre et leurs fondus
        // FM DRUM (slice 13.D).
        algo,     // l'algorithme : mini-schema des operateurs A, B, C, double bordure = reinjection
        feedback, // la reinjection : des losanges emboites, de plus en plus nombreux
        toggle,   // un interrupteur : pilule, le bouton a gauche (non) ou a droite (oui)
        series    // la forme de OP.C et OP.AB : un cycle des series additives fondues
    };
    Sign signOf(std::string_view label); // dial pour un libelle hors vocabulaire

    // Le patch tel qu'il est joue (slice 8.D) : les reglages suivis par live
    // y prennent leur valeur apres modulation. Sans voix qui sonne : le patch.
    Patch played(const Patch& patch, const Live& live);

    // Dessine la vignette du reglage id avec les valeurs du patch, coin haut
    // gauche en (x, y). Famille none ou id hors table : rien.
    // Avec live (slice 8.D), tant qu'une voix sonne : le dessin suit les
    // valeurs jouees, une colonne inversee marque la place courante sur le
    // trace d'une enveloppe et sur la forme d'un LFO (SHP, PHS). Sans live :
    // image fixe, celle du manuel.
    void draw(screen::Screen& screen, int x, int y, int id, const Patch& patch, const Live* live = nullptr);

    // Valeur ecrite en clair a cote du nom, dans les signes de l'ecran ; vide
    // quand le dessin suffit. 9 signes au plus.
    std::string label(int id, const Patch& patch);

    // La case entiere : vignette (ou valeur en gros pour la famille none),
    // nom a gauche, valeur en clair a droite. Une valeur trop longue pour
    // tenir a cote du nom (un type de filtre) s'ecrit seule. Une case d'effet
    // (fxN.value) porte le nom de son effet a la place de `name`. Avec live,
    // seul le dessin suit le jeu : la valeur en clair reste celle du patch.
    void drawCase(screen::Screen& screen, int x, int y, int id, std::string_view name, const Patch& patch, const Live* live = nullptr);

    // Une page de module : 8 cases, une par encodeur. id -1 : case vide.
    struct Page
    {
        std::string module; // nom ecrit par les listes et dans le bandeau : OP1, AMP, ENV2, LFO1, FILTER1, MATRIX, SRC, RESO, FX, BUS...
        std::array<int, 8> ids{};
        std::array<std::string_view, 8> names{};
        // Cases voisines qui montrent le meme objet (slice 8.F) : un seul
        // dessin large, a la maniere des ecrans Elektron. Un groupe tient sur
        // un ecran (first et first + count - 1 du meme cote de la case 4).
        struct Group
        {
            int first; // rang de la premiere case, de 0 a 7
            int count; // nombre de cases, 2 a 4
            // Titre de groupe (slice 14.C) : ecrit entre deux traits sous le
            // dessin, a la place des noms et des valeurs des cases, quand le
            // dessin suffit a dire chacune (« ENV » sous ATK DEC SUS REL).
            // Les noms reviennent tant qu'un encodeur du groupe est touche.
            // Vide : les noms, toujours.
            std::string_view title{};
        };
        std::vector<Group> groups{};
    };
    const std::vector<Page>& pages();
    // nullptr si inconnue. Une page de routes se trouve aussi par son premier mot (« MOD1 »).
    const Page* findPage(std::string_view module);
    // Pages du module SRC pour un modele (ARBITRAGES.md, slice 13.B), hors de
    // pages() sauf la derniere :
    //  - machine : une page par page declaree, titre « FM DRUM 2/4 », chaque
    //    case a sa place sous son nom court ; la place page 1 encodeur A,
    //    quand la machine n'y declare rien, porte TUNE (source.pitch) ;
    //  - modele de Plaits : une page a son nom, ses reglages sous leurs
    //    libelles sur les encodeurs A a D ;
    //  - DET suivi de MIX sur une page de machine : un seul dessin large,
    //    les sept barres de SWARMER (slice 13.C) ; de meme DEC suivi de END
    //    (la chute vers son niveau de fin) et BASE suivi de WDTH (la bande
    //    du filtre), pour FM DRUM (slice 13.D) ;
    //  - puis la page commune SRC : MDL en premiere case, LVL en derniere,
    //    et PIT quand le modele n'a pas TUNE sur sa page.
    // model nul (OFF) : la page commune seule.
    std::vector<Page> buildSourcePages(const BlockInfo* model);
    // Les memes pour le modele de rang model de sourceTable(), construites une fois.
    const std::vector<const Page*>& sourcePages(int model);
    // Pages de reglages des effets (ARBITRAGES.md, slice 26.B), dans pages() :
    // FX.FILT, FX.COMB, FX.NOISE, FX.DIST, FX.GATE, FX.DROP, FX.FLNG, FX.LFO,
    // FX.DLY, FX.REV, FX.CHOR, FX.EQ. FX.CLIP est hors de pages() (clipPage). effectPage : la page d'un type d'effet
    // (efx::Type), nullptr pour OFF et pour KILL, LOFI et GAIN, qui n'ont
    // qu'un niveau.
    const Page* effectPage(int type);
    // Page FX.CLIP (slice 31.A) quand CLIP est dans la case c (0 a 7) : THR
    // double le seuil, c'est-a-dire la valeur de cette case ; puis KNEE, SHP,
    // ASYM, MIX et GAIN. Hors de pages(), une page par case.
    const Page& clipPage(int c);
    // Le menu des reglages d'un patch : la page de chaque effet pose dans une
    // case, dans l'ordre des cases (un effet pose deux fois : sa premiere
    // case ; un effet sans page est saute), puis la page BUS, toujours la.
    std::vector<const Page*> effectPages(const Patch& patch);
    // Pages de pas (slice 11.B), hors de pages() : 8 pas du LFO `lfo` (0 a 3)
    // par page, `index` de 0 a stepPagesPerLfo - 1. Bandeau « STEP1 9-16 »,
    // le rang du pas pour nom de case. Une case au-dela du nombre de pas du
    // patch se dessine vide.
    inline constexpr int stepPagesPerLfo = lfo::maxSteps / 8;
    const Page& stepPage(int lfo, int index);
    // Page du module STEPS quand aucun LFO n'est en forme step : 8 cases vides.
    const Page& noStepPage();

    // Cadre d'une page (ARBITRAGES.md, slice 13.B, points 2 et 3), a la
    // maniere du Digitone : les points de page et l'encodeur touche.
    struct Marks
    {
        int pages = 0;    // pages que le module parcourt : un point chacune ; moins de 2 : aucun point
        int current = 0;  // rang de la page affichee : son point en carre
        int touched = -1; // encodeur touche, de 0 a 7 ; -1 : aucun
        // Les deux parties au bandeau : « P1:NOM » sur l'ecran gauche, « P2:NOM »
        // sur le droit quand la partie 2 a un nom, la partie visee (0 ou 1) en
        // video inverse. part -1 : le nom du patch seul sur l'ecran droit
        // (images du manuel).
        std::array<std::string, 2> parts{};
        int part = -1;
        // Vrai (slice 14.D, groupe tenu sur le Digitone) : les 8 valeurs
        // chiffrees, en gros, a la place des dessins ; le nom dessous.
        bool values = false;
        // Mention ecrite au bandeau a la place de la valeur de l'encodeur
        // touche (slice 29.D : « CC 23 » a l'assignation d'un reglage).
        std::string notice{};
        // Visee d'un LFO armee (slice 32.B) : mention en video inverse au
        // bandeau de l'ecran droit, sur toutes les pages (« LFO1 DEST ? »).
        std::string aim{};
        // Pad de pas tenu (slice 33.D.2) : bit i, la case i (0 a 7) est
        // verrouillee sur ce pas ; son nom passe en video inverse.
        std::uint8_t locked = 0;
    };
    // Valeur d'un reglage en clair, toujours ecrite (label se tait quand le
    // dessin suffit) : celle que montre l'encodeur touche.
    // Un reglage sans unite s'ecrit a la maniere Elektron (slice 14) : de 0 a
    // 127 (niveau, dose, resonance), de -64 a 63 (panoramique, profondeur a
    // signe) ; durees, Hz, demi-tons et centiemes gardent leur unite.
    std::string valueText(int id, const Patch& patch);
    // Nom long d'une case, pour le bandeau : le titre d'une case de machine
    // (« SWEEP DEPTH »), TUNE, PITCH, MODEL, LEVEL pour la source ; pour les
    // autres reglages, ParamInfo::title (« AMP RELEASE ») ; pour un pas de
    // LFO, un reglage du bus et une case d'effet, un nom pose ici (« LFO1
    // STEP 12 », « DELAY TIME », « FX3 LOFI »). A defaut `name`, le nom
    // ecrit sous le dessin. Dans les signes de l'ecran, 24 au plus.
    std::string longName(int id, std::string_view name, const Patch& patch);

    // La page sur deux ecrans de 256 x 64, 4 cases chacun, bandeau en haut :
    // nom du module a gauche, nom du patch a droite. Les cases d'un groupe
    // partagent un dessin large ; chacune garde son nom et sa valeur dessous,
    // sauf sous un groupe a titre (Page::Group::title).
    // Une case sans reglage reste vide. Avec marks : une colonne de points au
    // bord droit de l'ecran droit, un par page, le courant en carre ; pour
    // l'encodeur touche, le bandeau de l'ecran qui porte l'encodeur (gauche :
    // A a D, droit : E a H) ecrit « NOM LONG=valeur » a la place du nom du
    // patch ou de la partie, et la valeur prend la place du nom sous le dessin.
    void drawPage(screen::Screen& left, screen::Screen& right, const Page& page, const Patch& patch, const Live* live = nullptr, const Marks& marks = {});

    // Pictogramme (v de 0 a 1) et valeur dans un cadre ouvert, coin haut
    // gauche de la vignette en (x, y), pour une page qui ne lit pas un patch
    // (pages TRIG du sequenceur, host/TrigPages.h, slice 33.C.2).
    void drawSignAt(screen::Screen& screen, int x, int y, Sign sign, float v);
    void drawNumberAt(screen::Screen& screen, int x, int y, const std::string& text);

    // Page PERF (ARBITRAGES.md, slice 23) : les macros 1 a 4 des deux
    // parties, ecran gauche pour la partie 1, droit pour la partie 2. Hors
    // des pages d'un patch : elle ne depend pas de la partie visee.
    namespace perf
    {
        inline constexpr int macros = 4; // par partie : une par encodeur
        // Role par rang des patchs livres (SPEC.md, « Macros des patchs livres »).
        inline constexpr std::array<std::string_view, macros> names{"TON", "BITE", "MOVE", "SPACE"};
        // Ligne du haut : la zone de chaque bouton d'ecran de la MK2, dans
        // l'ordre que mr-brain leur donne (sa slice 42 : celui du mode SEQ,
        // le bouton 1 rouvre cette page).
        inline constexpr std::array<std::string_view, 8> zones{"PERF", "SRC", "FLTR", "AMP", "FX", "MOD", "OP", "MTRX"};
    }
    // Vrai si une route du patch part de la macro (0 a 7).
    bool macroRouted(const Patch& patch, int macro);
    // Par ecran : les zones des 4 boutons en haut, « P1 NOM », puis 4 cases
    // (barre, nom, valeur de 0 a 127). Macro sans route : case vide. Partie
    // nulle (eteinte) : ecran vide sous la ligne des zones.
    // `heard` (slice 29) : valeur jouee des macros de chaque partie, celle
    // du moteur, qu'un CC de jeu peut avoir ecartee du patch ; nul : celles
    // du patch.
    using PerfValues = std::array<std::array<float, numMacros>, numParts>;
    void drawPerf(screen::Screen& left, screen::Screen& right, const Patch* first, const Patch* second, const PerfValues* heard = nullptr);
}
