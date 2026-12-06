#pragma once

#include "data/ApiClient.h"
#include "data/FolderList.h"
#include "data/FolderSource.h"
#include "data/MediaPaths.h"
#include "engine/SampleCache.h"
#include "engine/SamplePlayer.h"
#include "ui/WaveformView.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <map>

namespace mrsoundz
{

/** Ecran principal : source en haut a gauche (bibliotheque du manifeste ou
    dossier libre du disque), cases a gauche, candidats au centre, forme d'onde
    en bas.

    Fleches haut / bas : sample precedent / suivant, lecture immediate.
    Fleches gauche / droite : case precedente / suivante.
    Espace : rejouer ou arreter. Clic dans la forme d'onde : lire depuis ce point.
    L : boucle au tempo (BPM global et division regles sous la forme d'onde). */
class BrowserView final : public juce::Component,
                          private juce::Timer
{
public:
    BrowserView (SamplePlayer&, SampleCache&);
    ~BrowserView() override;

    void resized() override;
    void paint (juce::Graphics&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void parentHierarchyChanged() override;

private:
    class CellModel;
    class EntryModel;

    void timerCallback() override;

    void loadCells();
    void loadFolderCells();
    void refreshSourceBox();
    void selectSource (const juce::File& folder);
    void addFolder();
    void removeCurrentFolder();
    bool isLibrary() const { return folderRoot == juce::File(); }
    bool sourceAvailable() const;
    juce::String missingMessage() const;
    juce::File fileFor (const Entry&) const;
    void showCell (int row);
    void setEntries (std::vector<Entry>);
    void playRow (int row, double startSeconds = 0.0);
    void start (SampleData::Ptr, double startSeconds);
    void preloadAround (int row);
    void sampleLoaded (const juce::File&, bool ok);
    void setStatus (const juce::String&, bool isError = false);
    void applyLoop();
    double loopSeconds() const;
    static int step (juce::ListBox&, int delta);

    SamplePlayer& player;
    SampleCache& cache;
    MediaPaths paths;
    ApiClient api;
    FolderList folderList;
    juce::File folderRoot;       // vide : bibliotheque du manifeste
    int generation = 0;          // change a chaque changement de source

    std::vector<Cell> cells;
    std::vector<Entry> entries;
    std::map<juce::String, std::vector<Entry>> entriesByFolder;
    juce::String currentFolder;
    juce::File currentFile;      // sample selectionne
    juce::File pendingFile;      // en attente de decodage pour etre joue
    SampleData::Ptr currentData;
    double currentStart = 0.0;   // point de depart de la lecture en cours, en secondes
    bool playOnSelect = false;   // faux au lancement : pas de son sans geste

    std::unique_ptr<CellModel> cellModel;
    std::unique_ptr<EntryModel> entryModel;
    juce::ComboBox sourceBox;
    juce::TextButton addButton { "+" };
    juce::TextButton removeButton { "-" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::ListBox cellList;
    juce::ListBox sampleList;
    WaveformView waveform;
    juce::Label status;
    juce::ToggleButton loopButton { "Boucle" };
    juce::Slider bpmSlider { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::ComboBox divisionBox;
    juce::ThreadPool scanPool { 1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrowserView)
};

} // namespace mrsoundz
