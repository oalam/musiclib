#include "host/Keyboard.h"

#include <catch2/catch_test_macros.hpp>

namespace keyboard = misstrack::host::keyboard;
namespace cc = misstrack::cc;

TEST_CASE ("clavier : AZERTYUI tourne les encodeurs 1 a 8 a droite, QSDFGHJK a gauche", "[host][keyboard]")
{
    int encoder = -1, direction = 0;
    REQUIRE (keyboard::encoderOf ('A', encoder, direction));
    REQUIRE (encoder == 0);
    REQUIRE (direction == 1);
    REQUIRE (keyboard::encoderOf ('i', encoder, direction)); // minuscule : meme touche
    REQUIRE (encoder == 7);
    REQUIRE (direction == 1);
    REQUIRE (keyboard::encoderOf ('Q', encoder, direction));
    REQUIRE (encoder == 0);
    REQUIRE (direction == -1);
    REQUIRE (keyboard::encoderOf ('k', encoder, direction));
    REQUIRE (encoder == 7);
    REQUIRE (direction == -1);
    REQUIRE (keyboard::encoderOf ('U', encoder, direction));
    REQUIRE (encoder == 6); // case 7
}

TEST_CASE ("clavier : les touches des boutons et les autres ne tournent rien ; message relatif autour de 64", "[host][keyboard]")
{
    int encoder = -1, direction = 0;
    for (const int key : { (int) keyboard::holdA, (int) keyboard::holdB, (int) 'C', (int) ' ', (int) '1', 0 })
        REQUIRE_FALSE (keyboard::encoderOf (key, encoder, direction));
    REQUIRE (encoder == -1);
    REQUIRE (keyboard::relative (keyboard::stepsPerPoll) == cc::relativeCenter + 8);
    REQUIRE (keyboard::relative (-keyboard::stepsPerPoll) == 56);
    REQUIRE (cc::encoderFirst + keyboard::encoders - 1 == cc::encoderLast);
}
