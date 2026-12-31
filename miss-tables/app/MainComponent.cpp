#include "app/MainComponent.h"

#include "host/Keys.h" // libs/host/ : les touches des encodeurs
#include "host/PatchBrowser.h"
#include "host/Schema.h"
#include "host/Session.h"

#include <filesystem>

#if JUCE_MAC
 #include <CoreGraphics/CoreGraphics.h>
#endif

namespace misstables
{

namespace
{
    // Habillage (ARBITRAGES.md, « Slice 16 », 16.A) : fond bleu nuit, cyan pour
    // l'actif et la partie 1, orange pour la partie 2, cadres titres. Les deux
    // ecrans gardent leur noir et leur pixel.
    const juce::Colour background { 0xff070d18 };
    const juce::Colour blockFill { 0xff0d1728 };   // fond d'un cadre
    const juce::Colour hollow { 0xff0a1220 };  // fond de l'afficheur
    const juce::Colour frame { 0xff1c3150 };   // trait d'un cadre
    const juce::Colour buttonFill { 0xff12203a };
    const juce::Colour lit { 0xff17425c };     // fond d'un temoin allume
    const juce::Colour ink { 0xffcfe1f4 };
    const juce::Colour muted { 0xff6f88a6 };
    const juce::Colour cyan { 0xff5fd0ff };
    const juce::Colour orange { 0xfff0a63c };
    const juce::Colour warning { 0xffff6b5a };
    const juce::Colour panel { 0xff000000 };
    const juce::Colour pixel { 0xffe8f4ff };
    constexpr int margin = 12; // fenetre « Audio / MIDI »
    constexpr int rowH = 24;

    // Zones de la fenetre, en points. Largeur fixe de 1112 : deux ecrans de 512,
    // 14 entre eux, centres dans leur cadre.
    constexpr int windowW = 1112, windowH = 678;
    constexpr int screenW = 512, screenH = 128, caseW = 128, screenY = 322;
    constexpr int screenX[2] { 37, 563 };
    const juce::Rectangle<int> statusBox { 14, 14, 330, 76 };
    const juce::Rectangle<int> displayBox { 354, 14, 440, 76 };
    const juce::Rectangle<int> buttonsBox { 804, 14, 294, 76 };
    const juce::Rectangle<int> partsBox { 14, 100, 92, 200 };    // colonne des parties
    const juce::Rectangle<int> schemaBox { 116, 100, 982, 200 }; // schema de la voix (slice 16.B)
    const juce::Rectangle<int> screensBox { 14, 310, 1084, 204 };
    const juce::Rectangle<int> modeBox { 14, 524, 120, 80 };
    const juce::Rectangle<int> keyboardBox { 144, 524, 954, 80 };
    const juce::Rectangle<int> helpBox { 14, 614, 1084, 32 };
    const juce::Rectangle<int> errorBox { 14, 648, 1084, 18 };

    // Places des blocs du schema, dans son cadre. Les operateurs se rangent
    // dans le cadre MATRIX d'apres host::Schema::Place ; le reste est fixe.
    using Schema = misstables::host::Schema;
    constexpr int blockH = 28, opW = 54;
    const juce::Rectangle<int> matrixFrame { 8, 8, 300, 156 };
    const juce::Rectangle<int> outFrame { 790, 30, 184, 120 }; // la sortie et son oscilloscope (16.C)
    // Oscilloscope : sous cette crete (-100 dBFS) la sortie est tenue pour muette ; sous
    // le plancher (-60 dBFS) le trace n'est plus agrandi, pour qu'une queue qui s'eteint
    // retombe sur le trait du milieu au lieu de remplir le cadre de bruit.
    constexpr float scopeSilence = 1.0e-5f, scopeFloor = 1.0e-3f;

    // Cadre MATRIX (slice 16.D) : les operateurs y occupent une a quatre colonnes.
    // Une seule colonne : blocs enrichis (forme d'onde de la table, niveau de
    // sortie). Une ou deux : la grille 4 x 4 tient a gauche. Au-dela, les blocs
    // simples remplissent le cadre.
    constexpr int richW = 108, richH = 30;

    int opColumns (const Schema& schema)
    {
        int columns = 1;
        for (const auto& place : schema.places)
            columns = std::max (columns, place.rank + 1);
        return columns;
    }

    juce::Rectangle<int> opBox (const Schema::Place& place, bool rich)
    {
        if (rich)
            return { matrixFrame.getRight() - 12 - richW, 95 + (2 * place.row - (place.rows - 1)) * 17 - richH / 2, richW, richH };
        const int x = matrixFrame.getRight() - 12 - opW - place.rank * (opW + 16);
        const int centre = 92 + (2 * place.row - (place.rows - 1)) * 18;
        return { x, centre - blockH / 2, opW, blockH };
    }

    juce::Rectangle<int> blockBox (const Schema& schema, int block)
    {
        if (block >= Schema::op1 && block <= Schema::op4)
            return opBox (schema.places[(std::size_t) (block - Schema::op1)], opColumns (schema) == 1);
        if (block >= Schema::env1 && block <= Schema::mod)
            return { 432 + (block - Schema::env1) * 58, 168, 50, blockH };
        switch (block)
        {
            case Schema::src:     return { 240, 168, opW, blockH };
            case Schema::matrix:  return matrixFrame;
            case Schema::mixer:   return { 322, 78, 56, blockH };
            case Schema::filter1: return { 402, 46, 64, blockH };
            case Schema::filter2: return { 402, 110, 64, blockH };
            case Schema::amp:     return { 490, 78, 50, blockH };
            case Schema::reso:    return { 564, 78, 50, blockH };
            case Schema::fx:      return { 638, 78, 50, blockH };
            case Schema::bus:     return { 712, 78, 50, blockH };
            default:              return {};
        }
    }

    /** Trait de `from` a `to`, pointe de fleche a l'arrivee. */
    void drawArrow (juce::Graphics& g, juce::Point<float> from, juce::Point<float> to, float thickness, bool dashed = false)
    {
        const juce::Line<float> line (from, to);
        if (dashed)
        {
            const float dashes[] { 5.0f, 3.0f };
            g.drawDashedLine (line.withShortenedEnd (5.0f), dashes, 2, thickness);
        }
        else
            g.drawLine (line.withShortenedEnd (5.0f), thickness);
        juce::Path head;
        head.addTriangle (0.0f, 0.0f, -7.0f, -3.5f - thickness * 0.4f, -7.0f, 3.5f + thickness * 0.4f);
        g.fillPath (head, juce::AffineTransform::rotation (line.getAngle() - juce::MathConstants<float>::halfPi).translated (to));
    }

