#include "pause_menu.h"
#include "steel.h"

namespace {
    const float PAUSE_RADIUS = 20.0f;
    const sf::Vector2f PLATE_SIZE(300.0f, 290.0f);
    const sf::Vector2f BUTTON_SIZE(210.0f, 46.0f);

    const sf::Color GREEN(40, 160, 60);
    const sf::Color GREEN_HOVERED(60, 200, 80);
    const sf::Color GRAY(70, 74, 80);
    const sf::Color GRAY_HOVERED(110, 115, 122);
}

PauseMenu::PauseMenu(const Resources& resources)
    : m_resources(resources),
    m_circle(PAUSE_RADIUS),
    m_title(createText(resources.font, "PAUSE", 34, { 0.0f, 0.0f }, sf::Color(255, 190, 110))),
    m_continueButton(createCenteredButton(resources.font, "CONTINUE", 18, BUTTON_SIZE, { 0.0f, 0.0f }, 2.0f)),
    m_restartButton(createCenteredButton(resources.font, "RESTART", 18, BUTTON_SIZE, { 0.0f, 0.0f }, 2.0f)),
    m_exitButton(createCenteredButton(resources.font, "MENU", 18, BUTTON_SIZE, { 0.0f, 0.0f }, 2.0f))
{
    m_circle.setOrigin({ PAUSE_RADIUS, PAUSE_RADIUS });
    m_circle.setOutlineThickness(2.0f);
    m_circle.setOutlineColor(sf::Color::White);
    m_title.setStyle(sf::Text::Bold);
    centerOrigin(m_title);
}

void PauseMenu::setField(const sf::FloatRect& field) {
    m_field = field;
    sf::Vector2f center = field.getCenter();

    m_circle.setPosition({ center.x, field.position.y + 30.0f });
    m_title.setPosition(center - sf::Vector2f(0.0f, 105.0f));
    m_continueButton.setCenter(center - sf::Vector2f(0.0f, 42.0f));
    m_restartButton.setCenter(center + sf::Vector2f(0.0f, 22.0f));
    m_exitButton.setCenter(center + sf::Vector2f(0.0f, 86.0f));
}

void PauseMenu::setOnline(bool isOnline) {
    m_isOnline = isOnline;
    m_title.setString(isOnline ? "MENU" : "PAUSE");
    centerOrigin(m_title);
}

// Точка всередині кола, якщо відстань до центру не більша за радіус
bool PauseMenu::isPauseClicked(sf::Vector2f mousePos) const {
    return (mousePos - m_circle.getPosition()).length() <= PAUSE_RADIUS;
}

void PauseMenu::drawPauseButton(sf::RenderWindow& window, sf::Vector2f mousePos) {
    m_circle.setFillColor(isPauseClicked(mousePos) ? GRAY_HOVERED : GRAY);
    window.draw(m_circle);

    // Дві риски - знак паузи
    for (float side : { -1.0f, 1.0f }) {
        sf::RectangleShape bar({ 5.0f, 16.0f });
        bar.setOrigin({ 2.5f, 8.0f });
        bar.setPosition(m_circle.getPosition() + sf::Vector2f(side * 5.0f, 0.0f));
        window.draw(bar);
    }
}

std::optional<PauseAction> PauseMenu::handleClick(sf::Vector2f mousePos) const {
    if (m_continueButton.contains(mousePos)) return PauseAction::CONTINUE;
    if (!m_isOnline && m_restartButton.contains(mousePos)) return PauseAction::RESTART;
    if (m_exitButton.contains(mousePos)) return PauseAction::EXIT;
    return std::nullopt;
}

void PauseMenu::draw(sf::RenderWindow& window, sf::Vector2f mousePos) {
    // Напівпрозорий чорний прямокутник затемнює завмерлий бій
    sf::RectangleShape shade(m_field.size);
    shade.setPosition(m_field.position);
    shade.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(shade);

    drawHangingPlate(window, m_resources, m_field.getCenter(), PLATE_SIZE, m_field.position.y, sf::Color(125, 130, 138));
    window.draw(m_title);

    m_continueButton.updateHover(mousePos, GREEN, GREEN_HOVERED);
    m_restartButton.updateHover(mousePos, GRAY, GRAY_HOVERED);
    m_exitButton.updateHover(mousePos, GRAY, GRAY_HOVERED);
    m_continueButton.draw(window);
    if (!m_isOnline) m_restartButton.draw(window);
    m_exitButton.draw(window);
}
