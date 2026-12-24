#pragma once

#include <algorithm>
#include <cmath>

// Enveloppe ADSR : attaque lineaire, chute et relachement exponentiels.
// Les durees sont en secondes ; une chute est le temps pour parcourir 99 %
// du chemin.
namespace misstables
{
    class Adsr
    {
    public:
        void set(float attack, float decay, float sustain, float release, double rate)
        {
            attackStep_ = 1.0f / std::max(1.0f, attack * static_cast<float>(rate));
            decayCoef_ = coef(decay, rate);
            releaseCoef_ = coef(release, rate);
            sustain_ = sustain;
        }

        void gate(bool on) { stage_ = on ? Stage::attack : (stage_ == Stage::idle ? Stage::idle : Stage::release); }

        void reset()
        {
            stage_ = Stage::idle;
            value_ = 0.0f;
        }

        float next()
        {
            switch (stage_)
            {
                case Stage::attack:
                    value_ += attackStep_;
                    if (value_ >= 1.0f)
                    {
                        value_ = 1.0f;
                        stage_ = Stage::decay;
                    }
                    break;
                case Stage::decay: value_ = sustain_ + (value_ - sustain_) * decayCoef_; break;
                case Stage::release:
                    value_ *= releaseCoef_;
                    if (value_ < 1.0e-4f)
                        reset();
                    break;
                case Stage::idle: break;
            }
            return value_;
        }

        float value() const { return value_; }
        // 0 repos, 1 montee, 2 chute puis tenue, 3 relachement (Live::Stage).
        int stage() const { return static_cast<int>(stage_); }
        bool idle() const { return stage_ == Stage::idle; }
        bool releasing() const { return stage_ == Stage::release; }

    private:
        enum class Stage { idle, attack, decay, release };

        static float coef(float seconds, double rate)
        {
            const double samples = static_cast<double>(seconds) * rate;
            return samples < 1.0 ? 0.0f : static_cast<float>(std::exp(-4.6 / samples));
        }

        Stage stage_ = Stage::idle;
        float value_ = 0.0f;
        float attackStep_ = 1.0f;
        float decayCoef_ = 0.0f;
        float releaseCoef_ = 0.0f;
        float sustain_ = 1.0f;
    };
}