    juce::Font condensed (float height) { return juce::Font (juce::FontOptions ("DIN Condensed", "Bold", height)); }
    juce::Font mono (float height) { return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height, juce::Font::plain)); }

    /** Boutons et liste a plat, dans les couleurs des cadres. */
    class Look final : public juce::LookAndFeel_V4
    {
    public:
        Look()
        {
            setColour (juce::TextButton::textColourOffId, ink);
            setColour (juce::TextButton::textColourOnId, ink);
            setColour (juce::ComboBox::backgroundColourId, buttonFill);
            setColour (juce::ComboBox::outlineColourId, frame);
            setColour (juce::ComboBox::textColourId, ink);
            setColour (juce::ComboBox::arrowColourId, muted);
            setColour (juce::PopupMenu::backgroundColourId, blockFill);
            setColour (juce::PopupMenu::textColourId, ink);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, lit);
            setColour (juce::PopupMenu::highlightedTextColourId, ink);
        }

        juce::Font getTextButtonFont (juce::TextButton&, int) override { return condensed (16.0f); }
        juce::Font getComboBoxFont (juce::ComboBox&) override { return condensed (16.0f); }

        void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
        {
            const auto area = b.getLocalBounds().toFloat().reduced (0.5f);
            g.setColour (down ? lit : buttonFill);
            g.fillRoundedRectangle (area, 4.0f);
            g.setColour (over || down ? cyan : frame);
            g.drawRoundedRectangle (area, 4.0f, 1.0f);
        }
    };

    void drawBlock (juce::Graphics& g, juce::Rectangle<int> area, juce::Colour fill)
    {
        g.setColour (fill);
        g.fillRoundedRectangle (area.toFloat(), 6.0f);
        g.setColour (frame);
        g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 6.0f, 1.0f);
    }

    /** Temoin a deux etats : allume, il prend la couleur donnee. */
    void drawPill (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& text, bool on, juce::Colour colour, bool dim = false)
    {
        const auto box = area.toFloat().reduced (0.5f);
        g.setColour (on ? lit : buttonFill);
        g.fillRoundedRectangle (box, 4.0f);
        g.setColour (on ? colour : frame);
        g.drawRoundedRectangle (box, 4.0f, 1.0f);
        g.setColour (dim ? muted.withAlpha (0.6f) : on ? juce::Colours::white : colour);
        g.setFont (condensed (16.0f));
        g.drawText (text, area.translated (0, 2), juce::Justification::centred);
    }

    /** Vignette d'un reglage (engine/Icons, celle des ecrans), dans la couleur donnee. */
    void drawVignette (juce::Graphics& g, int id, const Patch& patch, juce::Point<int> at, juce::Colour colour)
    {
        screen::Screen image (64);
        icon::draw (image, 0, 0, id, patch);
        g.setColour (colour);
        for (int y = 0; y < icon::height; ++y)
            for (int x = 0; x < icon::width; ++x)
                if (image.get (x, y))
                    g.fillRect (at.x + x, at.y + y, 1, 1);
    }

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

    constexpr int ccKey = 0x08; // code macOS de la touche C : assigner un reglage a la table de CC (slice 29.D)
    constexpr int aimKey = 0x25;    // code macOS de la touche L : viser la cible du LFO affiche (slice 32.B)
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
    look = std::make_unique<Look>();
    setLookAndFeel (look.get());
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
        label->setFont (mono (11.0f));
        addAndMakeVisible (label);
    }
    patchLabel.setVisible (false); // les deux patchs sont a l'afficheur du bandeau
    keysLabel.setColour (juce::Label::textColourId, muted);
    keysLabel.setJustificationType (juce::Justification::topLeft);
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

    setSize (windowW, windowH);
    setWantsKeyboardFocus (true);
    pageChanged();
    startTimerHz (timerHz);
    updateLabels();
}

