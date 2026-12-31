#include "pause_menu.h"
#include "steel.h"

namespace {
    const float PAUSE_RADIUS = 20.0f;
    const sf::Vector2f PLATE_SIZE(300.0f, 290.0f);
    const sf::Vector2f BUTTON_SIZE(210.0f, 46.0f);
}

PauseMenu::PauseMenu(const Resources& resources)
    : m_resources(resources),
    m_circle(PAUSE_RADIUS),
    m_title(createText(resources.titleFont, "PAUSE", 34, { 0.0f, 0.0f }, sf::Color(255, 190, 110))),
    m_continueButton(resources.titleFont, "CONTINUE", 18, BUTTON_SIZE, sf::Vector2f(), ButtonStyle::MAIN),
    m_restartButton(resources.titleFont, "RESTART", 18, BUTTON_SIZE),
    m_exitButton(resources.titleFont, "MENU", 18, BUTTON_SIZE)
{
    m_circle.setOrigin({ PAUSE_RADIUS, PAUSE_RADIUS });
    m_circle.setOutlineThickness(2.0f);
    centerOrigin(m_title);
}

void PauseMenu::setField(const sf::FloatRect& field) {
    m_field = field;
    m_circle.setPosition({ field.getCenter().x, field.position.y + 30.0f });
    placeMenu(field.getCenter());
}

// Ставить напис і кнопки відносно центру таблички
void PauseMenu::placeMenu(sf::Vector2f center) {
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
    m_circleHover.update(isPauseClicked(mousePos));
    float hover = m_circleHover.get();
    float scale = 1.0f + 0.12f * hover;
    m_circle.setScale({ scale, scale });
    m_circle.setFillColor(mixColors(sf::Color(58, 62, 70), ACCENT, hover));
    m_circle.setOutlineColor(mixColors(sf::Color(170, 176, 185), sf::Color(255, 225, 170), hover));
    drawGlow(window, m_resources, m_circle.getPosition(), 52.0f, withAlpha(ACCENT, 0.6f * hover));
    window.draw(m_circle);

    // Дві риски - знак паузи
    for (float side : { -1.0f, 1.0f }) {
        sf::RectangleShape bar({ 5.0f, 16.0f });
        bar.setOrigin({ 2.5f, 8.0f });
        bar.setPosition(m_circle.getPosition() + sf::Vector2f(side * 5.0f, 0.0f));
        window.draw(bar);
    }
}

std::optional<PauseAction> PauseMenu::handleClick(sf::Vector2f mousePos) {
    if (m_continueButton.click(mousePos)) return PauseAction::CONTINUE;
    if (!m_isOnline && m_restartButton.click(mousePos)) return PauseAction::RESTART;
    if (m_exitButton.click(mousePos)) return PauseAction::EXIT;
    return std::nullopt;
}

void PauseMenu::draw(sf::RenderWindow& window, sf::Vector2f mousePos) {
    // Напівпрозорий чорний прямокутник затемнює завмерлий бій
    sf::RectangleShape shade(m_field.size);
    shade.setPosition(m_field.position);
    m_drop.approach(1.0f);
    shade.setFillColor(withAlpha(sf::Color::Black, 0.6f * m_drop.get()));
    window.draw(shade);

    // Табличка опускається згори разом із кнопками
    float hidden = (1.0f - m_drop.get()) * (m_field.size.y + PLATE_SIZE.y) / 2.0f;
    sf::Vector2f center = m_field.getCenter() - sf::Vector2f(0.0f, hidden);
    placeMenu(center);
    drawHangingPlate(window, m_resources, center, PLATE_SIZE, m_field.position.y, sf::Color(125, 130, 138));
    window.draw(m_title);

    for (Button* button : { &m_continueButton, &m_restartButton, &m_exitButton }) {
        if (m_isOnline && button == &m_restartButton) continue;
        button->update(mousePos);
        button->draw(window);
    }
}
