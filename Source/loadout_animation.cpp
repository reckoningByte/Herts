#include "loadout_animation.h"

void LoadoutAnimation::update(const Loadout& loadout) {
    bool isSame = loadout.weapon == m_shown.weapon && loadout.version == m_shown.version
        && loadout.hull == m_shown.hull && loadout.skin == m_shown.skin;
    if (!isSame) m_scale.set(1.15f);
    m_shown = loadout;
    m_scale.approach(1.0f, 0.15f);

    const HullStats& stats = getHullStats(loadout.hull);
    m_speed.approach(stats.speed / getHullStats(HullType::TURBO).speed, 0.12f);
    m_health.approach(stats.maxHp / getHullStats(HullType::HEAVY).maxHp, 0.12f);
    m_nitro.approach(stats.maxNitro / getHullStats(HullType::TURBO).maxNitro, 0.12f);
}