MainComponent::~MainComponent()
{
    stopTimer();
    setLookAndFeel (nullptr);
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

void MainComponent::stepPatch (int direction, bool folder, int count, std::string_view skip)
{
    // Les retouches non sauvees du patch quitte sont perdues, comme avec Reload.
    // Partie 2 encore eteinte : le voisin du patch de la partie 1 l'allume.
    const auto from = host.patchFile().existsAsFile() ? host.patchFile() : host.patchFile (0);
    const std::filesystem::path current (from.getFullPathName().toStdString());
    auto next = folder ? misstables::host::siblingFolder (current, direction, skip)
                       : misstables::host::siblingPatch (current, direction);
    if (! next)
        return;
    for (int i = 1; i < count && ! folder; ++i) // plusieurs crans d'un coup : seul le dernier est charge
        if (const auto further = misstables::host::siblingPatch (*next, direction))
            next = further;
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
    // L tenue (slice 32.B) : sur une page LFOn, arme la visee du LFO affiche ; la premiere
    // touche d'encodeur, sur n'importe quelle page, designe la cible. Arme une fois par appui.
    if (const bool aimDown = active && ! alt && ! option && ! perfPage && keyDown (aimKey, 'L'); aimDown != aimKeyHeld)
    {
        aimKeyHeld = aimDown;
        if (aimDown ? facade.aim() : (! remoteAim && facade.endAim()))
            screensStale = true;
    }
    if (! active)
        return;
    // Retour arriere tenue (NO du Digitone) + touche d'encodeur : le reglage revient a son defaut.
    const bool no = ! alt && ! option && keyDown (keys::mac::backspace, juce::KeyPress::backspaceKey);

    // C tenue + touche d'encodeur (slice 29.D) : le reglage de la case entre dans la table de
    // CC du patch, le bandeau dit son numero ; avec Maj, il en sort. Une fois par appui.
    const bool assigning = ! alt && ! option && ! no && keyDown (ccKey, 'C');
    if (! assigning && ! ccNotice.empty())
    {
        ccNotice.clear();
        ccDone = -1;
        screensStale = true;
    }

    // Encodeurs : la touche tenue tourne. Les deux sens tenus ensemble s'annulent.
    for (int i = 0; i < keys::encoders; ++i)
    {
        if (facade.aimHeld())
        {
            if (keyDown (keys::mac::turnRight[i], keys::turnRight[i]) || keyDown (keys::mac::turnLeft[i], keys::turnLeft[i]))
                aimAt (i);
            continue;
        }
        if (assigning)
        {
            const bool down = keyDown (keys::mac::turnRight[i], keys::turnRight[i]) || keyDown (keys::mac::turnLeft[i], keys::turnLeft[i]);
            if (down && ccDone != i)
            {
                ccDone = i;
                touchTicks = 0;
                facade.touch (i);
                const int id = facade.page().ids[(size_t) i];
                const int number = mods.isShiftDown() ? host.releaseCc (id) : host.assignCc (id);
                ccNotice = number < 0 ? (mods.isShiftDown() ? "NO CC" : "CC FULL")
                                      : (mods.isShiftDown() ? "CC OFF " : "CC ") + std::to_string (number);
                screensStale = true;
            }
            else if (! down && ccDone == i)
                ccDone = -1;
            continue;
        }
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
        turnEncoder (i, steps, mods.isShiftDown() && ! alt, alt, option);
    }
}

void MainComponent::aimAt (int encoder)
{
    // Visee armee : la case de l'encodeur devient la cible du LFO, la page du LFO revient.
    // Cible posee, ou case qui n'est pas une cible : rien d'autre ne tourne tant que la touche est tenue.
    if (const auto changes = facade.aimAt (encoder, host.currentPatch()))
    {
        apply (*changes);
        pageChanged();
    }
}

void MainComponent::turnPerf (int encoder, int steps, bool fine)
{
    // Encodeurs 1 a 4 : macros 1 a 4 de la partie 1 ; 5 a 8 : celles de la partie 2.
    const int part = encoder / icon::perf::macros;
    const int macro = encoder % icon::perf::macros;
    if (encoder < 0 || part >= numParts || ! host.partOn (part) || ! icon::macroRouted (host.patchOf (part), macro))
        return;
    const int id = param::ofMacro (macro);
    const float now = host.patchOf (part).params[(size_t) id];
    // Meme course qu'une case continue d'une page : 1024 pas pour 0 a 1, 8 fois plus avec `fine`.
    const float span = (float) (host::Facade::course * (fine ? host::Facade::fineDivider : 1));
    host.setParamOf (part, id, juce::jlimit (0.0f, 1.0f, now + (float) steps / span));
    screensStale = true;
}

std::optional<Patch> MainComponent::stepPatch() const
{
    if (stepLocks.part < 0 || stepLocks.part != host.focused() || ! host.partOn (stepLocks.part))
        return std::nullopt;
    Patch shown = host.currentPatch();
    for (int slot = 0; slot < host::seq::maxLocks; ++slot)
        if (const int id = stepLocks.params[(size_t) slot]; (stepLocks.locked >> slot & 1u) != 0 && id >= 0 && id < param::count)
            shown.params[(size_t) id] = stepLocks.values[(size_t) slot];
    for (const auto& [id, value] : stepOverlay)
        shown.params[(size_t) id] = value;
    return shown;
}

void MainComponent::turnEncoder (int encoder, int steps, bool fine, bool alt, bool option)
{
    if (perfPage) // clavier du Mac sur la page PERF : memes encodeurs
    {
        if (! alt && ! option)
            turnPerf (encoder, steps, fine);
        return;
    }
    // Encodeur tourne = encodeur touche (slice 13.B) : sa valeur sous le dessin, son nom long au bandeau.
    if (steps != 0)
    {
        touchTicks = 0;
        if (facade.touch (encoder))
            screensStale = true;
    }
    // Pad de pas tenu (slice 33.D.2) : le tour verrouille le reglage sur le pas, le
    // patch ne change pas. Ctrl, Alt et les cases hors de la table des parametres
    // (bus, routes, pas de LFO, effet d'une case) : sans effet pad tenu.
    if (const auto shown = stepPatch())
    {
        if (alt || option)
            return;
        if (const auto change = facade.turn (encoder, steps, fine, *shown); change && change->id < param::count && lockable (change->id))
        {
            host.lockHeldSteps (change->id, change->value);
            stepOverlay[change->id] = change->value;
            screensStale = true;
        }
        return;
    }
    if (const auto change = facade.turn (encoder, steps, fine, host.currentPatch(), alt, option))
    {
        // Geste MDL : changer de modele remet les cases aux defauts d'une machine.
        const auto more = host::Facade::alongWith (*change, host.currentPatch());
        host.setParam (change->id, change->value);
        for (const auto& reset : more)
            host.setParam (reset.id, reset.value);
        screensStale = true;
    }
}

void MainComponent::pollRemote()
{
    using Kind = host::remote::Command::Kind;
    using Scale = host::remote::Command::Scale;
    // Patch charge par son nom depuis le port (slice 28.B) : le moteur le joue deja.
    if (juce::String error; host.adoptRemote (error))
    {
        errorLabel.setText (error, juce::dontSendNotification);
        screensStale = true;
        if (error.isEmpty())
            remember();
        updateLabels();
    }
    host::remote::Command command;
    while (host.takeCommand (command))
    {
        switch (command.kind)
        {
            case Kind::part:
                focusPart (command.index);
                break;
            case Kind::zone:
                seqPage = host::trig::Page::none; // une zone du patch quitte les pages du sequenceur
                perfPage = false;
                facade.pressZone (command.index);
                pageChanged();
                break;
            case Kind::page:
                perfPage = false;
                facade.stepPage (command.steps);
                pageChanged();
                break;
            case Kind::perf: // slice 23 : la page des macros des deux parties
                seqPage = host::trig::Page::none;
                perfPage = true;
                screensStale = true;
                break;
            case Kind::seqPage: // 33.C.2 : TRIG1, TRIG2, SETUP, ou retour aux pages du patch
                seqPage = (host::trig::Page) command.index;
                seqTurner.reset();
                screensStale = true;
                break;
            case Kind::turn:
                if (seqPage != host::trig::Page::none)
                {
                    // Pas bruts seulement (SHIFT : les memes) : chaque case a sa course (host::trig::stepsPer).
                    // SHIFT + `LENGTH` : par multiples de 16, comme `FUNC` sur le Digitone.
                    const int field = host::trig::fieldAt (seqPage, command.index);
                    if (field >= 0 && (command.scale == Scale::raw || command.scale == Scale::fine))
                        if (const int notches = seqTurner.notches (command.index, field, command.steps); notches != 0)
                            host.turnTrig (field == host::seq::field::steps && command.scale == Scale::fine ? host::seq::field::pages : field, notches);
                    break;
                }
                if (perfPage)
                {
                    // Une macro est continue : les pas acceleres, ou les pas fins sous SHIFT.
                    // CONTROL tenu (slice 25) : sans effet sur une macro.
                    if (command.scale == Scale::fast || command.scale == Scale::fine)
                        turnPerf (command.index, command.steps, command.scale == Scale::fine);
                    break;
                }
                // Le patch regarde peut avoir change de pages depuis le dernier passage (STEPS, SRC).
                if (facade.follow (host.currentPatch()))
                    pageChanged();
                if (facade.aimHeld()) // slice 32.B : AUTO WRITE tenu, le premier encodeur tourne designe la cible
                {
                    aimAt (command.index);
                    break;
                }
                // Trois echelles pour un meme geste : fin (SHIFT), sinon les pas
                // acceleres pour une case continue, les pas bruts pour une case a crans.
                // CONTROL tenu (slice 25) : le Ctrl du clavier, pas bruts.
                if (command.scale == Scale::alt)
                    turnEncoder (command.index, command.steps, false, true, false);
                else if (command.scale == Scale::fine)
                    turnEncoder (command.index, command.steps, true, false, false);
                else if ((command.scale == Scale::fast) == facade.continuousAt (command.index, host.currentPatch()))
                    turnEncoder (command.index, command.steps, false, false, false);
                break;
            case Kind::aim: // slice 32.B : AUTO WRITE tenu sur une page LFOn
                remoteAim = command.index != 0;
                if (remoteAim ? (! perfPage && facade.aim()) : (! aimKeyHeld && facade.endAim()))
                    screensStale = true;
                break;
            case Kind::browser: // slice 21.E : BROWSE tenu, la liste des patchs a l'ecran
                browsing = command.index != 0;
                screensStale = true;
                break;
            case Kind::patch: // charge a chaque cran, pour entendre en parcourant
                stepPatch (command.steps, false, std::abs (command.steps));
                break;
            case Kind::family: // les essais ne sont pas proposes depuis la MK2
                stepPatch (command.steps, true, 1, "essais");
                break;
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
    // Page PERF (slice 23) : P l'affiche ou la quitte.
    if ((code == 'p' || code == 'P') && ! key.getModifiers().isAnyModifierKeyDown())
    {
        perfPage = ! perfPage;
        screensStale = true;
        return true;
    }
    // Menu des reglages des effets (slice 26.B) : X tient lieu de SHIFT + FX.
    // Il ouvre la page du premier effet reglable de la chaine ; les fleches
    // verticales passent au suivant ; X de nouveau : retour aux 8 cases.
    if ((code == 'x' || code == 'X') && ! key.getModifiers().isAnyModifierKeyDown())
    {
        perfPage = false;
        // Les pages du menu suivent la chaine du patch regarde.
        facade.follow (host.currentPatch());
        if (facade.fxPagesOpen())
            facade.closeFxPages();
        else
            facade.openFxPages();
        pageChanged();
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
        perfPage = false; // les fleches quittent la page PERF
        facade.stepModule (code == juce::KeyPress::rightKey ? 1 : -1);
        pageChanged();
        return true;
    }
    if (vertical)
    {
        perfPage = false; // les fleches quittent la page PERF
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
    // Focus clavier pris d'office (slice 16.A) : la fenetre au premier plan lit
    // les touches sans qu'on ait a la cliquer. Un dialogue ouvert garde le sien.
    if (auto* peer = getPeer(); peer != nullptr && peer->isFocused() && ! hasKeyboardFocus (true)
                                && juce::Component::getCurrentlyModalComponent() == nullptr)
        grabKeyboardFocus();
    pollRemote();
    host.sendPatchNames (timerHz); // slice 28.C
    host.sendSeqPage (timerHz);    // slice 33.B
    host.sendSeqState (timerHz);   // slice 33.F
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
    // Oscilloscope (slice 16.C) : il trace tant que la partie sonne, queue du resonateur comprise.
    const ScopeFrame trace = host.scope();
    const bool scopeLive = trace.points > 0 && trace.peak > scopeSilence;
    // Page PERF (slice 29) : un CC de jeu deplace une macro sans passer par la fenetre.
    if (const auto heard = host.macros(); heard != heardMacros)
    {
        heardMacros = heard;
        screensStale = screensStale || perfPage;
    }
    if (const auto trig = host.trigView(); ! (trig == trigShown))
    {
        trigShown = trig;
        screensStale = screensStale || seqPage != host::trig::Page::none;
    }
    if (const auto locks = host.stepLocks(); locks != stepLocks)
    {
        // Plafond de verrous atteint pad tenu : mention au bandeau jusqu'au relache.
        if (locks.part >= 0 && locks.refused != stepLocks.refused)
            lockNotice = "LOCKS FULL";
        if (locks.part < 0)
        {
            stepOverlay.clear();
            lockNotice.clear();
        }
        stepLocks = locks;
        screensStale = true;
    }
    if (screensStale || live.sounding || wasSounding || scopeLive || scopeWasLive)
    {
        screensStale = false;
        scopeWasLive = scopeLive;
        wasSounding = live.sounding;
        for (auto& s : screens)
            s.clear();
        const int part = host.focused();
        // Bandeau : « P1:NOM » sur l'ecran gauche, « P2:NOM » sur le droit si la
        // partie 2 joue ou si elle est visee, la partie visee en video inverse.
        icon::Marks marks = facade.marks();
        marks.part = part;
        marks.values = showValues;
        marks.notice = ccNotice.empty() ? lockNotice : ccNotice;
        // Pad de pas tenu (slice 33.D.2) : les cases montrent les valeurs du pas.
        const auto stepShown = stepPatch();
        if (stepShown)
            for (int i = 0; i < 8; ++i)
            {
                const int id = facade.page().ids[(size_t) i];
                bool locked = stepOverlay.count (id) != 0;
                for (int slot = 0; slot < host::seq::maxLocks && ! locked; ++slot)
                    locked = id >= 0 && (stepLocks.locked >> slot & 1u) != 0 && stepLocks.params[(size_t) slot] == id;
                if (locked)
                    marks.locked = (std::uint8_t) (marks.locked | 1u << i);
            }
        if (const int lfo = facade.aiming(); lfo >= 0)
            marks.aim = "LFO" + std::to_string (lfo + 1) + " DEST ?";
        for (int which = 0; which < numParts; ++which)
            marks.parts[(size_t) which] = host.partOn (which) ? host.patchName (which).toStdString()
                                                              : (which == part ? std::string ("OFF") : std::string());
        if (seqPage != host::trig::Page::none && trigShown.track >= 0)
            host::trig::draw (screens[0], screens[1], seqPage, trigShown);
        else if (perfPage)
            icon::drawPerf (screens[0], screens[1], &host.patchOf (0), host.partOn (1) ? &host.patchOf (1) : nullptr, &heardMacros);
        else if (host.partOn (part))
            icon::drawPage (screens[0], screens[1], facade.page(), stepShown ? *stepShown : host.currentPatch(), &live, marks);
        else
            icon::drawPage (screens[0], screens[1], facade.page(), host.currentPatch(), nullptr, marks); // partie 2 eteinte : la page de depart
        if (browsing) // slice 21.E : la liste prend l'ecran gauche, la page reste a droite
        {
            const auto shown = host.patchFile().existsAsFile() ? host.patchFile() : host.patchFile (0);
            screens[0].clear();
            misstables::host::drawPatchList (screens[0],
                                             misstables::host::listPatches (shown.getFullPathName().toStdString()), part);
        }
        repaint (screensBox);
        repaint (schemaBox); // le schema suit le patch et la page (slice 16.B)
    }
    if (++ticks % 3 == 0)
        updateLabels();
    // Ecrans vers mr-brain (slice 21.D) : a debit plafonne, les tranches changees
    // d'abord, les autres redites a tour de role (host/ScreenLink.h, Pacer).
    sendScreens();
}

void MainComponent::sendScreens()
{
    screenPacer.step ({ screens[0].data(), screens[1].data() }, timerHz,
                      [this] (const std::uint8_t* data, int size) { host.sendScreenChunk (data, size); });
}

void MainComponent::updateLabels()
{
    // Afficheur, parties et mode sont peints (paint) : ils suivent l'etat lu ici.
    repaint (displayBox);
    repaint (partsBox);
    repaint (modeBox);
    if (auto* window = getTopLevelComponent(); window != nullptr && window != this)
        window->setName (host.modified (0) || host.modified (1) ? "miss-tables *" : "miss-tables");
    keysLabel.setText (editing ? "1 2: part   A Z E R T Y U I up / Q S D F G H J K down (Shift: fine)   Ctrl: FX / MATRIX type, TUNE octave, MOD source   Alt: MOD dest (Ctrl+Alt: module)\n"
                                 "Space: note   Tab: play   left/right: module   up/down: page   X: FX settings   Alt+arrows: patch, folder   Cmd+S: save"
                               : "1 2: part (Shift+2: part 2 off)   notes on A W S E D F T G Y H U J K\n"
                                 "Tab: edit   left/right: module   up/down: page   X: FX settings   Alt+arrows: patch, folder   Cmd+S: save",
                       juce::dontSendNotification);
    audioLabel.setText ("AUDIO  " + host.audioSummary() + (host.rateOk() ? "" : "  -- NOT 48 kHz: out of tune"),
                        juce::dontSendNotification);
    audioLabel.setColour (juce::Label::textColourId, host.rateOk() ? ink : warning);
    midiLabel.setText ("MIDI   " + host.midiSummary(), juce::dontSendNotification);

    // Pire bloc : garde 2 s a l'ecran.
    const float peak = host.takePeakLoad();
    if (peak >= peakShown || ++peakAge > 20)
    {
        peakShown = peak;
        peakAge = 0;
    }
    loadLabel.setText ("LOAD   " + juce::String (100.0f * host.load(), 1) + " %  worst " + juce::String (100.0f * peakShown, 1) + " %"
                           + "   voices " + juce::String (host.activeVoices (0)) + " + " + juce::String (host.activeVoices (1)) + " / " + juce::String (numVoices),
                       juce::dontSendNotification);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (background);
    for (const auto& area : { statusBox, buttonsBox, partsBox, schemaBox, modeBox })
        drawBlock (g, area, blockFill);
    drawBlock (g, displayBox, hollow);
    drawBlock (g, screensBox, juce::Colour (0xff05080f));

    const int focus = host.focused();
    const juce::Colour partColour[numParts] { cyan, orange };

    // Afficheur : les deux patchs, la partie visee mise en avant comme au bandeau des ecrans.
    for (int part = 0; part < numParts; ++part)
    {
        const bool on = host.partOn (part), aimed = part == focus;
        auto row = displayBox.reduced (12, 6).removeFromTop (32).translated (0, part * 32);
        auto tag = row.removeFromLeft (38).reduced (0, 4);
        const auto colour = on || aimed ? partColour[part] : muted;
        g.setFont (mono (17.0f));
        if (aimed)
        {
            g.setColour (colour);
            g.fillRoundedRectangle (tag.toFloat(), 3.0f);
            g.setColour (hollow);
        }
        else
            g.setColour (colour);
        g.drawText ("P" + juce::String (part + 1), tag, juce::Justification::centred);
        row.removeFromLeft (12);
        const auto file = host.patchFile (part);
        juce::String note = ! on ? juce::String() : file.existsAsFile() ? file.getParentDirectory().getFileName() : juce::String ("default");
        if (on && part == 1)
            note += "  ch " + juce::String (host.channel (1));
        if (on && host.modified (part))
            note += "  modified";
        g.setFont (mono (11.0f));
        g.setColour (on && host.modified (part) ? orange : muted);
        g.drawText (note, row.removeFromRight (170), juce::Justification::centredRight);
        g.setFont (mono (aimed ? 20.0f : 15.0f));
        g.setColour (! on ? muted : aimed ? juce::Colours::white : ink.withAlpha (0.75f));
        g.drawText (on ? host.patchName (part) : juce::String ("OFF"), row, juce::Justification::centredLeft);
    }

    // Parties, en colonne a gauche du schema : temoin de la partie visee,
    // niveau, panoramique et canal de la session (lecture seule), ecrits
    // comme sur les ecrans, de 0 a 127 et de -64 a 63.
    g.setColour (cyan);
    g.setFont (condensed (14.0f));
    g.drawText ("PARTS", partsBox.withHeight (26).translated (0, 3), juce::Justification::centred);
    for (int part = 0; part < numParts; ++part)
    {
        const bool on = host.partOn (part);
        const auto& saved = host.session().parts[(std::size_t) part];
        auto column = partsBox.reduced (11, 0).withTop (partsBox.getY() + 30 + part * 84).withHeight (76);
        drawPill (g, column.removeFromTop (24), "P" + juce::String (part + 1), part == focus, partColour[part], ! on && part != focus);
        column.removeFromTop (5);
        g.setFont (mono (11.0f));
        g.setColour (on ? ink : muted.withAlpha (0.6f));
        const juce::String lines[] { "LVL " + juce::String (juce::roundToInt (saved.level * 127.0f)),
                                     "PAN " + juce::String (juce::jlimit (-64, 63, juce::roundToInt (saved.pan * 64.0f))),
                                     "CH  " + juce::String (host.channel (part)) };
        for (const auto& line : lines)
            g.drawText (line, column.removeFromTop (14), juce::Justification::centredLeft);
    }

    paintSchema (g);

    // Les deux ecrans de la MK2, cote a cote comme sur la machine, agrandis.
    for (int s = 0; s < 2; ++s)
    {
        const juce::Rectangle<int> area (screenX[s], screenY, screenW, screenH);
        g.setColour (panel);
        g.fillRect (area);
        g.setColour (pixel);
        for (int y = 0; y < screen::Screen::height; ++y)
            for (int x = 0; x < screenWidth; ++x)
                if (screens[(std::size_t) s].get (x, y))
                    g.fillRect (area.getX() + x * scale, area.getY() + y * scale, scale, scale);
    }

    // Huit encodeurs sous leur case, avec les deux touches qui les tournent.
    // Sans fin comme ceux de la MK2 : pas d'aiguille, la valeur est sur l'ecran.
    for (int i = 0; i < keys::encoders; ++i)
    {
        const float cx = (float) (screenX[i / 4] + (i % 4) * caseW + caseW / 2);
        const float cy = (float) (screenY + screenH + 8 + 14);
        const bool touched = facade.touched() == i;
        g.setColour (touched ? lit : buttonFill);
        g.fillEllipse (cx - 13.0f, cy - 13.0f, 26.0f, 26.0f);
        g.setColour (touched ? cyan : editing ? muted : frame);
        g.drawEllipse (cx - 13.0f, cy - 13.0f, 26.0f, 26.0f, touched ? 2.0f : 1.5f);
        g.setFont (mono (11.0f));
        g.setColour (editing ? (touched ? cyan : muted) : frame.brighter (0.2f));
        g.drawText (juce::String::charToString ((juce::juce_wchar) keys::turnRight[i]) + " / " + juce::String::charToString ((juce::juce_wchar) keys::turnLeft[i]),
                    juce::Rectangle<float> (cx - 40.0f, cy + 15.0f, 80.0f, 14.0f), juce::Justification::centred);
    }

    // Mode du clavier : Tab bascule.
    auto modes = modeBox.reduced (10, 9);
    drawPill (g, modes.removeFromTop (28), "EDIT", editing, cyan);
    modes.removeFromTop (6);
    drawPill (g, modes.removeFromTop (28), "PLAY", ! editing, cyan);
}

void MainComponent::paintSchema (juce::Graphics& g)
{
    // Le schema de la voix (ARBITRAGES.md, « Slice 16 », 16.B) : la description
    // vient de host::describe, sans JUCE ; ici on ne fait que la peindre.
    const Schema schema = host::describe (host.currentPatch(), facade.moduleName(), facade.page().module);
    const auto origin = schemaBox.getPosition();
    const auto box = [&] (int block) { return blockBox (schema, block).translated (origin.x, origin.y); };
    const auto right = [&] (int block) { const auto b = box (block).toFloat(); return juce::Point<float> (b.getRight(), b.getCentreY()); };
    const auto left = [&] (int block) { const auto b = box (block).toFloat(); return juce::Point<float> (b.getX(), b.getCentreY()); };
    const auto top = [&] (int block) { const auto b = box (block).toFloat(); return juce::Point<float> (b.getCentreX(), b.getY()); };
    const auto bottom = [&] (int block) { const auto b = box (block).toFloat(); return juce::Point<float> (b.getCentreX(), b.getBottom()); };

    // Cadre MATRIX : son trait s'allume quand la matrice a le focus.
    const auto matrix = box (Schema::matrix).toFloat().reduced (0.5f);
    const float dashes[] { 3.0f, 3.0f };
    juce::Path outline;
    outline.addRoundedRectangle (matrix, 6.0f);
    g.setColour (schema.focus == Schema::matrix ? cyan : frame.brighter (0.3f));
    if (schema.focus == Schema::matrix)
        g.strokePath (outline, juce::PathStrokeType (1.5f));
    else
    {
        juce::Path dashed;
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, outline, dashes, 2);
        g.fillPath (dashed);
    }
    g.setColour (cyan);
    g.setFont (condensed (13.0f));
    g.drawText ("MATRIX   " + juce::String (schema.nodes[Schema::matrix].note), box (Schema::matrix).reduced (8, 3).removeFromTop (16).translated (0, 2), juce::Justification::topLeft);

    // Frise des 8 emplacements, sur la ligne du titre : pris en clair, libre
    // en sombre, le plus proche de la position allume.
    const int columns = opColumns (schema);
    const bool rich = columns == 1;
    for (int s = 0; s < numSlots; ++s)
    {
        const juce::Rectangle<int> slot (box (Schema::matrix).getRight() - 8 - (numSlots - s) * 19, box (Schema::matrix).getY() + 4, 17, 14);
        const bool used = schema.slots[(std::size_t) s], near = s == schema.slot;
        g.setColour (near ? lit : used ? buttonFill : hollow);
        g.fillRoundedRectangle (slot.toFloat(), 3.0f);
        g.setColour (near ? cyan : used ? frame.brighter (0.35f) : frame);
        g.drawRoundedRectangle (slot.toFloat().reduced (0.5f), 3.0f, 1.0f);
        g.setColour (near ? juce::Colours::white : used ? ink : muted.withAlpha (0.45f));
        g.setFont (condensed (12.0f));
        g.drawText (juce::String::charToString ((juce::juce_wchar) ('A' + s)), slot.translated (0, 2), juce::Justification::centred);
    }

    // Grille 4 x 4 de la matrice entendue, a gauche tant que les operateurs
    // tiennent en deux colonnes : ligne = source, colonne = cible, la
    // profondeur de 0 a 127 dans la couleur du type.
    if (columns <= 2)
    {
        const int x0 = box (Schema::matrix).getX() + 8, y0 = box (Schema::matrix).getY() + 32, labelW = 14, cw = 28, ch = 20;
        g.setFont (mono (9.0f));
        for (int i = 0; i < numOps; ++i)
        {
            g.setColour (muted);
            g.drawText (juce::String (i + 1), x0 + labelW + i * cw, y0, cw - 2, ch - 2, juce::Justification::centred);
            g.drawText (juce::String (i + 1), x0, y0 + (i + 1) * ch, labelW - 2, ch - 2, juce::Justification::centred);
            for (int to = 0; to < numOps; ++to)
            {
                g.setColour (buttonFill);
                g.fillRoundedRectangle (juce::Rectangle<int> (x0 + labelW + to * cw, y0 + (i + 1) * ch, cw - 2, ch - 2).toFloat(), 3.0f);
            }
        }
        for (const auto& cell : schema.cells)
        {
            const juce::Rectangle<int> at (x0 + labelW + cell.to * cw, y0 + (cell.from + 1) * ch, cw - 2, ch - 2);
            g.setColour (lit.withAlpha (0.7f));
            g.fillRoundedRectangle (at.toFloat(), 3.0f);
            g.setColour (cell.type == CellType::ring ? orange : cell.type == CellType::sync ? ink : cyan);
            g.drawText (juce::String (juce::roundToInt (cell.depth * 127.0f)), at, juce::Justification::centred);
        }
        g.setColour (muted.withAlpha (0.7f));
        g.setFont (mono (8.0f));
        g.drawText ("row: source  col: target", x0, y0 + 5 * ch + 2, 140, 10, juce::Justification::centredLeft);
    }

    // Trajet du signal.
    g.setColour (muted);
    for (int op = 0; op < numOps; ++op)
        if (schema.places[(std::size_t) op].carrier)
            drawArrow (g, right (Schema::op1 + op), left (Schema::mixer), 1.2f);
    if (! schema.nodes[Schema::src].off)
    {
        const auto from = right (Schema::src), to = bottom (Schema::mixer);
        g.drawLine (from.x, from.y, to.x, from.y, 1.2f);
        drawArrow (g, { to.x, from.y }, to, 1.2f);
    }
    drawArrow (g, right (Schema::mixer), left (Schema::filter1), 1.2f);
    if (schema.parallel)
    {
        drawArrow (g, right (Schema::mixer), left (Schema::filter2), 1.2f);
        drawArrow (g, right (Schema::filter1), left (Schema::amp), 1.2f);
    }
    else
        drawArrow (g, bottom (Schema::filter1), top (Schema::filter2), 1.2f);
    drawArrow (g, right (Schema::filter2), left (Schema::amp), 1.2f);
    drawArrow (g, right (Schema::amp), left (Schema::reso), 1.2f);
    drawArrow (g, right (Schema::reso), left (Schema::fx), 1.2f);
    drawArrow (g, right (Schema::fx), left (Schema::bus), 1.2f);
    const auto out = outFrame.translated (origin.x, origin.y);
    drawArrow (g, right (Schema::bus), { (float) out.getX(), right (Schema::bus).y }, 1.2f);
    drawBlock (g, out, hollow);
    g.setColour (cyan);
    g.setFont (condensed (13.0f));
    g.drawText ("OUT", out.reduced (8, 3).translated (0, 2), juce::Justification::topLeft);
    // Oscilloscope (slice 16.C) : une periode de la partie visee, ramenee a sa crete ; la
    // crete s'ecrit en dBFS. Sans son, ou sur une valeur non numerique : le trait du milieu.
    const ScopeFrame trace = host.scope();
    const auto plot = out.reduced (8, 0).withTop (out.getY() + 22).withBottom (out.getBottom() - 8).toFloat();
    const bool sounding = trace.points > 1 && trace.peak > scopeSilence;
    g.setColour (sounding ? ink : muted);
    g.setFont (mono (11.0f));
    g.drawText (sounding ? juce::String (20.0f * std::log10 (trace.peak), 1) + " dBFS" : juce::String ("-- dBFS"),
                out.reduced (8, 3).translated (0, 2), juce::Justification::topRight);
    g.setColour (frame);
    g.drawHorizontalLine ((int) plot.getCentreY(), plot.getX(), plot.getRight());
    if (sounding)
    {
        const float gain = 0.5f * plot.getHeight() / std::max (trace.peak, scopeFloor);
        const auto x = [&] (int c) { return plot.getX() + plot.getWidth() * (float) c / (float) (trace.points - 1); };
        const auto y = [&] (float v) { return plot.getCentreY() - gain * v; };
        juce::Path wave;
        for (int c = 0; c < trace.points; ++c)
        {
            // Une colonne de plusieurs echantillons : du plus bas au plus haut, dans le sens
            // qui prolonge la colonne d'avant.
            const float low = trace.low[(size_t) c], high = trace.high[(size_t) c];
            const bool rising = c == 0 || low >= trace.low[(size_t) c - 1];
            if (c == 0)
                wave.startNewSubPath (x (c), y (rising ? low : high));
            else
                wave.lineTo (x (c), y (rising ? low : high));
            if (high > low)
                wave.lineTo (x (c), y (rising ? high : low));
        }
        g.setColour (host.focused() == 1 ? orange : cyan);
        g.strokePath (wave, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved));
    }

    // Cases de la matrice entendue : cyan PHASE, orange RING, tirets SYNC,
    // epaisseur selon la profondeur, valeur ecrite de 0 a 127.
    for (const auto& cell : schema.cells)
    {
        const float thickness = 1.0f + 2.5f * cell.depth;
        const juce::String value (juce::roundToInt (cell.depth * 127.0f));
        g.setColour (cell.type == CellType::ring ? orange : cyan);
        const auto source = box (Schema::op1 + cell.from).toFloat();
        juce::Point<float> label;
        if (cell.from == cell.to)
        {
            // Reinjection : une boucle au-dessus du bloc.
            juce::Path loop;
            loop.startNewSubPath (source.getX() + 14.0f, source.getY());
            loop.cubicTo (source.getX() + 6.0f, source.getY() - 16.0f, source.getRight() - 6.0f, source.getY() - 16.0f, source.getRight() - 14.0f, source.getY() - 2.0f);
            g.strokePath (loop, juce::PathStrokeType (thickness));
            label = { source.getCentreX(), source.getY() - 17.0f };
        }
        else
        {
            const auto target = box (Schema::op1 + cell.to).toFloat();
            const bool forward = target.getX() > source.getX();
            // Vers la droite : du bord droit au bord gauche. Meme colonne ou retour : de centre a centre, decale.
            const auto from = forward ? juce::Point<float> (source.getRight(), source.getCentreY())
                                      : juce::Point<float> (source.getCentreX() - 10.0f, target.getY() > source.getY() ? source.getBottom() : source.getY());
            const auto to = forward ? juce::Point<float> (target.getX(), target.getCentreY())
                                    : juce::Point<float> (target.getCentreX() - 10.0f, target.getY() > source.getY() ? target.getY() : target.getBottom());
            drawArrow (g, from, to, thickness, cell.type == CellType::sync);
            label = (from + to) * 0.5f + juce::Point<float> (0.0f, -7.0f);
        }
        g.setColour (muted);
        g.setFont (mono (9.0f));
        g.drawText (value, juce::Rectangle<float> (label.x - 14.0f, label.y - 5.0f, 28.0f, 10.0f), juce::Justification::centred);
    }

    // Routes du bloc qui a le focus, en pointille orange.
    g.setColour (orange);
    const float dots[] { 1.5f, 3.0f };
    for (const auto& wire : schema.wires)
    {
        const auto from = top (wire.from);
        const bool sameRow = wire.to >= Schema::env1 && wire.to <= Schema::mod;
        const auto to = sameRow ? top (wire.to) : bottom (wire.to);
        juce::Path path, dotted;
        path.startNewSubPath (from);
        if (sameRow)
            path.quadraticTo ((from.x + to.x) * 0.5f, from.y - 18.0f, to.x, to.y);
        else
            path.lineTo (to);
        juce::PathStrokeType (1.2f).createDashedStroke (dotted, path, dots, 2);
        g.fillPath (dotted);
    }

    // Blocs : allume au focus, sombre quand le module est coupe, lisere orange quand il module.
    g.setColour (cyan);
    g.setFont (condensed (13.0f));
    g.drawText ("MODULATION", juce::Rectangle<int> (origin.x + 362, origin.y + 168, 68, blockH).translated (0, 2), juce::Justification::centredLeft);
    for (int block = 0; block < Schema::blockCount; ++block)
    {
        if (block == Schema::matrix)
            continue;
        const auto& node = schema.nodes[(std::size_t) block];
        const auto area = box (block);
        const bool aimed = block == schema.focus;
        g.setColour (aimed ? lit : node.off ? hollow : buttonFill);
        g.fillRoundedRectangle (area.toFloat(), 4.0f);
        g.setColour (aimed ? cyan : node.modulates ? orange : node.off ? frame : frame.brighter (0.35f));
        g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 4.0f, aimed ? 1.5f : 1.0f);
        g.setColour (aimed ? juce::Colours::white : node.off ? muted.withAlpha (0.55f) : ink);
        g.setFont (condensed (14.0f));
        if (rich && block >= Schema::op1 && block <= Schema::op4)
        {
            // Bloc enrichi : le nom, la forme d'onde de la table, le niveau de sortie en barre.
            const int op = block - Schema::op1;
            g.drawText (juce::String (std::string (host::blockName ((Schema::Block) block))), area.withWidth (42).translated (0, 2), juce::Justification::centred);
            drawVignette (g, param::ofOp (op, op::table), host.currentPatch(), { area.getX() + 42, area.getY() + 1 },
                          aimed ? juce::Colours::white : node.off ? muted.withAlpha (0.45f) : cyan);
            const auto bar = juce::Rectangle<int> (area.getRight() - 6, area.getY() + 3, 3, area.getHeight() - 6);
            g.setColour (frame);
            g.fillRect (bar);
            g.setColour (node.off ? muted : cyan);
            g.fillRect (bar.withTop (bar.getBottom() - juce::roundToInt (juce::jlimit (0.0f, 1.0f, schema.out[(std::size_t) op]) * (float) bar.getHeight())));
            continue;
        }
        const juce::String note (node.note);
        g.drawText (juce::String (std::string (host::blockName ((Schema::Block) block))),
                    note.isEmpty() ? area.translated (0, 2) : area.withTrimmedBottom (9).translated (0, 2), juce::Justification::centred);
        if (note.isNotEmpty())
        {
            g.setColour (muted);
            g.setFont (mono (8.5f));
            g.drawText (note, area.withTrimmedTop (16).reduced (2, 0), juce::Justification::centred);
        }
    }
}

void MainComponent::resized()
{
    auto status = statusBox.reduced (8, 8);
    for (auto* label : { &audioLabel, &midiLabel, &loadLabel })
        label->setBounds (status.removeFromTop (20));

    // Boutons : deux rangs de trois places.
    const auto grid = buttonsBox.reduced (10, 9);
    const int w = (grid.getWidth() - 10) / 3, h = (grid.getHeight() - 6) / 2;
    const auto place = [&] (int column, int row) { return juce::Rectangle<int> (grid.getX() + column * (w + 5), grid.getY() + row * (h + 6), w, h); };
    audioButton.setBounds (place (0, 0));
    patchButton.setBounds (place (1, 0));
    reloadButton.setBounds (place (2, 0));
    saveButton.setBounds (place (0, 1));
    oversampling.setBounds (place (1, 1));

    keyboard.setBounds (keyboardBox);
    keyboard.setKeyWidth ((float) keyboardBox.getWidth() / 43.0f); // do 0 a do 6 : 6 x 7 + 1 touches blanches sur toute la largeur
    keysLabel.setBounds (helpBox);
    errorLabel.setBounds (errorBox);
}

} // namespace misstables
