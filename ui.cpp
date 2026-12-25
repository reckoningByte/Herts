#include "ui.h"

bool Button::contains(sf::Vector2f point) const {
    return shape.getGlobalBounds().contains(point);
}

void Button::draw(sf::RenderWindow& window) const {
    window.draw(shape);
    window.draw(text);
}

void Button::setLabel(const std::string& label) {
    text.setString(label);
    centerOrigin(text);     // ширина напису змінилася, тому центр треба порахувати знову
}

void Button::setCenter(sf::Vector2f center) {
    shape.setPosition(center);
    text.setPosition(center);
}

void Button::updateHover(sf::Vector2f mousePos, sf::Color normal, sf::Color hovered) {
    shape.setFillColor(contains(mousePos) ? hovered : normal);
}

sf::Text createText(const sf::Font& font, const std::string& label, unsigned int charSize,
    sf::Vector2f position, sf::Color color)
{
    sf::Text text(font, label, charSize);
    text.setFillColor(color);
    text.setPosition(position);
    return text;
}

void centerOrigin(sf::Text& text) {
    text.setOrigin(text.getLocalBounds().getCenter());
}

void centerOriginX(sf::Text& text, float originY) {
    text.setOrigin({ text.getLocalBounds().getCenter().x, originY });
}

Button createButton(const sf::Font& font, const std::string& label, unsigned int charSize,
    sf::Vector2f size, sf::Vector2f position)
{
    Button button{ sf::RectangleShape(size), createText(font, label, charSize, position + size / 2.0f) };
    centerOrigin(button.text);
    button.shape.setPosition(position);
    button.shape.setOutlineThickness(2.0f);
    button.shape.setOutlineColor(sf::Color::White);
    return button;
}

Button createArrowButton(const sf::Font& font, const std::string& label, unsigned int charSize,
    float size, sf::Vector2f position, sf::Vector2f textOffset)
{
    Button button{ sf::RectangleShape({ size, size }), createText(font, label, charSize, position + textOffset) };
    button.shape.setPosition(position);
    button.shape.setFillColor(sf::Color(80, 80, 80));
    return button;
}

Button createCenteredButton(const sf::Font& font, const std::string& label, unsigned int charSize,
    sf::Vector2f size, sf::Vector2f center, float outline)
{
    Button button{ sf::RectangleShape(size), createText(font, label, charSize, center) };
    button.shape.setOrigin(size / 2.0f);
    button.shape.setPosition(center);
    button.shape.setOutlineThickness(outline);
    button.shape.setOutlineColor(sf::Color::White);

    // Спочатку жирний стиль, потім центрування: жирний напис ширший
    button.text.setStyle(sf::Text::Bold);
    centerOrigin(button.text);
    return button;
}
