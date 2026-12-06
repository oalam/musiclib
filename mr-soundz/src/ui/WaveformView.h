#pragma once

#include "engine/SampleData.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace mrsoundz
{

/** Forme d'onde du sample courant.

    - Deux couloirs (gauche, droite) si le sample est stereo, un seul sinon.
    - Regle graduee en millisecondes.
    - Zoom a la molette ou au pincement, centre sur le curseur ; defilement
      horizontal pour se deplacer ; double clic pour revenir a la vue entiere.
    - Trace : enveloppe remplie et anticrenelee, puis la courbe du signal
      quand le zoom passe sous deux echantillons par pixel.
    - Clic : lire depuis ce point. */
class WaveformView final : public juce::Component
{
public:
    void setSample (SampleData::Ptr);

    /** Position en secondes du fichier ; negative : tete masquee. */
    void setPlayhead (double seconds);

    /** Zone rejouee par la boucle, en secondes du fichier ; longueur nulle : pas de boucle. */
    void setLoopRegion (double startSeconds, double lengthSeconds);

    /** Clic dans la forme d'onde, en secondes du fichier. */
    std::function<void (double seconds)> onSeek;

    /** Pas de graduation (en ms) pour une duree visible et une largeur donnees :
        1, 2 ou 5 fois une puissance de dix, a 70 pixels au moins l'un de l'autre. */
    static double tickStepMs (double visibleSeconds, int widthPixels);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMagnify (const juce::MouseEvent&, float scaleFactor) override;

private:
    static constexpr int rulerHeight = 18;

    juce::Rectangle<int> waveArea() const { return getLocalBounds().withTrimmedTop (rulerHeight); }
    double timeAt (int x) const;
    float xAt (double seconds) const;
    void setView (double start, double span);
    void zoomAround (int x, double factor);
    void rebuildPeaks();
    void paintRuler (juce::Graphics&) const;
    void paintLane (juce::Graphics&, juce::Rectangle<float> lane, int channel) const;

    SampleData::Ptr sample;
    double viewStart = 0.0;   // secondes
    double viewSpan = 0.0;    // secondes visibles
    std::vector<std::vector<juce::Range<float>>> peaks;   // par couloir, une plage par colonne
    float peakScale = 1.0f;
    double playhead = -1.0;
    double loopStart = 0.0, loopLength = 0.0;
};

} // namespace mrsoundz
