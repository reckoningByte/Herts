#include "levels.h"

namespace {
    // Звичайний суперник: пізно реагує, часто маже і слабо ухиляється.
    // Однаковий на всіх п'яти рівнях, різняться лише карти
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

    const Loadout SOLDIER_TANK{ WeaponType::CLASSIC, HullType::MEDIUM, GRAY_SKIN };
    const Loadout BOSS_TANK{ WeaponType::CLASSIC, HullType::HEAVY, GRAY_SKIN };
}

const std::vector<Level>& getLevels() {
    // Щоб додати рівень, достатньо дописати рядок
    static const std::vector<Level> levels = {
        { MapType::CROSS,    SOLDIER_TANK, SOLDIER, 1.0f, false, { 0.00f, 0.80f } },
        { MapType::BUNKERS,  SOLDIER_TANK, SOLDIER, 1.0f, false, { 0.17f, 0.22f } },
        { MapType::PILLARS,  SOLDIER_TANK, SOLDIER, 1.0f, false, { 0.38f, 0.72f } },
        { MapType::ZIGZAG,   SOLDIER_TANK, SOLDIER, 1.0f, false, { 0.55f, 0.12f } },
        { MapType::FORTRESS, SOLDIER_TANK, SOLDIER, 1.0f, false, { 0.74f, 0.88f } },
        { MapType::ARENA,    BOSS_TANK,    BOSS,    1.2f, true,  { 1.00f, 0.35f } }
    };
    return levels;
}
