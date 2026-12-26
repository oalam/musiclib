#include "app/MainComponent.h"

#include "host/Keys.h" // libs/host/ : les touches des encodeurs
#include "host/PatchBrowser.h"
#include "host/Session.h"

#include <filesystem>

#if JUCE_MAC
 #include <CoreGraphics/CoreGraphics.h>
#endif

namespace misstables
{

namespace
{
    const juce::Colour background { 0xff101012 };
    const juce::Colour ink { 0xffe8e8e8 };
    const juce::Colour warning { 0xffff6b5a };
    const juce::Colour panel { 0xff000000 };
    const juce::Colour pixel { 0xffe8f4ff };
    constexpr int margin = 12;
    constexpr int rowH = 24;
    constexpr int keyboardH = 80;

    namespace keys = ::host::keys;

    // Touches 1 et 2 de la rangee des chiffres, par leur place (kVK_ANSI_1,
    // kVK_ANSI_2) : sur un clavier AZERTY elles donnent & et e accent aigu
    // sans Maj, la lecture par caractere ne les reconnaitrait pas.
    constexpr int macPartKey[numParts] { 0x12, 0x13 };
    constexpr int jucePartKey[numParts] { '1', '2' };

    /** Fenetre « Audio / MIDI » : le panneau de JUCE, et au-dessus le canal
        MIDI de chaque partie (SPEC.md, « Slice 9 : deux parties », proposition 7). */
    class SettingsPanel final : public juce::Component
    {
    public:
        SettingsPanel (SynthHost& hostToUse, std::function<void()> onChannelChange)
            : host (hostToUse), changed (std::move (onChannelChange)),
              selector (hostToUse.deviceManager(), 0, 0, 2, 2, true, false, true, false)
        {
            for (int part = 0; part < numParts; ++part)
            {
                auto& label = labels[(std::size_t) part];
                label.setText ("CH " + juce::String (part + 1), juce::dontSendNotification);
                label.setColour (juce::Label::textColourId, ink);
                addAndMakeVisible (label);
                auto& box = boxes[(std::size_t) part];
                for (int channel = 1; channel <= 16; ++channel)
                    box.addItem (juce::String (channel), channel);
                box.setSelectedId (host.channel (part), juce::dontSendNotification);
                box.onChange = [this, part]
                {
                    host.setChannel (part, boxes[(std::size_t) part].getSelectedId());
                    changed();
                };
                addAndMakeVisible (box);
            }
            hint.setText ("part 2 plays its channel once it has a patch; part 1 plays every other channel", juce::dontSendNotification);
            hint.setColour (juce::Label::textColourId, ink);
            hint.setFont (juce::FontOptions (12.0f));
            addAndMakeVisible (hint);
            addAndMakeVisible (selector);
            setSize (520, 420 + rowH + 12);
        }

        void resized() override
        {
            auto area = getLocalBounds();
            auto row = area.removeFromTop (rowH + 12).reduced (margin, 6);
            for (std::size_t part = 0; part < (std::size_t) numParts; ++part)
            {
                labels[part].setBounds (row.removeFromLeft (44));
                boxes[part].setBounds (row.removeFromLeft (64));
                row.removeFromLeft (12);
            }
            hint.setBounds (row);
            selector.setBounds (area);
        }

    private:
        SynthHost& host;
        std::function<void()> changed;
        std::array<juce::Label, numParts> labels;
        std::array<juce::ComboBox, numParts> boxes;
        juce::Label hint;
        juce::AudioDeviceSelectorComponent selector;
    };

    constexpr int valuesKey = 0x09; // code macOS de la touche V : valeurs chiffrees (slice 14.D)

