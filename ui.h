#ifndef UI_H
#define UI_H

#include <SFML/Graphics.hpp>
#include <string>

// Кнопка: прямокутник і напис на ньому
struct Button {
    sf::RectangleShape shape;
    sf::Text text;

    bool contains(sf::Vector2f point) const;
    void draw(sf::RenderWindow& window) const;

    // Міняє напис на кнопці, створеній через createCenteredButton
    void setLabel(const std::string& label);

    // Переставляє кнопку, створену через createCenteredButton
    void setCenter(sf::Vector2f center);

    // Змінює колір залежно від того, чи наведена миша
    void updateHover(sf::Vector2f mousePos, sf::Color normal, sf::Color hovered);
};

// Напис, лівий верхній кут якого стоїть у точці position
sf::Text createText(const sf::Font& font, const std::string& label, unsigned int charSize,
    sf::Vector2f position, sf::Color color = sf::Color::White);

// Ставить точку прив'язки в центр напису, щоб setPosition задавав його центр
void centerOrigin(sf::Text& text);

// Ставить точку прив'язки в центр лише по горизонталі
void centerOriginX(sf::Text& text, float originY = 0.0f);

// Звичайна кнопка з написом по центру. position - лівий верхній кут
Button createButton(const sf::Font& font, const std::string& label, unsigned int charSize,
    sf::Vector2f size, sf::Vector2f position);

// Сіра квадратна кнопка-стрілка без рамки ("<" або ">")
Button createArrowButton(const sf::Font& font, const std::string& label, unsigned int charSize,
    float size, sf::Vector2f position, sf::Vector2f textOffset);

// Велика кнопка з жирним написом по центру. center - центр кнопки
Button createCenteredButton(const sf::Font& font, const std::string& label, unsigned int charSize,
    sf::Vector2f size, sf::Vector2f center, float outline);

#endif // UI_H
