#include "loadout.h"

const HullStats& getHullStats(HullType type) {
    // static: створюються один раз, при першому виклику
    //                             назва    швидк.  поворот  HP      нітро    вежа
    static const HullStats turbo{  "Turbo",  1.2f,   1.0f,    80.0f, 180.0f,  0.2f };
    static const HullStats medium{ "Medium", 1.0f,   0.8f,   100.0f, 100.0f,  0.2f };
    static const HullStats heavy{  "Heavy",  0.8f,   0.6f,   130.0f,  80.0f,  0.26f };

    switch (type) {
    case HullType::TURBO: return turbo;
    case HullType::HEAVY: return heavy;
    default: return medium;
    }
}

std::string getWeaponName(WeaponType type) {
    switch (type) {
    case WeaponType::DOUBLE: return "Double Barrel";
    case WeaponType::FLAMETHROWER: return "Flamethrower";
    case WeaponType::LASER: return "Laser";
    default: return "Classic";
    }
}

const std::vector<std::string>& getWeaponVersions(WeaponType type) {
    static const std::vector<std::string> classic = { "Standard", "Burst", "Auto" };
    static const std::vector<std::string> doubleBarrel = {
        "Standard", "Charge Shot", "EMP"
        // , "Tesla"        // відкладена. Щоб повернути, досить прибрати // на початку цього рядка
    };
    static const std::vector<std::string> flamethrower = { "Standard", "Red Hot", "Afterburn" };
    static const std::vector<std::string> others = { "Standard" };      // нові версії ще попереду

    switch (type) {
    case WeaponType::CLASSIC: return classic;
    case WeaponType::DOUBLE: return doubleBarrel;
    case WeaponType::FLAMETHROWER: return flamethrower;
    default: return others;
    }
}
