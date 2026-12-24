#pragma once

#include <vector>

// Retour a la frequence de sortie apres un calcul surechantillonne : filtre
// passe-bas (sinus cardinal fenetre) puis un echantillon garde sur `factor`.
namespace misstables
{
    class Decimator
    {
    public:
        explicit Decimator(int factor);

        // in : frames * factor echantillons ; out : frames echantillons.
        void process(const float* in, float* out, int frames);

        // Vide l'historique.
        void reset();

        int factor() const { return factor_; }

        // Le passe-bas : 32 * factor - 1 coefficients de somme 1, coupure a
        // 0,45 de la cadence basse. Vide pour factor <= 1.
        static std::vector<float> design(int factor);

    private:
        int factor_;
        std::vector<float> taps_;
        std::vector<float> work_; // historique (taps - 1) puis le bloc
    };

    // Le chemin inverse : d'un calcul a la cadence de sortie vers la cadence
    // surechantillonnee (un bloc qui tourne a 48 kHz dans le moteur, slice
    // 6.H). Meme passe-bas, applique entre les echantillons.
    class Interpolator
    {
    public:
        explicit Interpolator(int factor);

        // in : frames echantillons (frames <= blockSize) ; out : frames * factor.
        void process(const float* in, float* out, int frames);
        void reset();

        int factor() const { return factor_; }

    private:
        int factor_;
        std::vector<float> taps_; // passe-bas, gain factor
        std::vector<float> work_; // historique (31 echantillons) puis le bloc
    };
}
