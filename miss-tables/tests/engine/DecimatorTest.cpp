#include "engine/Decimator.h"

#include "engine/Config.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

using Catch::Approx;
using misstables::Decimator;

namespace
{
    // Amplitude en sortie d'un sinus de frequence f (Hz) entre a 48 kHz * factor.
    float through(int factor, double f)
    {
        Decimator d(factor);
        const int frames = misstables::blockSize;
        std::vector<float> in(static_cast<std::size_t>(frames * factor));
        std::vector<float> out(static_cast<std::size_t>(frames));
        float peak = 0.0f;
        long n = 0;
        for (int block = 0; block < 40; ++block)
        {
            for (auto& x : in)
                x = static_cast<float>(std::sin(2.0 * 3.14159265358979 * f * static_cast<double>(n++) / (48000.0 * factor)));
            d.process(in.data(), out.data(), frames);
            if (block >= 20)
                for (const float y : out)
                    peak = std::max(peak, std::abs(y));
        }
        return peak;
    }
}

TEST_CASE("le facteur 1 recopie")
{
    Decimator d(1);
    const std::vector<float> in{0.1f, -0.2f, 0.3f};
    std::vector<float> out(3);
    d.process(in.data(), out.data(), 3);
    CHECK(out == in);
}

TEST_CASE("le decimateur garde la bande utile et coupe ce qui replierait")
{
    for (const int factor : {2, 4})
    {
        CHECK(through(factor, 1000.0) == Approx(1.0f).margin(0.01));
        CHECK(through(factor, 10000.0) == Approx(1.0f).margin(0.02));
        CHECK(through(factor, 30000.0) < 0.01f); // replierait a 18 kHz
        CHECK(through(factor, 47000.0) < 0.01f); // replierait a 1 kHz
    }
}
