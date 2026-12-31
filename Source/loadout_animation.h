#ifndef LOADOUT_ANIMATION_H
#define LOADOUT_ANIMATION_H

#include "animation.h"
#include "loadout.h"

// Плавні зміни, коли гравець вибирає інший танк: смужки характеристик доростають,
// а сам танк трохи підстрибує. Для гаража і для панелей перед боєм
class LoadoutAnimation {
private:
    Loadout m_shown;
    Smooth m_speed;
    Smooth m_health;
    Smooth m_nitro;
    Smooth m_scale{ 1.0f };

public:
    void update(const Loadout& loadout);

    // Частка від найкращого корпусу: від 0 до 1
    float getSpeed() const { return m_speed.get(); }
    float getHealth() const { return m_health.get(); }
    float getNitro() const { return m_nitro.get(); }
    float getScale() const { return m_scale.get(); }        // у скільки разів змінити розмір танка
};

#endif // LOADOUT_ANIMATION_H
