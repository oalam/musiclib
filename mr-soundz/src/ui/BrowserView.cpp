#include "ui/BrowserView.h"

namespace mrsoundz
{

namespace
{
    constexpr int rowHeight = 22;
    constexpr int preloadRadius = 4;

    /** Divisions de la boucle, en temps (noires). */
    struct Division { const char* label; double beats; };
    constexpr Division divisions[] = { { "1/4 temps", 0.25 }, { "1/2 temps", 0.5 }, { "1 temps", 1.0 },
                                       { "2 temps", 2.0 },    { "1 mesure", 4.0 },  { "2 mesures", 8.0 },
                                       { "4 mesures", 16.0 } };
    constexpr int defaultDivision = 2;   // 1 temps

    void paintRowBackground (juce::Graphics& g, juce::ListBox& list, int row, int width, int height, bool selected)
    {
        if (selected)
            g.fillAll (juce::Colour (0xff2f5f9e));
        else if (row % 2 == 1)
            g.fillAll (list.findColour (juce::ListBox::backgroundColourId).brighter (0.04f));
        juce::ignoreUnused (width, height);
    }

    juce::Colour statusColour (const juce::String& status)
    {
        if (status == "keep") return juce::Colour (0xff5fc77a);
        if (status == "drop") return juce::Colour (0xffd9645a);
        return juce::Colours::grey;
    }

    juce::String formatDuration (double seconds)
    {
        return seconds > 0.0 ? juce::String (seconds, 2) + " s" : juce::String();
    }
}

class BrowserView::CellModel final : public juce::ListBoxModel
{
public:
    explicit CellModel (BrowserView& ownerView) : owner (ownerView) {}

    int getNumRows() override { return (int) owner.cells.size(); }

    void paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected) override
    {
        if (row < 0 || row >= getNumRows())
            return;

        const auto& cell = owner.cells[(size_t) row];
        paintRowBackground (g, owner.cellList, row, width, height, selected);
        g.setFont (juce::FontOptions (14.0f));
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.drawText (cell.folder.isEmpty() ? juce::String ("(racine)") : cell.folder, 8, 0, width - 80, height, juce::Justification::centredLeft);
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawText (owner.isLibrary() ? juce::String (cell.selected) + " / " + juce::String (cell.candidates)
                                      : juce::String (cell.candidates),
                    width - 76, 0, 70, height, juce::Justification::centredRight);
    }

    void selectedRowsChanged (int lastRow) override
    {
        if (lastRow >= 0)
            owner.showCell (lastRow);
    }

private:
    BrowserView& owner;
};

class BrowserView::EntryModel final : public juce::ListBoxModel
{
public:
    explicit EntryModel (BrowserView& ownerView) : owner (ownerView) {}

    int getNumRows() override { return (int) owner.entries.size(); }

    void paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected) override
    {
        if (row < 0 || row >= getNumRows())
            return;

        const auto& entry = owner.entries[(size_t) row];
        paintRowBackground (g, owner.sampleList, row, width, height, selected);

        if (entry.status.isNotEmpty())
        {
            g.setColour (statusColour (entry.status));
            g.fillRect (8, height / 2 - 4, 8, 8);
        }

        g.setFont (juce::FontOptions (14.0f));
        g.setColour (juce::Colours::white.withAlpha (entry.selected ? 0.95f : 0.6f));
        g.drawText (entry.name, 26, 0, width - 230, height, juce::Justification::centredLeft);

        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawText (entry.note, width - 200, 0, 40, height, juce::Justification::centredRight);
        g.drawText (entry.bpm > 0 ? juce::String (entry.bpm) + " BPM" : juce::String(),
                    width - 156, 0, 70, height, juce::Justification::centredRight);
        g.drawText (formatDuration (entry.duration), width - 82, 0, 74, height, juce::Justification::centredRight);
    }

    void selectedRowsChanged (int lastRow) override
    {
        if (lastRow >= 0 && owner.playOnSelect)
            owner.playRow (lastRow);
    }

    void listBoxItemClicked (int row, const juce::MouseEvent&) override
    {
        // Clic sur la ligne deja selectionnee : la selection ne change pas, on rejoue.
        if (owner.currentFile == owner.fileFor (owner.entries[(size_t) row]))
            owner.playRow (row);
    }

private:
    BrowserView& owner;
};

