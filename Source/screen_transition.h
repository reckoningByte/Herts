#ifndef SCREEN_TRANSITION_H
#define SCREEN_TRANSITION_H

#include <SFML/Graphics.hpp>
#include <functional>
#include "resources.h"

enum class TransitionStyle {
    FADE,           // коротке затемнення: між екранами меню
    GATES           // сталеві ворота: на початку і в кінці бою
};

// Перехід між екранами: старий закривається, тоді виконується дія (вона й міняє екран),
// і новий відкривається
class ScreenTransition {
private:
    const Resources& m_resources;
    TransitionStyle m_style = TransitionStyle::FADE;
    std::function<void()> m_action;     // що зробити, коли екран закрито. Порожня - вже зробили
    float m_cover = 0.0f;               // наскільки екран закрито: від 0 до 1
    float m_hold = 0.0f;                // скільки ще постояти закритим

    void drawGate(sf::RenderWindow& window, const sf::FloatRect& area, bool isLeft) const;

public:
    explicit ScreenTransition(const Resources& resources) : m_resources(resources) {}

    void start(TransitionStyle style, std::function<void()> action);

    // Лише відкриття. Для змін, яких чекати не можна: наприклад, друг щойно почав бій
    void reveal(TransitionStyle style);

    void update();
    bool isClosing() const { return m_action != nullptr; }      // у цей час кліки не діють
    void draw(sf::RenderWindow& window) const;
};

#endif // SCREEN_TRANSITION_H
