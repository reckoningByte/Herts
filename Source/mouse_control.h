#ifndef MOUSE_CONTROL_H
#define MOUSE_CONTROL_H

#include "tank.h"

// Керування танком мишею: колесо крутить дуло, ліва кнопка стріляє.
// Працює разом із клавішами, а не замість них
class MouseControl {
private:
    float m_turnLeft = 0.0f;            // на скільки градусів дуло ще має довернутися
    float m_sinceTick = 0.0f;           // скільки секунд минуло від останнього клацання колеса
    bool m_isShooting = false;

public:
    void turnWheel(float delta);        // delta - на скільки клацань прокрутили, знак - напрямок
    void pressShoot() { m_isShooting = true; }
    void releaseShoot() { m_isShooting = false; }
    void reset();

    // Викликати раз на кадр: додає дії миші до дій із клавіатури
    void addTo(TankInput& input);
};

#endif // MOUSE_CONTROL_H