    /** Touche tenue : etat physique lu aupres de macOS par son code de touche ; ailleurs, le suivi de JUCE. */
    bool keyDown (int macKey, int juceKey)
    {
       #if JUCE_MAC
        juce::ignoreUnused (juceKey);
        return CGEventSourceKeyState (kCGEventSourceStateCombinedSessionState, (CGKeyCode) macKey);
       #else
        juce::ignoreUnused (macKey);
        return juce::KeyPress::isKeyCurrentlyDown (juceKey);
       #endif
    }
}

MainComponent::MainComponent (const juce::String& patchArgument)
    : keyboard (host.keyboard(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    randomState = juce::Time::getMillisecondCounter(); // un tirage different a chaque lancement
    for (auto* button : { &audioButton, &patchButton, &reloadButton, &saveButton })
    {
        button->setWantsKeyboardFocus (false); // le clavier reste a la fenetre
        addAndMakeVisible (button);
    }
    saveButton.onClick = [this] { save(); };
    audioButton.onClick = [this] { openAudioSettings(); };
    patchButton.onClick = [this] { choosePatch(); };
    reloadButton.onClick = [this] { if (host.patchFile().existsAsFile()) load (host.patchFile()); };

    oversampling.addItem ("x1", 1);
    oversampling.addItem ("x2", 2);
    oversampling.addItem ("x4", 4);
    oversampling.setSelectedId (host.oversampling(), juce::dontSendNotification);
    oversampling.onChange = [this] { host.setOversampling (oversampling.getSelectedId()); };
    oversampling.setWantsKeyboardFocus (false);
    addAndMakeVisible (oversampling);

    for (auto* label : { &patchLabel, &audioLabel, &midiLabel, &loadLabel, &keysLabel, &errorLabel })
    {
        label->setColour (juce::Label::textColourId, ink);
        label->setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain));
        addAndMakeVisible (label);
    }
    errorLabel.setColour (juce::Label::textColourId, warning);

    keyboard.setAvailableRange (24, 96);
    keyboard.setKeyPressBaseOctave (3); // la rangee du clavier du Mac part de do 2 (note 36)
    // Les touches passent par la fenetre, qui les rend au clavier dessine en mode PLAY seulement.
    keyboard.setWantsKeyboardFocus (false);
    addAndMakeVisible (keyboard);

    // La session du dernier lancement : les deux patchs, les canaux, niveaux et panoramiques.
    // Un chemin en ligne de commande remplace le patch de la partie 1 ; sans patch
    // garde, la partie 1 prend le patch par defaut du moteur et la partie 2 reste eteinte.
    const auto saved = misstables::host::loadSession (settingsPath());
    const auto argument = patchArgument.isNotEmpty() ? juce::File::getCurrentWorkingDirectory().getChildFile (patchArgument) : juce::File();
    errorLabel.setText (host.restore (saved, argument), juce::dontSendNotification);
    remember();

    setSize (2 * screenWidth * scale + 3 * margin,
             margin + screen::Screen::height * scale + margin + rowH + 4 + 8 + 6 * rowH + 8 + keyboardH + margin);
    setWantsKeyboardFocus (true);
    pageChanged();
    startTimerHz (timerHz);
    updateLabels();
}

MainComponent::~MainComponent()
{
    stopTimer();
}

std::filesystem::path MainComponent::settingsPath()
{
    return std::filesystem::path (SynthHost::settingsFolder().getFullPathName().toStdString());
}

void MainComponent::remember()
{
    if (! misstables::host::saveSession (settingsPath(), host.session()) && errorLabel.getText().isEmpty())
        errorLabel.setText ("cannot write session.json", juce::dontSendNotification);
}

void MainComponent::focusPart (int part)
{
    host.setFocus (part); // relache les notes tenues au clavier de la fenetre
    screensStale = true;
    updateLabels();
}