BrowserView::BrowserView (SamplePlayer& playerToUse, SampleCache& cacheToUse)
    : player (playerToUse), cache (cacheToUse)
{
    cellModel = std::make_unique<CellModel> (*this);
    entryModel = std::make_unique<EntryModel> (*this);

    for (auto* list : { &cellList, &sampleList })
    {
        list->setRowHeight (rowHeight);
        // Le clavier est gere ici, pas par les listes : les fleches gardent le
        // meme sens quelle que soit la liste cliquee en dernier.
        list->setWantsKeyboardFocus (false);
        list->setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (*list);
    }
    cellList.setModel (cellModel.get());
    sampleList.setModel (entryModel.get());

    waveform.onSeek = [this] (double seconds)
    {
        if (currentData != nullptr)
            start (currentData, seconds);
    };
    addAndMakeVisible (waveform);

    status.setFont (juce::FontOptions (13.0f));
    status.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (status);

    sourceBox.onChange = [this]
    {
        const int index = sourceBox.getSelectedId() - 2;   // id 1 : bibliotheque
        selectSource (index >= 0 && index < folderList.folders().size() ? folderList.folders()[index] : juce::File());
    };
    addButton.setTooltip ("Ajouter un dossier de samples");
    removeButton.setTooltip ("Retirer ce dossier de la liste");
    addButton.onClick = [this] { addFolder(); };
    removeButton.onClick = [this] { removeCurrentFolder(); };
    for (auto* control : std::initializer_list<juce::Component*> { &sourceBox, &addButton, &removeButton })
    {
        control->setWantsKeyboardFocus (false);
        control->setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (*control);
    }

    // Boucle au tempo : BPM global, division, relance par le moteur.
    bpmSlider.setRange (40.0, 300.0, 1.0);
    bpmSlider.setValue (160.0, juce::dontSendNotification);
    bpmSlider.setTextValueSuffix (" BPM");
    bpmSlider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 72, 22);
    for (int i = 0; i < (int) std::size (divisions); ++i)
        divisionBox.addItem (divisions[i].label, i + 1);
    divisionBox.setSelectedId (defaultDivision + 1, juce::dontSendNotification);
    loopButton.setToggleState (player.loopPeriodSeconds() > 0.0, juce::dontSendNotification);
    loopButton.onClick = [this] { applyLoop(); };
    divisionBox.onChange = [this] { applyLoop(); };
    // Rendre le clavier a la fenetre apres une saisie du tempo.
    bpmSlider.onValueChange = [this] { applyLoop(); grabKeyboardFocus(); };
    for (auto* control : std::initializer_list<juce::Component*> { &loopButton, &divisionBox })
    {
        control->setWantsKeyboardFocus (false);
        control->setMouseClickGrabsKeyboardFocus (false);
    }
    addAndMakeVisible (loopButton);
    addAndMakeVisible (bpmSlider);
    addAndMakeVisible (divisionBox);

    folderRoot = folderList.current();
    refreshSourceBox();

    cache.onLoaded = [this] (const juce::File& file, bool ok) { sampleLoaded (file, ok); };

    setWantsKeyboardFocus (true);
    startTimerHz (30);
    loadCells();
}

BrowserView::~BrowserView()
{
    scanPool.removeAllJobs (true, 5000);
    cache.onLoaded = nullptr;
    player.stop();
}

void BrowserView::parentHierarchyChanged()
{
    if (isShowing())
        grabKeyboardFocus();
}

void BrowserView::mouseDown (const juce::MouseEvent&)
{
    grabKeyboardFocus();
}

void BrowserView::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void BrowserView::resized()
{
    auto area = getLocalBounds();
    auto bottom = area.removeFromBottom (28).reduced (8, 2);
    divisionBox.setBounds (bottom.removeFromRight (110));
    bottom.removeFromRight (6);
    bpmSlider.setBounds (bottom.removeFromRight (120));
    bottom.removeFromRight (6);
    loopButton.setBounds (bottom.removeFromRight (80));
    status.setBounds (bottom);
    waveform.setBounds (area.removeFromBottom (juce::jlimit (150, 260, getHeight() / 3)));
    auto left = area.removeFromLeft (juce::jmin (280, area.getWidth() / 3));
    auto bar = left.removeFromTop (30).reduced (2);
    removeButton.setBounds (bar.removeFromRight (26));
    addButton.setBounds (bar.removeFromRight (28).withTrimmedRight (2));
    sourceBox.setBounds (bar.withTrimmedRight (2));
    cellList.setBounds (left);
    sampleList.setBounds (area);
}

void BrowserView::setStatus (const juce::String& text, bool isError)
{
    status.setColour (juce::Label::textColourId, isError ? juce::Colour (0xffffa07a) : juce::Colours::white.withAlpha (0.7f));
    status.setText (text, juce::dontSendNotification);
    if (isError)
        juce::Logger::writeToLog ("mr-soundz : " + text);
}

