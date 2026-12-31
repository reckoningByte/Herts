#include <cstdlib>
#include <ctime>
#include "game.h"

int main() {
    // Щоб випадкові числа були різними при кожному запуску
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    Game game;
    game.run();

    return 0;
}
