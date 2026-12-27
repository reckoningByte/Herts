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

    // Бос: влучніший, стріляє частіше і тікає з лінії вогню
    const BotSkill BOSS{
        15,         // dodgeFrames
        10,         // thinkInterval
        8.0f,       // aimError
        18,         // reactionTime
        50,         // shotPause
        true        // avoidsAim
    };

    // Ливарник: не тримає дистанції, а їде просто на гравця з нітро
    const BotSkill SMELTER{
        20,         // dodgeFrames
        6,          // thinkInterval
        5.0f,       // aimError
        10,         // reactionTime
        0,          // shotPause
        false,      // avoidsAim
        true        // rushes
    };
    const BotSkill FIRE_BOSS{ 30, 4, 3.0f, 6, 0, false, true };

    const Loadout SOLDIER_TANK{ WeaponType::CLASSIC, HullType::MEDIUM, GRAY_SKIN };
    const Loadout BOSS_TANK{ WeaponType::CLASSIC, HullType::HEAVY, GRAY_SKIN };

    // Танк ливарника. Відрізняються корпусом і версією вогнемета
    Loadout smelterTank(HullType hull, std::size_t version) {
        return { WeaponType::FLAMETHROWER, hull, GRAY_SKIN, version };
    }

    // empTime - яку частку звичайного часу діє EMP: боса він тримає недовго
    TankTraits smelterTraits(float health, float speed, float empTime = 1.0f) {
        return { health, speed, true, sf::Color(255, 190, 165), empTime };
    }
}

const std::vector<Level>& getLevels() {
    // Щоб додати рівень, достатньо дописати рядок
    static const std::vector<Level> levels = {
        { MapType::CROSS,    SOLDIER_TANK, SOLDIER, {}, false, { 0.00f, 0.80f } },
        { MapType::BUNKERS,  SOLDIER_TANK, SOLDIER, {}, false, { 0.17f, 0.22f } },
        { MapType::PILLARS,  SOLDIER_TANK, SOLDIER, {}, false, { 0.38f, 0.72f } },
        { MapType::ZIGZAG,   SOLDIER_TANK, SOLDIER, {}, false, { 0.55f, 0.12f } },
        { MapType::FORTRESS, SOLDIER_TANK, SOLDIER, {}, false, { 0.74f, 0.88f } },
        { MapType::ARENA,    BOSS_TANK,    BOSS,    { 1.2f }, true,   { 1.00f, 0.35f } },

        // Ливарня
        { MapType::CANALS,   smelterTank(HullType::MEDIUM, STANDARD),  SMELTER, smelterTraits(0.95f, 1.0f), false, { 0.00f, 0.15f } },
        { MapType::GEYSERS,  smelterTank(HullType::TURBO, STANDARD),   SMELTER, smelterTraits(0.9f, 1.0f), false, { 0.20f, 0.80f } },
        { MapType::CRUCIBLE, smelterTank(HullType::MEDIUM, RED_HOT),   SMELTER, smelterTraits(1.1f, 1.0f), false, { 0.38f, 0.20f } },
        { MapType::BRIDGES,  smelterTank(HullType::TURBO, AFTERBURN),  SMELTER, smelterTraits(1.1f, 1.0f), false, { 0.58f, 0.85f } },
        { MapType::KILN,     smelterTank(HullType::HEAVY, RED_HOT),    SMELTER, smelterTraits(1.0f, 1.2f), false, { 0.76f, 0.15f } },
        { MapType::INFERNO_ARENA, smelterTank(HullType::HEAVY, INFERNO), FIRE_BOSS, smelterTraits(1.5f, 1.0f, 0.35f), true, { 1.00f, 0.50f } }
    };
    return levels;
}

const std::vector<Chapter>& getChapters() {
    static const std::vector<Chapter> chapters = {
        { "STEEL YARD", 0, 6, false },
        { "FOUNDRY", 6, 6, true }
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
