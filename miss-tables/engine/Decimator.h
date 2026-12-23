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

        int factor() const { return factor_; }

    private:
        int factor_;
        std::vector<float> taps_;
        std::vector<float> work_; // historique (taps - 1) puis le bloc
    };
}
