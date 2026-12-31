#include "levels.h"

namespace {
    // Звичайний суперник: пізно реагує, часто маже і слабо ухиляється.
    // Однаковий на всіх п'яти рівнях першого розділу, різняться лише карти
    const BotSkill SOLDIER{
        12,         // dodgeFrames
        12,         // thinkInterval
        10.0f,      // aimError
        22,         // reactionTime
        70,         // shotPause
        false       // avoidsAim
    };

    // Бос: влучніший, стріляє чергами без зайвих пауз і тікає з лінії вогню
    const BotSkill BOSS{
        15,         // dodgeFrames
        10,         // thinkInterval
        8.0f,       // aimError
        18,         // reactionTime
        0,          // shotPause
        true        // avoidsAim
    };

    // Ливарник: не тримає дистанції, а їде просто на гравця з нітро
    const BotSkill SMELTER{
        26,         // dodgeFrames
        5,          // thinkInterval
        5.0f,       // aimError
        10,         // reactionTime
        0,          // shotPause
        false,      // avoidsAim
        true        // rushes
    };
    const BotSkill FIRE_BOSS{ 30, 4, 3.0f, 6, 0, false, true };

    // Електрик: тримає відстань, добре ухиляється і ловить на EMP та швидкі залпи
    const BotSkill ELECTRICIAN{
        18,         // dodgeFrames
        8,          // thinkInterval
        9.0f,       // aimError
        18,         // reactionTime
        50,         // shotPause
        true        // avoidsAim
    };
    // Бос воює як сильний електрик, а сповільненого гравця ще й доганяє на нітро
    const BotSkill ELECTRIC_BOSS{ 18, 7, 9.0f, 18, 95, true, false, true, true, true, 35.0f };

    // Морозильник: теж підкрадається за стінами, але тримає гравця на краю струменя
    const BotSkill FREEZER_SOLDIER{
        22,         // dodgeFrames
        5,          // thinkInterval
        6.0f,       // aimError
        12,         // reactionTime
        0,          // shotPause
        false,      // avoidsAim
        true        // rushes
    };

    const Loadout SOLDIER_TANK{ WeaponType::CLASSIC, HullType::MEDIUM, GRAY_SKIN };
    const Loadout BOSS_TANK{ WeaponType::CLASSIC, HullType::HEAVY, GRAY_SKIN, AUTO };

    // Танк ливарника. Відрізняються корпусом і версією вогнемета
    Loadout smelterTank(HullType hull, std::size_t version) {
        return { WeaponType::FLAMETHROWER, hull, GRAY_SKIN, version };
    }

    // Здоров'я і швидкість звичайних ботів такі самі, як у гравця на тому ж корпусі
    // (множники 1.0f), відрізняються вони лише в босів
    // armor - яку частку шкоди від куль забирають плити спереду
    // Плити поки вимкнені. Щоб повернути їх, розкоментуйте armor унизу
    TankTraits smelterTraits([[maybe_unused]] float armor) {
        TankTraits traits{ 1.0f, 1.0f, true, sf::Color(255, 190, 165), 1.0f /*, armor */ };
        traits.nitroUse = 0.5f;         // ривки вдвічі довші, ніж у гравця
        return traits;
    }

    // 0.35f - яку частку звичайного часу діє EMP: боса він тримає недовго.
    // Останнє число - витрата нітро: ривок у боса трохи довший, ніж у гравця
    const TankTraits FIRE_BOSS_TRAITS{ 1.39f, 1.0f, true, sf::Color(255, 190, 165), 0.35f, 0.0f, 0.8f };

    Loadout electricTank(HullType hull, std::size_t version) {
        return { WeaponType::DOUBLE, hull, GRAY_SKIN, version };
    }

    const TankTraits ELECTRIC_TRAITS{ 1.0f, 1.0f, false, sf::Color(255, 215, 110) };

    Loadout freezerTank(HullType hull) {
        return { WeaponType::FREEZER, hull, GRAY_SKIN };
    }

    TankTraits freezerTraits() {
        TankTraits traits;
        traits.tint = sf::Color(170, 215, 255);
        traits.nitroUse = 0.5f;         // ривки довші, як і в ливарників
        return traits;
    }

    // Бос не боїться плит: він на них заряджається й лікується (electric_boss.cpp)
    const TankTraits ELECTRIC_BOSS_TRAITS{ 1.3f, 1.1f, true, sf::Color(205, 160, 255), 0.35f };
}

