#pragma once

#include <vector>

namespace fx
{

namespace comb
{
    inline constexpr int notes = 37;        // second : de do 2 a do 5 par demi-tons
    inline constexpr double lowHz = 65.406; // do 2
}

/** COMB : ligne a retard accordee, reinjectee a travers un passe-bas. La reinjection monte vite
    en debut de course ; niveau compense (bruit blanc). */
class Comb final
{
public:
    static constexpr float maxFeedback = 0.97f;

    void prepare (double sampleRate);
    /** Reinjection a fond de course, de 0 a 0,99 (miss-tables, slice 26 : `fx.comb.max`). Remis a son defaut par `prepare`. */
    void setMaxFeedback (float amount) noexcept { combMax = amount; }
    /** `amount` de 0 a 1 ; 0 : hors circuit. `note` : demi-tons au-dessus du do 2. */
    void update (float amount, int note) noexcept;
    bool on() const noexcept { return combOn; }
    void process (float& left, float& right) noexcept;

private:
    double rate = 48000.0;
    std::vector<float> combL, combR;
    int combWrite = 0;
    bool combOn = false;
    double combLength = 0.0, combTarget = 0.0;
    float combMax = maxFeedback;
    float combFeedback = 0.0f, combLevel = 1.0f, combDamp = 1.0f, combLowL = 0.0f, combLowR = 0.0f;
};

} // namespace fx
