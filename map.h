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
    CANALS,
    GEYSERS,
    CRUCIBLE,
    BRIDGES,
    KILN,
    INFERNO_ARENA,
    RANDOM
};

inline constexpr std::size_t MAP_TYPE_COUNT = 14;       // разом із RANDOM

std::string getMapName(MapType type);

// Перешкоди на карті: звичайний вектор прямокутників під коротшою назвою
using Obstacles = std::vector<sf::RectangleShape>;

// Кущ: не заважає їхати і стріляти, але ховає танк
struct Bush {
    sf::Vector2f center;
    float radius;
};

// Решітка в підлозі, з якої раз на кілька секунд б'є вогонь (fire_ground.cpp)
struct Vent {
    sf::Vector2f center;
    float delay;                        // зсув циклу в секундах, щоб решітки не працювали разом
    float radius = 44.0f;
};

// Усе, з чого складається поле бою
struct BattleMap {
    Obstacles obstacles;
    std::vector<Bush> bushes;
    std::vector<sf::FloatRect> lava;    // проїхати можна, але танк горить. Кулі пролітають
    std::vector<Vent> vents;
    sf::Color groundColor = sf::Color(30, 30, 30);
    bool isSteel = false;               // сталева підлога і блоки з заклепками
    bool isFire = false;                // те саме, але розжарене: ливарня

    // Чи сховає кущ танк, центр якого в цій точці
    bool isInBush(sf::Vector2f point) const;

    // Чи тут небезпечно стояти: лава або решітка
    bool isHot(sf::Vector2f point) const;
};

// Створює вибрану карту. Для RANDOM карта вибирається випадково
BattleMap createMap(MapType type);

#endif // MAP_H
