#ifndef RESULT_PANEL_H
#define RESULT_PANEL_H

#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include "resources.h"
#include "ui.h"

// Дві кнопки таблички: велика зелена і сіра під нею
enum class ResultButton {
    MAIN,
    SECOND
};

// Велика табличка в центрі екрана, коли закінчився весь матч.
// Що означають кнопки, вирішує Game, клас лише показує їх і каже, яку натиснули
class ResultPanel {
private:
    const Resources& m_resources;
    sf::Text m_title;
    sf::Text m_subtitle;
    Button m_mainButton;
    Button m_secondButton;
    sf::Color m_borderColor;
    sf::FloatRect m_field;
    float m_time = 0.0f;                // секунди від кінця матчу

    bool isReady() const;               // чи вже опустилася

public:
    explicit ResultPanel(const Resources& resources);

    void setField(const sf::FloatRect& field) { m_field = field; }

    // color - колір заголовка і рамки: червоний для поразки, золотий для перемоги
    void show(const std::string& title, sf::Color color, const std::string& subtitle,
        const std::string& mainLabel, const std::string& secondLabel);

    void update();
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos);
    std::optional<ResultButton> handleClick(sf::Vector2f mousePos) const;
};

#endif // RESULT_PANEL_H