const std::vector<Level>& getLevels() {
    // Щоб додати рівень, достатньо дописати рядок
    static const std::vector<Level> levels = {
        { MapType::CROSS,    SOLDIER_TANK, SOLDIER, {}, false, { 0.00f, 0.80f } },
        { MapType::BUNKERS,  SOLDIER_TANK, SOLDIER, {}, false, { 0.17f, 0.22f } },
        { MapType::PILLARS,  SOLDIER_TANK, SOLDIER, {}, false, { 0.38f, 0.72f } },
        { MapType::ZIGZAG,   SOLDIER_TANK, SOLDIER, {}, false, { 0.55f, 0.12f } },
        { MapType::FORTRESS, SOLDIER_TANK, SOLDIER, {}, false, { 0.74f, 0.88f } },
        { MapType::ARENA,    BOSS_TANK,    BOSS,    { 1.21f }, true,   { 1.00f, 0.35f } },

        // Ливарня
        { MapType::CANALS,   smelterTank(HullType::MEDIUM, STANDARD),  SMELTER, smelterTraits(0.4f), false, { 0.00f, 0.15f } },
        { MapType::GEYSERS,  smelterTank(HullType::TURBO, STANDARD),   SMELTER, smelterTraits(0.35f), false, { 0.20f, 0.80f } },
        { MapType::CRUCIBLE, smelterTank(HullType::MEDIUM, RED_HOT),   SMELTER, smelterTraits(0.4f), false, { 0.38f, 0.20f } },
        { MapType::BRIDGES,  smelterTank(HullType::TURBO, AFTERBURN),  SMELTER, smelterTraits(0.5f), false, { 0.58f, 0.85f } },
        { MapType::KILN,     smelterTank(HullType::HEAVY, RED_HOT),    SMELTER, smelterTraits(0.4f), false, { 0.76f, 0.15f } },
        { MapType::INFERNO_ARENA, smelterTank(HullType::HEAVY, INFERNO), FIRE_BOSS, FIRE_BOSS_TRAITS, true, { 1.00f, 0.50f } },

        // Електростанція
        { MapType::SUBSTATION, electricTank(HullType::MEDIUM, STANDARD),    ELECTRICIAN, ELECTRIC_TRAITS, false, { 0.00f, 0.55f } },
        { MapType::RELAYS,     electricTank(HullType::TURBO, EMP),          ELECTRICIAN, ELECTRIC_TRAITS, false, { 0.17f, 0.10f } },
        { MapType::GENERATORS, electricTank(HullType::MEDIUM, CHARGE_SHOT), ELECTRICIAN, ELECTRIC_TRAITS, false, { 0.36f, 0.35f } },
        { MapType::SWITCHYARD, electricTank(HullType::MEDIUM, EMP),         ELECTRICIAN, ELECTRIC_TRAITS, false, { 0.52f, 0.90f } },
        { MapType::TURBINES,   electricTank(HullType::HEAVY, CHARGE_SHOT),  ELECTRICIAN, ELECTRIC_TRAITS, false, { 0.75f, 0.72f } },
        { MapType::OVERLOAD,   electricTank(HullType::HEAVY, EMP),          ELECTRIC_BOSS, ELECTRIC_BOSS_TRAITS, true, { 1.00f, 0.20f } },

        // Холодильник. Боса ще немає
        { MapType::ICEBOX,     freezerTank(HullType::MEDIUM), FREEZER_SOLDIER, freezerTraits(), false, { 0.02f, 0.25f } },
        { MapType::PIPELINE,   freezerTank(HullType::TURBO),  FREEZER_SOLDIER, freezerTraits(), false, { 0.25f, 0.85f } },
        { MapType::WAREHOUSE,  freezerTank(HullType::MEDIUM), FREEZER_SOLDIER, freezerTraits(), false, { 0.48f, 0.35f } },
        { MapType::FROST_GATE, freezerTank(HullType::TURBO),  FREEZER_SOLDIER, freezerTraits(), false, { 0.70f, 0.90f } },
        { MapType::GLACIER,    freezerTank(HullType::HEAVY),  FREEZER_SOLDIER, freezerTraits(), false, { 0.94f, 0.35f } }
    };
    return levels;
}

const std::vector<Chapter>& getChapters() {
    static const std::vector<Chapter> chapters = {
        { "STEEL YARD", 0, 6, Theme::STEEL },
        { "FOUNDRY", 6, 6, Theme::FIRE },
        { "POWER PLANT", 12, 6, Theme::ELECTRIC },
        { "COLD STORAGE", 18, 5, Theme::ICE }          // щоб сховати розділ, закоментуйте цей рядок і його рівні вище
    };
    return chapters;
}

std::size_t getChapterIndex(std::size_t level) {
    std::size_t index = 0;
    for (std::size_t i = 0; i < getChapters().size(); ++i) {
        if (level >= getChapters()[i].first) index = i;
    }
    return index;
}

std::size_t getLevelNumber(std::size_t level) {
    return level - getChapters()[getChapterIndex(level)].first + 1;
}
