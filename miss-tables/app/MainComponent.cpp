#include "app/MainComponent.h"

#include "host/Keys.h" // libs/host/ : les touches des encodeurs
#include "host/PatchBrowser.h"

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

    // Patch : celui de la ligne de commande, sinon le dernier charge, sinon le patch par defaut du moteur.
    if (patchArgument.isNotEmpty())
        load (juce::File::getCurrentWorkingDirectory().getChildFile (patchArgument));
    else if (const auto last = juce::File (lastPatchFile().loadFileAsString().trim()); last.existsAsFile())
        load (last);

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

juce::File MainComponent::lastPatchFile()
{
    return SynthHost::settingsFolder().getChildFile ("last-patch.txt");
}

void MainComponent::load (const juce::File& file)
{
    const auto error = host.loadPatch (file);
    errorLabel.setText (error, juce::dontSendNotification);
    screensStale = true;
    if (error.isEmpty())
    {
        SynthHost::settingsFolder().createDirectory();
        lastPatchFile().replaceWithText (file.getFullPathName());
    }
}

void MainComponent::choosePatch()
{
    const auto start = host.patchFile().existsAsFile() ? host.patchFile() : juce::File::getCurrentWorkingDirectory();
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
    const std::filesystem::path current (host.patchFile().getFullPathName().toStdString());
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
                                  SynthHost::settingsFolder().createDirectory();
                                  lastPatchFile().replaceWithText (host.patchFile().getFullPathName());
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
    const bool active = editing && hasKeyboardFocus (true) && ! mods.isCommandDown() && ! mods.isAltDown();
    host.testNote (active && keyDown (keys::mac::space, juce::KeyPress::spaceKey));
    if (! active)
        return;

    // Encodeurs : la touche tenue tourne. Les deux sens tenus ensemble s'annulent.
    for (int i = 0; i < keys::encoders; ++i)
    {
        const int steps = keys::stepsPerPoll
                        * ((keyDown (keys::mac::turnRight[i], keys::turnRight[i]) ? 1 : 0)
                           - (keyDown (keys::mac::turnLeft[i], keys::turnLeft[i]) ? 1 : 0));
        if (const auto change = facade.turn (i, steps, mods.isShiftDown() && ! alt, host.currentPatch(), alt))
        {
            host.setParam (change->id, change->value);
            screensStale = true;
        }
    }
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
    const bool vertical = code == juce::KeyPress::upKey || code == juce::KeyPress::downKey;
    const bool horizontal = code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey;
    if ((key.getModifiers().isCtrlDown() || key.getModifiers().isAltDown()) && (vertical || horizontal))
    {
        // Ctrl ou Alt + fleches : patch voisin du dossier (haut / bas), dossier voisin (gauche / droite).
        // Alt double Ctrl : macOS garde par defaut Ctrl + fleches pour Mission Control.
        stepPatch (code == juce::KeyPress::downKey || code == juce::KeyPress::rightKey ? 1 : -1, horizontal);
        return true;
    }
    if (vertical)
    {
        facade.stepModule (code == juce::KeyPress::downKey ? 1 : -1);
        pageChanged();
        return true;
    }
    if (horizontal)
    {
        facade.stepPage (code == juce::KeyPress::rightKey ? 1 : -1);
        pageChanged();
        return true;
    }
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
    // Sortie seule, deux canaux ; les entrees MIDI se cochent dans le meme panneau.
    auto selector = std::make_unique<juce::AudioDeviceSelectorComponent> (
        host.deviceManager(), 0, 0, 2, 2, true, false, true, false);
    selector->setSize (520, 420);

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
    pollKeyboard();
    // Valeurs jouees (slice 8.D) : tant qu'une voix sonne, la page se redessine a chaque passage.
    const Live live = host.live();
    if (screensStale || live.sounding || wasSounding)
    {
        screensStale = false;
        wasSounding = live.sounding;
        for (auto& s : screens)
            s.clear();
        icon::drawPage (screens[0], screens[1], facade.page(), host.currentPatch(), &live);
        repaint (0, 0, getWidth(), margin + screen::Screen::height * scale + margin);
    }
    if (++ticks % 3 == 0)
        updateLabels();
}

void MainComponent::updateLabels()
{
    const auto file = host.patchFile();
    patchLabel.setText ("patch: " + host.patchName() + (file.existsAsFile() ? "  (" + file.getFileName() + ")" : juce::String ("  (default)"))
                            + (host.modified() ? "  -- modified, Cmd+S to save" : ""),
                        juce::dontSendNotification);
    if (auto* window = getTopLevelComponent(); window != nullptr && window != this)
        window->setName (host.modified() ? "miss-tables *" : "miss-tables");
    keysLabel.setText (editing ? "keys: EDIT   A Z E R T Y U I up / Q S D F G H J K down (Shift: fine)   Ctrl: FX type   Space: note   Tab: play   arrows: module, page   Alt+arrows: patch, folder"
                               : "keys: PLAY   notes on A W S E D F T G Y H U J K   Tab: edit   arrows: module, page   Alt+arrows: patch, folder   Cmd+S: save",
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
    loadLabel.setText ("voices: " + juce::String (host.activeVoices()) + " / " + juce::String (numVoices)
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
