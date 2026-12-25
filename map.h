#ifndef MAP_H
#define MAP_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include <vector>

// Типи карт. Порядок такий самий, як у списку назв MAP_NAMES (map.cpp)
enum class MapType {
    CROSS,
    BUNKERS,
    PILLARS,
    ZIGZAG,
    FORTRESS,
    ARENA,
    FOREST,
    RANDOM
};

inline constexpr std::size_t MAP_TYPE_COUNT = 8;       // разом із RANDOM

std::string getMapName(MapType type);

// Перешкоди на карті: звичайний вектор прямокутників під коротшою назвою
using Obstacles = std::vector<sf::RectangleShape>;

// Кущ: не заважає їхати і стріляти, але ховає танк
struct Bush {
    sf::Vector2f center;
    float radius;
};

// Усе, з чого складається поле бою
struct BattleMap {
    Obstacles obstacles;
    std::vector<Bush> bushes;
    sf::Color groundColor = sf::Color(30, 30, 30);
    bool isSteel = false;               // сталева підлога і блоки з заклепками

    // Чи сховає кущ танк, центр якого в цій точці
    bool isInBush(sf::Vector2f point) const;
};

// Створює вибрану карту. Для RANDOM карта вибирається випадково
BattleMap createMap(MapType type);

#endif // MAP_H
