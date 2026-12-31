#pragma once

#include <map>
#include <optional>
#include "app/SynthHost.h"
#include "host/Facade.h"
#include "host/TrigPages.h"
#include "screen/Screen.h"

#include <array>
#include <cstdint>
#include <memory>
#include <vector>
#include <filesystem>
#include <string_view>

namespace misstables
{

/** Fenetre de l'app (SPEC.md, « 8.C : fenetre du Mac et clavier ») : les deux
    ecrans de la MK2 agrandis sur la page d'un module, l'etat du synthe, le
    choix du patch et du surechantillonnage, le clavier a l'ecran.

    Habillage (ARBITRAGES.md, « Slice 16 », 16.A) : bandeau (etat, afficheur
    des deux patchs, boutons), rang des parties, les deux ecrans dans leur
    cadre avec les huit encodeurs dessines, mode du clavier. Un affichage :
    rien ne s'y regle a la souris hors des boutons d'origine, et la fenetre
    prend le focus clavier d'elle-meme.

    Le clavier du Mac a deux modes, bascule par Tab : PLAY joue les notes,
    EDIT tourne les 8 encodeurs de la page (touches de libs/host/Keys.h) et
    tient une note d'essai a la barre d'espace. Fleches : module et page.
    Ctrl + fleches : patch voisin du dossier (haut / bas), dossier voisin
    (gauche / droite).
    Cmd + S : ecrit le patch.

    Commandes de la MK2 (ARBITRAGES.md, « Slice 21 », 21.A) : mr-brain envoie
    par le port MIDI la partie visee, la zone d'un bouton d'ecran, la page et
    les tours d'encodeur (host/Remote.h). La fenetre les suit dans les deux
    modes du clavier, comme les fleches et les touches d'encodeur.

    Deux parties (SPEC.md, « Slice 9 : deux parties ») : les touches 1 et 2
    choisissent la partie visee, Maj + 2 eteint la partie 2. Pages, clavier
    dessine, changement de patch, Reload et sauvegarde agissent sur la
    partie visee ; l'ecran gauche porte son repere, P1 ou P2. */
class MainComponent final : public juce::Component,
                            private juce::Timer
{
public:
    /** `patchArgument` : chemin donne au lancement, ou vide. */
    explicit MainComponent (const juce::String& patchArgument);
    ~MainComponent() override;

    void paint (juce::Graphics& g) override;
    void paintSchema (juce::Graphics& g); // schema de la voix (slice 16.B)
    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;
    bool keyStateChanged (bool isKeyDown) override;
    void focusLost (FocusChangeType cause) override;

private:
    static constexpr int scale = 2;    // agrandissement des ecrans : 512 x 128 chacun
    static constexpr int screenWidth = 256;
    static constexpr int timerHz = 30; // lecture des touches tenues, dessin des valeurs jouees ; les lignes d'etat a 10 Hz

    void timerCallback() override;
    void updateLabels();
    void pollKeyboard();
    void pollRemote();          // commandes de la MK2 recues par le port (slice 21.A)
    void sendScreens(); // ecrans vers mr-brain, a debit plafonne (slice 21.D)
    // Un encodeur tourne de `steps` pas bruts, au clavier du Mac ou depuis la MK2.
    void turnEncoder (int encoder, int steps, bool fine, bool alt, bool option);
    void setEditing (bool shouldEdit);
    void load (const juce::File& file);
    void choosePatch();
    // Ctrl + fleches : patch ou dossier voisin. Depuis la MK2 (slice 21.E) : `count` patchs
    // plus loin, charge une seule fois ; `skip` : dossier laisse de cote.
    void stepPatch (int direction, bool folder, int count = 1, std::string_view skip = {});
    void save();
    void openAudioSettings();
    void pollPartKeys();        // touches 1 et 2, lues par leur place sur le clavier
    void focusPart (int part);
    void remember();            // ecrit session.json

    static std::filesystem::path settingsPath();

    SynthHost host;
    misstables::host::Facade facade;
    std::array<screen::Screen, 2> screens { screen::Screen (screenWidth), screen::Screen (screenWidth) };
    bool screensStale = true; // la page ou une valeur a change : a redessiner
    bool scopeWasLive = false; // l'oscilloscope tracait au dessin precedent : la queue du resonateur se dessine, puis un trait plat
    icon::PerfValues heardMacros {}; // macros jouees au dessin precedent (slice 29) : la page PERF suit un CC recu
    // Pad de pas tenu (slice 33.D.2) : verrous poses par ce geste, en avance sur
    // l'etat que le fil audio publie ; videe au relache.
    std::map<int, float> stepOverlay;
    host::seq::LockView stepLocks;
    std::string lockNotice; // « LOCKS FULL » : plafond de verrous atteint
    /** Le patch tel que le pas tenu le joue : valeurs verrouillees a la place de
        celles du patch. Rien : aucun pad de pas tenu sur la partie visee. */
    std::optional<Patch> stepPatch() const;
    std::string ccNotice; // mention du bandeau pendant que C est tenue (slice 29.D) : « CC 23 »
    int ccDone = -1;      // encodeur deja traite pendant cet appui
    bool aimKeyHeld = false; // L tenue au passage precedent (slice 32.B)
    bool remoteAim = false;  // AUTO WRITE tenu sur la MK2 (CC 109)
    void aimAt (int encoder); // visee armee : la case de l'encodeur devient la cible du LFO
    bool wasSounding = false; // une voix sonnait au dessin precedent : un dernier dessin retire les curseurs
    bool showValues = false;  // V tenue : les 8 valeurs chiffrees a la place des dessins (slice 14.D)
    std::uint32_t randomState = 0; // etat du tirage de Ctrl + Entree, avance a chaque appui
    void apply (const std::vector<host::Facade::Change>& changes); // ecrit les reglages d'un geste de page
    int touchTicks = 0;       // passages du timer depuis le dernier pas d'encodeur : la case touchee se relache apres 1 s
    void pageChanged();       // la page affichee a change : le fil audio suit ses 8 reglages
    bool editing = false;     // mode du clavier : faux PLAY, vrai EDIT
    bool perfPage = false;    // page PERF affichee : macros des deux parties (slice 23)
    // Page du sequenceur a l'ecran (33.C.2), ouverte et fermee par mr-brain : TRIG1, TRIG2 ou
    // SETUP. Elle prend les deux ecrans et les 8 encodeurs ; pas d'edition sans la MK2.
    host::trig::Page seqPage = host::trig::Page::none;
    host::trig::Turner seqTurner;
    host::seq::TrigView trigShown;
    void turnPerf (int encoder, int steps, bool fine);
    bool browsing = false;    // BROWSE tenu sur la MK2 : la liste des patchs sur l'ecran gauche (slice 21.E)
    std::array<bool, numParts> partKeyHeld {}; // touches 1 et 2 au passage precedent
    std::unique_ptr<juce::LookAndFeel> look; // habillage des boutons (slice 16.A)
    juce::TextButton audioButton { "AUDIO / MIDI" }, patchButton { "PATCH" }, reloadButton { "RELOAD" }, saveButton { "SAVE" };
    juce::ComboBox oversampling;
    juce::Label patchLabel, audioLabel, midiLabel, loadLabel, keysLabel, errorLabel;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;
    float peakShown = 0.0f;
    int peakAge = 0;
    int ticks = 0;
    // Derniers ecrans envoyes a mr-brain, pour n'envoyer que les tranches changees.
    host::screenlink::Pacer screenPacer;
};

} // namespace misstables
