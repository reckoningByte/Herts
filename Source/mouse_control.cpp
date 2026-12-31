#include "mouse_control.h"
#include "config.h"
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cmath>

namespace {
    // Колесо вгору крутить дуло ліворуч, як Q. Щоб було навпаки, постав 1.0f
    const float WHEEL_DIRECTION = -1.0f;

    // Повільне прокручування дає точність, швидке - великий поворот
    const float SLOW_STEP = 3.0f;           // градусів за одне клацання
    const float FAST_STEP = 12.0f;
    const float SLOW_TICK_TIME = 0.15f;     // пауза між клацаннями в секундах, за якої крок найменший
    const float FAST_TICK_TIME = 0.04f;     // і за якої найбільший

    const float MAX_TURN_LEFT = 30.0f;      // щоб дуло не крутилося ще довго після зупинки колеса
    const float SMOOTHNESS = 0.4f;          // яку частку решти повороту дуло проходить за кадр
}

void MouseControl::turnWheel(float delta) {
    // slowness: 0 - крутять швидко, 1 - повільно
    float slowness = (m_sinceTick - FAST_TICK_TIME) / (SLOW_TICK_TIME - FAST_TICK_TIME);
    slowness = std::clamp(slowness, 0.0f, 1.0f);
    float step = FAST_STEP + (SLOW_STEP - FAST_STEP) * slowness;
    float turn = delta * step * WHEEL_DIRECTION;

    // Колесо крутнули в інший бік: забуваємо старий поворот і відповідаємо одразу
    if (turn * m_turnLeft < 0.0f) {
        m_turnLeft = 0.0f;
    }
    m_turnLeft = std::clamp(m_turnLeft + turn, -MAX_TURN_LEFT, MAX_TURN_LEFT);
    m_sinceTick = 0.0f;
}

void MouseControl::reset() {
    m_turnLeft = 0.0f;
    m_sinceTick = SLOW_TICK_TIME;       // перше клацання завжди точне
    m_isShooting = false;
}

void MouseControl::addTo(TankInput& input) {
    m_sinceTick += FRAME_TIME;

    // Що ближче до потрібного кута, то повільніше: дуло зупиняється плавно.
    // Швидше, ніж клавішами, крутити не можна
    float turn = m_turnLeft * SMOOTHNESS;
    if (std::abs(m_turnLeft) < 0.3f) {
        turn = m_turnLeft;              // лишилася дрібниця, довертаємо одразу
    }
    turn = std::clamp(turn, -Tank::TURRET_ROTATION_SPEED, Tank::TURRET_ROTATION_SPEED);
    m_turnLeft -= turn;
    input.turretTurn = turn;

    // Друга перевірка потрібна, якщо кнопку відпустили, коли активним було інше вікно
    if (m_isShooting && sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
        input.shoot = true;
    }
}
