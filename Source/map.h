#ifndef MAP_H
#define MAP_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include <vector>

// Тема розділу: від неї залежать кольори, підлога і небезпеки
enum class Theme {
    STEEL,
    FIRE,
    ELECTRIC,
    ICE
};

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
    SUBSTATION,
    RELAYS,
    GENERATORS,
    SWITCHYARD,
    TURBINES,
    OVERLOAD,
    ICEBOX,
    PIPELINE,
    WAREHOUSE,
    FROST_GATE,
    GLACIER,
    RANDOM
};

inline constexpr std::size_t MAP_TYPE_COUNT = 25;       // разом із RANDOM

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

// У якому стані зараз паркан чи плита. Змінює його ElectricGround
enum class ElectricState {
    OFF,
    WARNING,                            // ось-ось увімкнеться
    ON
};

// Коли саме паркан чи плита під струмом. За цим боти знають, чи встигнуть проїхати
struct ElectricTimer {
    float onIn = 0.0f;                  // через скільки секунд увімкнеться, 0 - уже ввімкнено
    float offIn = 0.0f;                 // через скільки після цього вимкнеться, рахуючи від зараз

    bool isLiveAfter(float seconds) const { return seconds >= onIn && seconds < offIn; }
};

// Електричний паркан між двома стовпами
struct Fence {
    sf::Vector2f start;                 // паркан рівний: горизонтальний або вертикальний
    sf::Vector2f end;
    float delay;                        // зсув циклу в секундах
    ElectricState state = ElectricState::OFF;
    ElectricTimer timer{};

    sf::FloatRect getBounds() const;
};

// Плита в підлозі, що б'є струмом: танк стає повільним, як від EMP
struct ShockPlate {
    sf::FloatRect area;
    float delay;
    float drainTime = 0.0f;             // скільки секунд плита ще не працює, бо бос забрав її заряд
    ElectricState state = ElectricState::OFF;
    ElectricTimer timer{};
};

// Усе, з чого складається поле бою
struct BattleMap {
    Obstacles obstacles;
    std::vector<Bush> bushes;
    std::vector<sf::FloatRect> lava;    // проїхати можна, але танк горить. Кулі пролітають
    std::vector<Vent> vents;
    std::vector<Fence> fences;
    std::vector<ShockPlate> plates;
    sf::Color groundColor = sf::Color(30, 30, 30);
    bool isSteel = false;               // сталева підлога і блоки з заклепками
    Theme theme = Theme::STEEL;

    // Чи сховає кущ танк, центр якого в цій точці
    bool isInBush(sf::Vector2f point) const;

    // Чи тут гаряче: лава або решітка. Струм рахується окремо, бо він то є, то немає
    bool isHot(sf::Vector2f point) const;

    // Чи вдарить струм танк, який за seconds секунд займатиме прямокутник body
    bool willShock(const sf::FloatRect& body, float seconds) const;

    bool isInLiveFence(sf::Vector2f point) const;
    bool isOnLivePlate(sf::Vector2f point) const;
    std::size_t countLive() const;      // скільки парканів і плит зараз під струмом
};

// Створює вибрану карту. Для RANDOM карта вибирається випадково
BattleMap createMap(MapType type);

#endif // MAP_H
