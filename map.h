#ifndef MAP_H
#define MAP_H

#include <SFML/Graphics.hpp>
#include <vector>

// Типи карт. Порядок такий самий, як у списку назв у меню (setup_menu.cpp)
enum class MapType {
    CROSS,
    BUNKERS,
    RANDOM
};

// Перешкоди на карті: звичайний вектор прямокутників під коротшою назвою
using Obstacles = std::vector<sf::RectangleShape>;

// Створює перешкоди вибраної карти. Для RANDOM карта вибирається випадково
Obstacles createMap(MapType type);

#endif // MAP_H
