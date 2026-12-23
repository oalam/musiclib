#include "app/MainComponent.h"

namespace misstables
{

namespace
{
    const juce::Colour background { 0xff101012 };
    const juce::Colour ink { 0xffe8e8e8 };
    const juce::Colour warning { 0xffff6b5a };
    constexpr int margin = 12;
    constexpr int rowH = 24;
}

MainComponent::MainComponent (const juce::String& patchArgument)
    : keyboard (host.keyboard(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    for (auto* button : { &audioButton, &patchButton, &reloadButton })
        addAndMakeVisible (button);
    audioButton.onClick = [this] { openAudioSettings(); };
    patchButton.onClick = [this] { choosePatch(); };
    reloadButton.onClick = [this] { if (host.patchFile().existsAsFile()) load (host.patchFile()); };

    oversampling.addItem ("x1", 1);
    oversampling.addItem ("x2", 2);
    oversampling.addItem ("x4", 4);
    oversampling.setSelectedId (host.oversampling(), juce::dontSendNotification);
    oversampling.onChange = [this] { host.setOversampling (oversampling.getSelectedId()); };
    addAndMakeVisible (oversampling);

    for (auto* label : { &patchLabel, &audioLabel, &midiLabel, &loadLabel, &errorLabel })
    {
        label->setColour (juce::Label::textColourId, ink);
        label->setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain));
        addAndMakeVisible (label);
    }
    errorLabel.setColour (juce::Label::textColourId, warning);

    keyboard.setAvailableRange (24, 96);
    keyboard.setKeyPressBaseOctave (3); // la rangee du clavier du Mac part de do 2 (note 36)
    addAndMakeVisible (keyboard);

    // Patch : celui de la ligne de commande, sinon le dernier charge, sinon le patch par defaut du moteur.
    if (patchArgument.isNotEmpty())
        load (juce::File::getCurrentWorkingDirectory().getChildFile (patchArgument));
    else if (const auto last = juce::File (lastPatchFile().loadFileAsString().trim()); last.existsAsFile())
        load (last);

    setSize (760, 300);
    setWantsKeyboardFocus (true);
    startTimerHz (10);
    timerCallback();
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
    const auto file = host.patchFile();
    patchLabel.setText ("patch: " + host.patchName() + (file.existsAsFile() ? "  (" + file.getFileName() + ")" : juce::String ("  (default)")),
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
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (margin);
    auto buttons = area.removeFromTop (rowH + 4);
    audioButton.setBounds (buttons.removeFromLeft (130));
    buttons.removeFromLeft (8);
    patchButton.setBounds (buttons.removeFromLeft (90));
    buttons.removeFromLeft (8);
    reloadButton.setBounds (buttons.removeFromLeft (90));
    buttons.removeFromLeft (8);
    oversampling.setBounds (buttons.removeFromLeft (70));
    area.removeFromTop (8);
    for (auto* label : { &patchLabel, &audioLabel, &midiLabel, &loadLabel, &errorLabel })
        label->setBounds (area.removeFromTop (rowH));
    area.removeFromTop (8);
    keyboard.setBounds (area);
}

} // namespace misstables
