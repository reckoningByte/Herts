#ifndef LOADOUT_H
#define LOADOUT_H

#include <cstddef>
#include <string>

// Чим танк стріляє
enum class WeaponType {
    CLASSIC,
    DOUBLE,
    FLAMETHROWER,
    LASER
};

// На чому танк їздить
enum class HullType {
    TURBO,
    MEDIUM,
    HEAVY
};

inline constexpr std::size_t HULL_COUNT = 3;

// Характеристики корпусу. Щоб змінити баланс, правимо числа в loadout.cpp
struct HullStats {
    std::string name;
    float speed;            // пікселів за кадр
    float rotationSpeed;    // градусів за кадр
    float maxHp;
    float maxNitro;
    float turretScale;      // масштаб вежі: на більшому корпусі вона більша
};

// Номери скінів у Resources::skins
inline constexpr std::size_t GRAY_SKIN = 0;        // боти
inline constexpr std::size_t GREEN_SKIN = 1;
inline constexpr std::size_t BLUE_SKIN = 2;        // гравець

// Усе, що гравець вибирає перед боєм
struct Loadout {
    WeaponType weapon = WeaponType::CLASSIC;
    HullType hull = HullType::MEDIUM;
    std::size_t skin = BLUE_SKIN;
};

const HullStats& getHullStats(HullType type);
std::string getWeaponName(WeaponType type);

#endif // LOADOUT_H