void MainComponent::pollPartKeys()
{
    const auto mods = juce::ModifierKeys::getCurrentModifiersRealtime();
    const bool listening = hasKeyboardFocus (true) && ! mods.isCommandDown() && ! mods.isAltDown() && ! mods.isCtrlDown();
    for (int part = 0; part < numParts; ++part)
    {
        const bool down = listening && keyDown (macPartKey[part], jucePartKey[part]);
        const bool pressed = down && ! partKeyHeld[(std::size_t) part];
        partKeyHeld[(std::size_t) part] = down;
        if (! pressed)
            continue;
        if (part == 1 && mods.isShiftDown())
        {
            // Maj + 2 : la partie 2 s'eteint, la partie 1 reprend tous les canaux.
            host.clearSecond();
            remember();
            screensStale = true;
            updateLabels();
        }
        else if (! mods.isShiftDown())
            focusPart (part);
    }
}

void MainComponent::load (const juce::File& file)
{
    const auto error = host.loadPatch (file);
    errorLabel.setText (error, juce::dontSendNotification);
    screensStale = true;
    if (error.isEmpty())
        remember();
}

void MainComponent::choosePatch()
{
    // Partie 2 encore eteinte : on part du dossier du patch de la partie 1.
    const auto near = host.patchFile().existsAsFile() ? host.patchFile() : host.patchFile (0);
    const auto start = near.existsAsFile() ? near : juce::File::getCurrentWorkingDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Patch", start, "*.json");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& chosen)
                          {
                              if (const auto file = chosen.getResult(); file.existsAsFile())
                                  load (file);
                          });
}

void MainComponent::stepPatch (int direction, bool folder)
{
    // Les retouches non sauvees du patch quitte sont perdues, comme avec Reload.
    // Partie 2 encore eteinte : le voisin du patch de la partie 1 l'allume.
    const auto from = host.patchFile().existsAsFile() ? host.patchFile() : host.patchFile (0);
    const std::filesystem::path current (from.getFullPathName().toStdString());
    const auto next = folder ? misstables::host::siblingFolder (current, direction)
                             : misstables::host::siblingPatch (current, direction);
    if (! next)
        return;
    host.keyboard().allNotesOff (0); // une note tenue au clavier du Mac ne reste pas collee
    host.testNote (false);
    load (juce::File (next->string()));
    updateLabels();
}

void MainComponent::save()
{
    if (! host.partOn (host.focused()))
        return; // partie 2 eteinte : rien a ecrire
    // Le fichier du patch ; un patch sans fichier (celui par defaut du moteur) demande un nom.
    if (host.patchFile().existsAsFile())
    {
        errorLabel.setText (host.savePatch (host.patchFile()), juce::dontSendNotification);
        return;
    }
    chooser = std::make_unique<juce::FileChooser> ("Save patch", juce::File::getCurrentWorkingDirectory().getChildFile ("patch.json"), "*.json");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& chosen)
                          {
                              const auto file = chosen.getResult();
                              if (file == juce::File())
                                  return;
                              const auto error = host.savePatch (file.withFileExtension ("json"));
                              errorLabel.setText (error, juce::dontSendNotification);
                              if (error.isEmpty())
                              {
                                  remember();
                                  screensStale = true; // le nom du patch est dans le bandeau
                              }
                          });
}

void MainComponent::pageChanged()
{
    host.watch (facade.page().ids);
    screensStale = true;
}

void MainComponent::setEditing (bool shouldEdit)
{
    if (editing == shouldEdit)
        return;
    editing = shouldEdit;
    host.keyboard().allNotesOff (0); // les notes tenues au clavier du Mac ne restent pas collees
    host.testNote (false);
    updateLabels();
}