void BrowserView::refreshSourceBox()
{
    sourceBox.clear (juce::dontSendNotification);
    sourceBox.addItem (juce::String::fromUTF8 ("Biblioth\xc3\xa8que (manifeste)"), 1);
    int id = 2, selected = 1;
    for (const auto& folder : folderList.folders())
    {
        if (folder == folderRoot)
            selected = id;
        sourceBox.addItem (folder.getFileName() + "  -  " + folder.getParentDirectory().getFullPathName(), id++);
    }
    sourceBox.setSelectedId (selected, juce::dontSendNotification);
    removeButton.setEnabled (! isLibrary());
}

void BrowserView::selectSource (const juce::File& folder)
{
    folderList.setCurrent (folder);
    folderRoot = folderList.current();
    refreshSourceBox();

    // Rien de l'ancienne source ne doit rester a l'ecran ni arriver en retard.
    ++generation;
    player.stop();
    pendingFile = currentFile = juce::File();
    currentData = nullptr;
    waveform.setSample (nullptr);
    cells.clear();
    entriesByFolder.clear();
    currentFolder.clear();
    cellList.deselectAllRows();
    cellList.updateContent();
    setEntries ({});
    playOnSelect = false;
    loadCells();
    grabKeyboardFocus();
}

void BrowserView::addFolder()
{
    const auto start = isLibrary() ? juce::File::getSpecialLocation (juce::File::userHomeDirectory) : folderRoot;
    chooser = std::make_unique<juce::FileChooser> ("Ajouter un dossier de samples", start);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto folder = fc.getResult();
                              if (folder.isDirectory())
                              {
                                  folderList.add (folder);
                                  selectSource (folder);
                              }
                          });
}

void BrowserView::removeCurrentFolder()
{
    if (isLibrary())
        return;

    // Retire le dossier de la liste seulement : rien n'est touche sur le disque.
    folderList.remove (folderRoot);
    selectSource (juce::File());
}

bool BrowserView::sourceAvailable() const
{
    return isLibrary() ? paths.available() : folderRoot.isDirectory();
}

juce::String BrowserView::missingMessage() const
{
    return isLibrary() ? "Disque media absent : " + paths.root().getFullPathName()
                       : "Dossier absent : " + folderRoot.getFullPathName();
}

juce::File BrowserView::fileFor (const Entry& entry) const
{
    return isLibrary() ? paths.sampleFile (entry.source) : juce::File (entry.source);
}

double BrowserView::loopSeconds() const
{
    if (! loopButton.getToggleState())
        return 0.0;

    const int index = juce::jlimit (0, (int) std::size (divisions) - 1, divisionBox.getSelectedId() - 1);
    return divisions[index].beats * 60.0 / bpmSlider.getValue();
}

void BrowserView::applyLoop()
{
    const double seconds = loopSeconds();
    player.setLoopPeriod (seconds);
    waveform.setLoopRegion (currentStart, seconds);
}

void BrowserView::loadFolderCells()
{
    if (! sourceAvailable())
    {
        setStatus (missingMessage(), true);
        return;
    }

    setStatus ("Lecture de " + folderRoot.getFullPathName() + "...");
    scanPool.addJob ([safe = juce::Component::SafePointer<BrowserView> (this), root = folderRoot, gen = generation]
    {
        auto scanned = FolderSource::scanFolders (root);
        juce::MessageManager::callAsync ([safe, gen, found = std::move (scanned)]
        {
            if (safe == nullptr || gen != safe->generation)
                return;

            safe->cells = found;
            safe->cellList.updateContent();
            if (safe->cells.empty())
                safe->setStatus ("Aucun fichier audio dans " + safe->folderRoot.getFullPathName(), true);
            else
                safe->cellList.selectRow (0);
        });
    });
}

void BrowserView::loadCells()
{
    if (! isLibrary())
    {
        loadFolderCells();
        return;
    }

    setStatus ("Chargement des cases depuis " + api.baseUrl() + "...");
    api.fetchCells ([this, gen = generation] (ApiResult<Cell> result)
    {
        if (gen != generation)
            return;

        if (! result.ok())
        {
            setStatus (result.error->message + " (lancer scripts/api.py, puis R pour recharger)", true);
            return;
        }

        cells = std::move (result.items);
        juce::Logger::writeToLog ("mr-soundz : " + juce::String ((int) cells.size()) + " cases");
        cellList.updateContent();
        if (! cells.empty())
            cellList.selectRow (0);
        if (! sourceAvailable())
            setStatus (missingMessage(), true);
    });
}

