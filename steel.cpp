#include "steel.h"
#include "ui.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace {
    const float LINK_STEP = 15.0f;          // відстань між ланками ланцюга
    const float LINK_SCALE = 0.5f;
}

void drawSprite(sf::RenderWindow& window, const sf::Texture& texture, sf::Vector2f center, float scale,
    sf::Color color, sf::Angle rotation)
{
    sf::Sprite sprite(texture);
    sprite.setOrigin(sf::Vector2f(texture.getSize()) / 2.0f);
    sprite.setPosition(center);
    sprite.setScale({ scale, scale });
    sprite.setColor(color);
    sprite.setRotation(rotation);
    window.draw(sprite);
}

void drawChain(sf::RenderWindow& window, const Resources& resources, sf::Vector2f start, sf::Vector2f end,
    float sag, sf::Color color)
{
    // Точка ланцюга: part = 0 - початок, 1 - кінець. 4*p*(1-p) дорівнює 1 посередині і 0 на кінцях
    auto pointAt = [&](float part) {
        sf::Vector2f point = start + (end - start) * part;
        point.y += sag * 4.0f * part * (1.0f - part);
        return point;
    };

    int count = std::max(static_cast<int>((end - start).length() / LINK_STEP), 1);
    for (int i = 0; i <= count; ++i) {
        float part = static_cast<float>(i) / static_cast<float>(count);
        sf::Vector2f direction = pointAt(part + 0.01f) - pointAt(part - 0.01f);

        // Ланки чергуються: одна до нас широким боком, наступна вузьким
        const sf::Texture& texture = (i % 2 == 0) ? resources.linkFront : resources.linkSide;
        drawSprite(window, texture, pointAt(part), LINK_SCALE, color, direction.angle());
    }
}

void drawHangingPlate(sf::RenderWindow& window, const Resources& resources, sf::Vector2f center,
    sf::Vector2f size, float ceilingY, sf::Color borderColor)
{
    sf::Vector2f half = size / 2.0f;

    for (float side : { -1.0f, 1.0f }) {
        // Перший кінець рухається разом із табличкою, тому довжина ланцюга стала і ланки не "повзуть"
        sf::Vector2f hook = center + sf::Vector2f(side * (half.x - 22.0f), -half.y);
        sf::Vector2f top = hook;
        while (top.y > ceilingY) {
            top.y -= LINK_STEP * 2.0f;
        }
        if (top.y < hook.y) drawChain(window, resources, hook, top);
    }

    sf::RectangleShape plate(size);
    plate.setOrigin(half);
    plate.setPosition(center);
    plate.setFillColor(sf::Color(44, 47, 52, 245));
    plate.setOutlineThickness(4.0f);
    plate.setOutlineColor(borderColor);
    window.draw(plate);

    // Світла смуга зверху і темна знизу дають об'єм
    sf::RectangleShape edge({ size.x, 3.0f });
    edge.setPosition(center - half);
    edge.setFillColor(sf::Color(95, 100, 108));
    window.draw(edge);
    edge.setPosition(center + sf::Vector2f(-half.x, half.y - 3.0f));
    edge.setFillColor(sf::Color(24, 26, 29));
    window.draw(edge);

    // Заклепки по кутах
    for (float x : { -1.0f, 1.0f }) {
        for (float y : { -1.0f, 1.0f }) {
            sf::CircleShape rivet(4.0f);
            rivet.setOrigin({ 4.0f, 4.0f });
            rivet.setPosition(center + sf::Vector2f(x * (half.x - 13.0f), y * (half.y - 13.0f)));
            rivet.setFillColor(sf::Color(140, 146, 154));
            rivet.setOutlineThickness(1.0f);
            rivet.setOutlineColor(sf::Color(20, 22, 25));
            window.draw(rivet);
        }
    }
}

float bounceIn(float part) {
    const float hit = 0.6f;             // у цю мить табличка вперше долітає донизу
    if (part < hit) return (part / hit) * (part / hit);

    float after = (part - hit) / (1.0f - hit);
    return 1.0f - 0.12f * 4.0f * after * (1.0f - after);
}

void drawGlow(sf::RenderWindow& window, const Resources& resources, sf::Vector2f center, float radius, sf::Color color) {
    sf::Sprite sprite(resources.glow);
    sf::Vector2f size(resources.glow.getSize());
    sprite.setOrigin(size / 2.0f);
    sprite.setPosition(center);
    sprite.setScale(sf::Vector2f(1.0f, 1.0f) * (radius * 2.0f / size.x));
    sprite.setColor(color);
    window.draw(sprite, sf::BlendAdd);
}

void drawLightning(sf::RenderWindow& window, sf::Vector2f start, sf::Vector2f end, sf::Color color, float jitter) {
    sf::Vector2f line = end - start;
    if (line.length() < 1.0f) return;
    sf::Vector2f side = line.perpendicular().normalized();

    int count = std::max(static_cast<int>(line.length() / 14.0f), 2);
    sf::Vector2f previous = start;
    for (int i = 1; i <= count; ++i) {
        sf::Vector2f point = start + line * (static_cast<float>(i) / static_cast<float>(count));
        if (i < count) point += side * (jitter * (static_cast<float>(std::rand() % 201) / 100.0f - 1.0f));

        // Широке кольорове світіння, а поверх нього тонка біла серцевина
        sf::Vector2f segment = point - previous;
        for (float width : { 7.0f, 2.0f }) {
            sf::RectangleShape shape({ segment.length() + 1.0f, width });
            shape.setOrigin({ 0.0f, width / 2.0f });
            shape.setPosition(previous);
            shape.setRotation(segment.angle());
            float alpha = static_cast<float>(color.a) / 255.0f;
            shape.setFillColor(width > 3.0f ? withAlpha(color, alpha * 0.45f) : withAlpha(sf::Color(230, 247, 255), alpha));
            window.draw(shape);
        }
        previous = point;
    }
}

sf::Color withAlpha(sf::Color color, float alpha) {
    color.a = static_cast<std::uint8_t>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f);
    return color;
}

void drawCoinPlate(sf::RenderWindow& window, const Resources& resources, sf::Vector2f center, int coins, bool isGlowing) {
    sf::RectangleShape plate({ 136.0f, 40.0f });
    plate.setOrigin({ 68.0f, 20.0f });
    plate.setPosition(center);
    plate.setFillColor(sf::Color(38, 40, 44));
    plate.setOutlineThickness(3.0f);
    plate.setOutlineColor(sf::Color(125, 130, 138));
    window.draw(plate);

    sf::Vector2f coin = center - sf::Vector2f(44.0f, 0.0f);
    if (isGlowing) {
        drawGlow(window, resources, coin, 40.0f, withAlpha(sf::Color(255, 130, 30), 0.9f));
    }
    drawSprite(window, resources.coin, coin, 0.45f);

    sf::Text count = createText(resources.font, std::to_string(coins), 24, center + sf::Vector2f(18.0f, 0.0f),
        sf::Color(255, 215, 110));
    count.setStyle(sf::Text::Bold);
    centerOrigin(count);
    window.draw(count);
}
