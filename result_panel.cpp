#include "result_panel.h"
#include "config.h"
#include "steel.h"
#include <algorithm>

namespace {
    const sf::Vector2f PLATE_SIZE(430.0f, 340.0f);

    // Спершу мить видно, як вибухнув танк, і лише тоді табличка падає
    const float DROP_START = 0.8f;
    const float DROP_END = 1.4f;

    const sf::Color GREEN(40, 160, 60);
    const sf::Color GREEN_HOVERED(60, 200, 80);
    const sf::Color GRAY(70, 74, 80);
    const sf::Color GRAY_HOVERED(110, 115, 122);
}

ResultPanel::ResultPanel(const Resources& resources)
    : m_resources(resources),
    m_title(createText(resources.font, "", 46, { 0.0f, 0.0f })),
    m_subtitle(createText(resources.font, "", 19, { 0.0f, 0.0f }, sf::Color(225, 230, 235))),
    m_mainButton(createCenteredButton(resources.font, "", 27, { 340.0f, 72.0f }, { 0.0f, 0.0f }, 3.0f)),
    m_secondButton(createCenteredButton(resources.font, "", 21, { 340.0f, 56.0f }, { 0.0f, 0.0f }, 2.0f))
{
    m_title.setStyle(sf::Text::Bold);
    m_title.setOutlineThickness(2.0f);
    m_title.setOutlineColor(sf::Color::Black);
}

void ResultPanel::show(const std::string& title, sf::Color color, const std::string& subtitle,
    const std::string& mainLabel, const std::string& secondLabel)
{
    m_title.setString(title);
    m_title.setFillColor(color);
    centerOrigin(m_title);
    m_subtitle.setString(subtitle);
    centerOrigin(m_subtitle);

    m_mainButton.setLabel(mainLabel);
    m_secondButton.setLabel(secondLabel);
    m_borderColor = color;
    m_time = 0.0f;
}

bool ResultPanel::isReady() const {
    return m_time >= DROP_END;
}

void ResultPanel::update() {
    m_time += FRAME_TIME;
}

// Поки табличка падає, кнопки не діють: гравець ще міг клацати, щоб стріляти
std::optional<ResultButton> ResultPanel::handleClick(sf::Vector2f mousePos) const {
    if (!isReady()) return std::nullopt;
    if (m_mainButton.contains(mousePos)) return ResultButton::MAIN;
    if (m_secondButton.contains(mousePos)) return ResultButton::SECOND;
    return std::nullopt;
}

void ResultPanel::draw(sf::RenderWindow& window, sf::Vector2f mousePos) {
    float part = std::clamp((m_time - DROP_START) / (DROP_END - DROP_START), 0.0f, 1.0f);
    if (part <= 0.0f) return;

    // Поле бою темнішає разом із падінням таблички
    sf::RectangleShape shade(m_field.size);
    shade.setPosition(m_field.position);
    shade.setFillColor(withAlpha(sf::Color::Black, 0.55f * part));
    window.draw(shade);

    float ceiling = m_field.position.y;
    float hiddenY = ceiling - PLATE_SIZE.y;
    float shownY = m_field.getCenter().y + 15.0f;
    sf::Vector2f center(m_field.getCenter().x, hiddenY + (shownY - hiddenY) * bounceIn(part));
    drawHangingPlate(window, m_resources, center, PLATE_SIZE, ceiling, m_borderColor);

    m_title.setPosition(center - sf::Vector2f(0.0f, 118.0f));
    m_subtitle.setPosition(center - sf::Vector2f(0.0f, 72.0f));
    m_mainButton.setCenter(center + sf::Vector2f(0.0f, 8.0f));
    m_secondButton.setCenter(center + sf::Vector2f(0.0f, 96.0f));
    window.draw(m_title);
    window.draw(m_subtitle);

    m_mainButton.updateHover(mousePos, GREEN, GREEN_HOVERED);
    m_secondButton.updateHover(mousePos, GRAY, GRAY_HOVERED);
    m_mainButton.draw(window);
    m_secondButton.draw(window);
}