void BrowserView::showCell (int row)
{
    if (row < 0 || row >= (int) cells.size())
        return;

    const auto folder = cells[(size_t) row].folder;
    currentFolder = folder;

    if (const auto found = entriesByFolder.find (folder); found != entriesByFolder.end())
    {
        setEntries (found->second);
        return;
    }

    if (! isLibrary())
    {
        // Dossier libre : lecture directe du disque, un seul niveau.
        entriesByFolder[folder] = FolderSource::listFiles (folder.isEmpty() ? folderRoot : folderRoot.getChildFile (folder));
        setEntries (entriesByFolder[folder]);
        return;
    }

    setEntries ({});
    api.fetchEntries (folder, [this, folder, gen = generation] (ApiResult<Entry> result)
    {
        if (gen != generation)
            return;

        if (! result.ok())
        {
            if (folder == currentFolder)
                setStatus (folder + " : " + result.error->message, true);
            return;
        }

        entriesByFolder[folder] = result.items;
        // Reponse d'une case quittee entre-temps : gardee en cache, pas affichee.
        if (folder == currentFolder)
            setEntries (std::move (result.items));
    });
}

void BrowserView::setEntries (std::vector<Entry> newEntries)
{
    entries = std::move (newEntries);
    sampleList.deselectAllRows();
    sampleList.updateContent();
    sampleList.repaint();

    if (entries.empty())
        return;

    sampleList.selectRow (0);
    if (! playOnSelect)
    {
        // Premier affichage : le premier sample est pret, sans etre joue.
        preloadAround (0);
        playOnSelect = true;
    }
}

void BrowserView::preloadAround (int row)
{
    if (! sourceAvailable())
        return;

    for (int delta = -preloadRadius; delta <= preloadRadius; ++delta)
    {
        const int other = row + delta;
        if (other < 0 || other >= (int) entries.size())
            continue;
        if (const auto file = fileFor (entries[(size_t) other]); file != juce::File())
            cache.preload (file);
    }
}

void BrowserView::playRow (int row, double startSeconds)
{
    if (row < 0 || row >= (int) entries.size())
        return;

    const auto& entry = entries[(size_t) row];
    currentFile = fileFor (entry);
    pendingFile = juce::File();

    if (! sourceAvailable())
    {
        player.stop();
        waveform.setSample (nullptr);
        currentData = nullptr;
        setStatus (missingMessage(), true);
        return;
    }

    if (currentFile == juce::File())
    {
        setStatus ("Source refusee : " + entry.source, true);
        return;
    }

    if (auto data = cache.get (currentFile))
    {
        start (std::move (data), startSeconds);
    }
    else
    {
        // Pas encore en memoire : joue des la fin du decodage, si la selection n'a pas bouge.
        pendingFile = currentFile;
        cache.preload (currentFile);
    }

    preloadAround (row);
}

void BrowserView::start (SampleData::Ptr data, double startSeconds)
{
    currentData = data;
    currentStart = startSeconds;
    waveform.setSample (data);
    applyLoop();
    setStatus (currentFile.getFileName() + "   " + juce::String (data->lengthSeconds(), 2) + " s   "
               + juce::String (data->sampleRate / 1000.0, 1) + " kHz   "
               + juce::String (data->buffer.getNumChannels()) + " ch");
    player.play (std::move (data), startSeconds);
}

void BrowserView::sampleLoaded (const juce::File& file, bool ok)
{
    if (file != pendingFile)
        return;

    pendingFile = juce::File();
    if (auto data = ok ? cache.get (file) : nullptr)
    {
        start (std::move (data), 0.0);
        return;
    }

    player.stop();
    waveform.setSample (nullptr);
    currentData = nullptr;
    setStatus ("Fichier absent ou illisible : " + file.getFullPathName(), true);
}

int BrowserView::step (juce::ListBox& list, int delta)
{
    const int count = list.getListBoxModel() != nullptr ? list.getListBoxModel()->getNumRows() : 0;
    if (count == 0)
        return -1;

    const int row = juce::jlimit (0, count - 1, list.getSelectedRow() + delta);
    list.selectRow (row);
    return row;
}

bool BrowserView::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::upKey)    { step (sampleList, -1); return true; }
    if (key == juce::KeyPress::downKey)  { step (sampleList, 1);  return true; }
    if (key == juce::KeyPress::leftKey)  { step (cellList, -1);   return true; }
    if (key == juce::KeyPress::rightKey) { step (cellList, 1);    return true; }

    if (key == juce::KeyPress::spaceKey)
    {
        if (player.isPlaying())
            player.stop();
        else
            playRow (sampleList.getSelectedRow());
        return true;
    }

    if (key.getTextCharacter() == 'l' || key.getTextCharacter() == 'L')
    {
        loopButton.setToggleState (! loopButton.getToggleState(), juce::dontSendNotification);
        applyLoop();
        return true;
    }

    if (key.getTextCharacter() == 'r' || key.getTextCharacter() == 'R')
    {
        entriesByFolder.clear();
        loadCells();
        return true;
    }

    return false;
}

void BrowserView::timerCallback()
{
    waveform.setPlayhead (player.isPlaying() ? player.positionSeconds() : -1.0);
    player.collectGarbage();
}

} // namespace mrsoundz
