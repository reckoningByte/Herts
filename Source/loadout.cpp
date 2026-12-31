#include "loadout.h"

const HullStats& getHullStats(HullType type) {
    // static: створюються один раз, при першому виклику
    //                             назва    швидк.  поворот  HP      нітро    вежа
    static const HullStats turbo{  "Turbo",  1.35f,  1.0f,    80.0f, 180.0f,  0.2f };
    static const HullStats medium{ "Medium", 1.0f,   0.8f,   100.0f, 100.0f,  0.2f };
    static const HullStats heavy{  "Heavy",  0.8f,   0.6f,   150.0f,  80.0f,  0.26f };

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
    case WeaponType::FREEZER: return "Freezer";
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
    static const std::vector<std::string> freezer = { "Standard", "", "Dual Jet" };
    static const std::vector<std::string> others = { "Standard" };      // нові версії ще попереду

    switch (type) {
    case WeaponType::CLASSIC: return classic;
    case WeaponType::DOUBLE: return doubleBarrel;
    case WeaponType::FLAMETHROWER: return flamethrower;
    case WeaponType::FREEZER: return freezer;
    default: return others;
    }
}

bool hasWeaponVersion(WeaponType type, std::size_t version) {
    const auto& versions = getWeaponVersions(type);
    return version < versions.size() && !versions[version].empty();
}

std::vector<std::string> getWeaponDescription(WeaponType type, std::size_t version) {
    switch (type) {
    case WeaponType::CLASSIC:
        if (version == BURST) return { "Three quick bullets", "with one press" };
        if (version == AUTO) return { "Hold to fire non-stop.", "Best at close range" };
        return { "One accurate bullet" };
    case WeaponType::DOUBLE:
        if (version == CHARGE_SHOT) return { "Hold longer to shoot", "faster and harder" };
        if (version == EMP) return { "Hit with both bullets:", "enemy is slow, no nitro" };
        return { "Two bullets at once" };
    case WeaponType::FLAMETHROWER:
        if (version == RED_HOT) return { "Keeps its heat", "between attacks" };
        if (version == AFTERBURN) return { "The enemy keeps", "burning after the flame" };
        return { "The longer it burns,", "the more it hurts" };
    case WeaponType::LASER:
        return { "Charge it up, then hit", "for 100 damage" };
    case WeaponType::FREEZER:
        if (version == DUAL_JET) return { "Wide and strong jet, or a", "long one: right click or T" };
        return { "Covers the enemy in ice", "and slows him down" };
    }
    return {};
}

std::string getFullWeaponName(WeaponType type, std::size_t version) {
    if (version == STANDARD) return getWeaponName(type);

    const auto& versions = getWeaponVersions(type);
    if (version < versions.size()) return versions[version] + " " + getWeaponName(type);

    // Версії, яких немає в гаражі: ними воюють лише боси
    return (type == WeaponType::DOUBLE ? "Tesla " : "Inferno ") + getWeaponName(type);
}