void MainComponent::pollKeyboard()
{
    const auto mods = juce::ModifierKeys::getCurrentModifiersRealtime();
    // Ctrl tenue : l'encodeur change l'effet d'une case de la page FX (Maj n'y compte pas).
    const bool alt = mods.isCtrlDown();
    pollPartKeys();
    // Alt tenue coupe l'edition, sauf sur le module MOD : elle y regle la destination d'une route (slice 8.H).
    const bool option = mods.isAltDown() && facade.routing();
    const bool active = editing && hasKeyboardFocus (true) && ! mods.isCommandDown() && (! mods.isAltDown() || option);
    host.testNote (active && keyDown (keys::mac::space, juce::KeyPress::spaceKey));
    // V tenue (slice 14.D) : les 8 valeurs chiffrees a la place des dessins.
    if (const bool values = active && keyDown (valuesKey, 'V'); values != showValues)
    {
        showValues = values;
        screensStale = true;
    }
    if (! active)
        return;
    // Retour arriere tenue (NO du Digitone) + touche d'encodeur : le reglage revient a son defaut.
    const bool no = ! alt && ! option && keyDown (keys::mac::backspace, juce::KeyPress::backspaceKey);

    // Encodeurs : la touche tenue tourne. Les deux sens tenus ensemble s'annulent.
    for (int i = 0; i < keys::encoders; ++i)
    {
        const int steps = keys::stepsPerPoll
                        * ((keyDown (keys::mac::turnRight[i], keys::turnRight[i]) ? 1 : 0)
                           - (keyDown (keys::mac::turnLeft[i], keys::turnLeft[i]) ? 1 : 0));
        if (no)
        {
            if (keyDown (keys::mac::turnRight[i], keys::turnRight[i]) || keyDown (keys::mac::turnLeft[i], keys::turnLeft[i]))
            {
                touchTicks = 0;
                if (facade.touch (i))
                    screensStale = true;
                if (const auto change = facade.reset (i, host.currentPatch()))
                    apply ({ *change });
            }
            continue;
        }
        // Encodeur tourne = encodeur touche (slice 13.B) : sa valeur sous le dessin, son nom long au bandeau.
        if (steps != 0)
        {
            touchTicks = 0;
            if (facade.touch (i))
                screensStale = true;
        }
        if (const auto change = facade.turn (i, steps, mods.isShiftDown() && ! alt, host.currentPatch(), alt, option))
        {
            // Geste MDL : changer de modele remet les cases aux defauts d'une machine.
            const auto more = host::Facade::alongWith (*change, host.currentPatch());
            host.setParam (change->id, change->value);
            for (const auto& reset : more)
                host.setParam (reset.id, reset.value);
            screensStale = true;
        }
    }
}

void MainComponent::apply (const std::vector<host::Facade::Change>& changes)
{
    for (const auto& change : changes)
        host.setParam (change.id, change.value);
    if (! changes.empty())
        screensStale = true;
}

bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    const int code = key.getKeyCode();
    if (key.getModifiers().isCommandDown())
    {
        if (code == 's' || code == 'S')
        {
            save();
            return true;
        }
        return false; // Cmd + Q et les autres raccourcis du systeme
    }
    if (code == juce::KeyPress::tabKey)
    {
        setEditing (! editing);
        return true;
    }
    // Gestes de page (slice 14.D), Ctrl pour touche de groupe, en EDIT :
    // Ctrl + Retour arriere, la page a l'etat sauve ; avec Maj, aux defauts ;
    // Ctrl + Entree, tirage au hasard, nouveau a chaque appui.
    if (editing && key.getModifiers().isCtrlDown() && ! key.getModifiers().isAltDown()
        && (code == juce::KeyPress::backspaceKey || code == juce::KeyPress::returnKey))
    {
        const Patch& patch = host.currentPatch();
        apply (code == juce::KeyPress::returnKey ? facade.pageRandom (patch, randomState)
               : key.getModifiers().isShiftDown() ? facade.pageDefaults (patch)
                                                  : facade.pageSaved (patch, host.savedPatch()));
        return true;
    }
    const bool vertical = code == juce::KeyPress::upKey || code == juce::KeyPress::downKey;
    const bool horizontal = code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey;
    if ((key.getModifiers().isCtrlDown() || key.getModifiers().isAltDown()) && (vertical || horizontal))
    {
        // Ctrl ou Alt + fleches : patch voisin du dossier (gauche / droite), dossier voisin (haut / bas),
        // inverses le 2026-12-26 avec les fleches seules.
        // Alt double Ctrl : macOS garde par defaut Ctrl + fleches pour Mission Control.
        stepPatch (code == juce::KeyPress::downKey || code == juce::KeyPress::rightKey ? 1 : -1, vertical);
        return true;
    }
    // Fleches laterales : module ; verticales : page (inversees le 2026-12-26).
    if (horizontal)
    {
        facade.stepModule (code == juce::KeyPress::rightKey ? 1 : -1);
        pageChanged();
        return true;
    }
    if (vertical)
    {
        facade.stepPage (code == juce::KeyPress::downKey ? 1 : -1);
        pageChanged();
        return true;
    }
    // Touches 1 et 2 (& et e accent aigu en AZERTY, @ avec Maj en QWERTY) :
    // lues par leur place dans pollPartKeys, avalees ici pour eviter le bip.
    if (const auto typed = key.getTextCharacter(); typed == '1' || typed == '2' || typed == '&' || typed == '@' || typed == 0xe9)
        return true;
    if (editing)
        return true; // touches lues tenues (pollKeyboard) : pas de bip du systeme
    return keyboard.keyPressed (key);
}

