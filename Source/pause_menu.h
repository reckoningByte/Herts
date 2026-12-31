#ifndef PAUSE_MENU_H
#define PAUSE_MENU_H

#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include "resources.h"
#include "ui.h"

// Що гравець вибрав у меню паузи
enum class PauseAction {
    CONTINUE,
    RESTART,
    EXIT
};

// Кругла кнопка паузи вгорі екрана і меню, яке вона відкриває
class PauseMenu {
private:
    const Resources& m_resources;
    sf::CircleShape m_circle;           // кругла кнопка
    sf::Text m_title;
    Button m_continueButton;
    Button m_restartButton;
    Button m_exitButton;
    sf::FloatRect m_field;
    bool m_isOnline = false;
    Hover m_circleHover;
    Smooth m_drop;                      // як низько вже опустилася табличка: 0 - за екраном, 1 - на місці

    void placeMenu(sf::Vector2f center);

public:
    explicit PauseMenu(const Resources& resources);

    void setField(const sf::FloatRect& field);
    // Через мережу бій не зупинити і не почати заново: лишаються тільки дві кнопки
    void setOnline(bool isOnline);
    void setExitLabel(const std::string& label) { m_exitButton.setLabel(label); }

    bool isPauseClicked(sf::Vector2f mousePos) const;
    void drawPauseButton(sf::RenderWindow& window, sf::Vector2f mousePos);

    void open() { m_drop.set(0.0f); }   // табличка опускається згори

    // Повертає вибрану дію, якщо натиснули на одну з кнопок меню
    std::optional<PauseAction> handleClick(sf::Vector2f mousePos);
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos);
};

#endif // PAUSE_MENU_H
