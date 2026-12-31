#ifndef UI_H
#define UI_H

#include <SFML/Graphics.hpp>
#include <string>
#include "animation.h"

// Кольори меню. Помаранчевий - головний: ним світиться все, що вибрано або під мишею
inline const sf::Color ACCENT(255, 160, 50);
inline const sf::Color LIGHT_TEXT(232, 236, 240);
inline const sf::Color GRAY_TEXT(165, 170, 178);

enum class ButtonStyle {
    NORMAL,         // темна сталь, під мишею заливається помаранчевим
    MAIN,           // завжди помаранчева: головна дія на екрані
    READY           // зелена
};

// Кнопка зі скошеними кутами. Під мишею заливається кольором, по ній пробігає блиск,
// а від кліку вона на мить втискається.
// Щокадру треба викликати update() і draw(), а на клік - click()
class Button {
private:
    sf::Text m_text;
    sf::Vector2f m_size;
    sf::Vector2f m_center;
    ButtonStyle m_style;
    bool m_isEnabled = true;

    Hover m_hover;
    Smooth m_press;                 // 1 одразу після кліку, далі спадає до 0
    float m_shineTime;              // секунди від початку останнього блиску

public:
    Button(const sf::Font& font, const std::string& label, unsigned int charSize,
        sf::Vector2f size, sf::Vector2f center = {}, ButtonStyle style = ButtonStyle::NORMAL);

    bool contains(sf::Vector2f point) const;

    // Повертає true, якщо клік влучив у кнопку. Тоді вона ще й втискається
    bool click(sf::Vector2f point);

    void update(sf::Vector2f mousePos);
    void draw(sf::RenderWindow& window) const;

    void setLabel(const std::string& label);
    void setCenter(sf::Vector2f center) { m_center = center; }
    void setStyle(ButtonStyle style) { m_style = style; }
    void setEnabled(bool isEnabled) { m_isEnabled = isEnabled; }    // вимкнена сіра і не натискається
    sf::Vector2f getCenter() const { return m_center; }
};

// Клітинка, у якій щось вибирають: дуло, корпус, колір
class Tile {
private:
    Hover m_hover;
    Smooth m_select;

public:
    void update(bool isHovered, bool isSelected);
    void draw(sf::RenderWindow& window, const sf::FloatRect& area, sf::Color accent) const;

    float getSelect() const { return m_select.get(); }
    // У скільки разів збільшити картинку всередині: під мишею вона трохи росте
    float getScale() const { return 1.0f + 0.12f * m_hover.get(); }
};

// Темна панель зі скошеними кутами і кольоровою смужкою вгорі
void drawPanel(sf::RenderWindow& window, const sf::FloatRect& area, sf::Color accent);

// Смужка характеристики. part - наскільки вона заповнена: від 0 до 1
void drawStatBar(sf::RenderWindow& window, const sf::FloatRect& area, float part, sf::Color color);

// Прямокутник, колір якого плавно переходить згори донизу
void drawGradient(sf::RenderWindow& window, const sf::FloatRect& area, sf::Color top, sf::Color bottom);

// Середній колір: part = 0 - перший, 1 - другий
sf::Color mixColors(sf::Color first, sf::Color second, float part);

// Літери малюємо вдвічі більшими і зменшуємо, тому вони чіткі й на великому моніторі.
// Через це все всередині sf::Text (обводка, точка прив'язки) теж удвічі більше
inline constexpr float TEXT_QUALITY = 2.0f;

// Напис, лівий верхній кут якого стоїть у точці position
sf::Text createText(const sf::Font& font, const std::string& label, unsigned int charSize,
    sf::Vector2f position, sf::Color color = LIGHT_TEXT);

// Обводка напису
void setTextOutline(sf::Text& text, float thickness, sf::Color color = sf::Color::Black);

// Ставить точку прив'язки в центр напису, щоб setPosition задавав його центр
void centerOrigin(sf::Text& text);

// Ставить точку прив'язки в центр лише по горизонталі
void centerOriginX(sf::Text& text, float originY = 0.0f);

#endif // UI_H