bool MainComponent::keyStateChanged (bool isKeyDown)
{
    return ! editing && keyboard.keyStateChanged (isKeyDown);
}

void MainComponent::focusLost (FocusChangeType)
{
    host.testNote (false);
}

void MainComponent::openAudioSettings()
{
    // Sortie seule, deux canaux ; les entrees MIDI se cochent dans le meme panneau,
    // sous le canal de chaque partie.
    auto selector = std::make_unique<SettingsPanel> (host, [this] { remember(); updateLabels(); });

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (selector.release());
    options.dialogTitle = "Audio / MIDI";
    options.dialogBackgroundColour = background;
    options.componentToCentreAround = this;
    options.resizable = false;
    options.launchAsync();
}

void MainComponent::timerCallback()
{
    // Tables (slice 12) : l'encodeur TBL parcourt le dossier du patch regarde ;
    // une table que plus aucune partie ne cite quitte la banque.
    facade.setTableFolder (host.tableFolder());
    pollKeyboard();
    host.collectTables();
    // Module STEPS (slice 11.B) : ses pages suivent le patch regarde (forme des LFO, nombre de pas).
    if (facade.follow (host.currentPatch()))
        pageChanged();
    // Encodeur touche : retour au nom 1 s apres le dernier pas.
    if (facade.touched() >= 0 && ++touchTicks > timerHz && facade.release())
        screensStale = true;
    // Valeurs jouees (slice 8.D) : tant qu'une voix sonne, la page se redessine a chaque passage.
    const Live live = host.live();
    if (screensStale || live.sounding || wasSounding)
    {
        screensStale = false;
        wasSounding = live.sounding;
        for (auto& s : screens)
            s.clear();
        const int part = host.focused();
        // Bandeau : « P1:NOM » sur l'ecran gauche, « P2:NOM » sur le droit si la
        // partie 2 joue ou si elle est visee, la partie visee en video inverse.
        icon::Marks marks = facade.marks();
        marks.part = part;
        marks.values = showValues;
        for (int which = 0; which < numParts; ++which)
            marks.parts[(size_t) which] = host.partOn (which) ? host.patchName (which).toStdString()
                                                              : (which == part ? std::string ("OFF") : std::string());
        if (host.partOn (part))
            icon::drawPage (screens[0], screens[1], facade.page(), host.currentPatch(), &live, marks);
        else
            icon::drawPage (screens[0], screens[1], facade.page(), host.currentPatch(), nullptr, marks); // partie 2 eteinte : la page de depart
        repaint (0, 0, getWidth(), margin + screen::Screen::height * scale + margin);
    }
    if (++ticks % 3 == 0)
        updateLabels();
}

void MainComponent::updateLabels()
{
    // La partie visee en tete, l'autre en rappel a droite.
    const int part = host.focused();
    const auto describe = [this] (int which)
    {
        const juce::String tag = "P" + juce::String (which + 1);
        if (! host.partOn (which))
            return tag + ": off";
        const auto file = host.patchFile (which);
        return tag + ": " + host.patchName (which) + (file.existsAsFile() ? "  (" + file.getFileName() + ")" : juce::String ("  (default)"))
             + (which == 1 ? "  ch " + juce::String (host.channel (1)) : juce::String());
    };
    patchLabel.setText ("patch " + describe (part) + (host.modified() ? "  -- modified, Cmd+S to save" : "")
                            + "     |  " + describe (1 - part) + (host.modified (1 - part) ? " *" : ""),
                        juce::dontSendNotification);
    if (auto* window = getTopLevelComponent(); window != nullptr && window != this)
        window->setName (host.modified (0) || host.modified (1) ? "miss-tables *" : "miss-tables");
    keysLabel.setText (editing ? "keys: EDIT   1 2: part   A Z E R T Y U I up / Q S D F G H J K down (Shift: fine)   Ctrl: FX type, TUNE octave, MOD source   Alt: MOD dest (Ctrl+Alt: module)   Space: note   Tab: play   left/right: module   up/down: page   Alt+arrows: patch, folder"
                               : "keys: PLAY   1 2: part (Shift+2: part 2 off)   notes on A W S E D F T G Y H U J K   Tab: edit   left/right: module   up/down: page   Alt+arrows: patch, folder   Cmd+S: save",
                       juce::dontSendNotification);
    audioLabel.setText ("audio: " + host.audioSummary() + (host.rateOk() ? "" : "  -- NOT 48 kHz: out of tune"),
                        juce::dontSendNotification);
    audioLabel.setColour (juce::Label::textColourId, host.rateOk() ? ink : warning);
    midiLabel.setText ("midi in: " + host.midiSummary(), juce::dontSendNotification);

    // Pire bloc : garde 2 s a l'ecran.
    const float peak = host.takePeakLoad();
    if (peak >= peakShown || ++peakAge > 20)
    {
        peakShown = peak;
        peakAge = 0;
    }
    loadLabel.setText ("voices: " + juce::String (host.activeVoices (0)) + " + " + juce::String (host.activeVoices (1)) + " / " + juce::String (numVoices)
                           + "   load: " + juce::String (100.0f * host.load(), 1) + " %"
                           + "   worst: " + juce::String (100.0f * peakShown, 1) + " %",
                       juce::dontSendNotification);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (background);

    // Les deux ecrans de la MK2, cote a cote comme sur la machine, agrandis.
    for (int s = 0; s < 2; ++s)
    {
        const juce::Rectangle<int> area (margin + s * (screenWidth * scale + margin), margin, screenWidth * scale, screen::Screen::height * scale);
        g.setColour (panel);
        g.fillRect (area);
        g.setColour (pixel);
        for (int y = 0; y < screen::Screen::height; ++y)
            for (int x = 0; x < screenWidth; ++x)
                if (screens[(std::size_t) s].get (x, y))
                    g.fillRect (area.getX() + x * scale, area.getY() + y * scale, scale, scale);
    }
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (margin);
    area.removeFromTop (screen::Screen::height * scale + margin);
    auto buttons = area.removeFromTop (rowH + 4);
    audioButton.setBounds (buttons.removeFromLeft (130));
    buttons.removeFromLeft (8);
    patchButton.setBounds (buttons.removeFromLeft (90));
    buttons.removeFromLeft (8);
    reloadButton.setBounds (buttons.removeFromLeft (90));
    buttons.removeFromLeft (8);
    saveButton.setBounds (buttons.removeFromLeft (90));
    buttons.removeFromLeft (8);
    oversampling.setBounds (buttons.removeFromLeft (70));
    area.removeFromTop (8);
    for (auto* label : { &patchLabel, &audioLabel, &midiLabel, &loadLabel, &keysLabel, &errorLabel })
        label->setBounds (area.removeFromTop (rowH));
    area.removeFromTop (8);
    keyboard.setBounds (area);
}

} // namespace misstables
