#include "tank_picture.h"
#include "config.h"
#include "steel.h"
#include <cmath>

void drawBodyPicture(sf::RenderWindow& window, const Resources& resources, HullType hull, std::size_t skin,
    sf::Vector2f center, float scale)
{
    drawSprite(window, resources.getBody(hull, skin), center, scale, sf::Color::White, sf::degrees(180.0f));
}

void drawTurretPicture(sf::RenderWindow& window, const Resources& resources, WeaponType weapon, std::size_t version,
    sf::Vector2f center, float scale, sf::Angle rotation)
{
    drawSprite(window, resources.getTurret(weapon, version), center, scale, sf::Color::White, sf::degrees(180.0f) + rotation);
}

void drawTankPicture(sf::RenderWindow& window, const Resources& resources, const Loadout& loadout,
    sf::Vector2f center, float zoom, sf::Angle turretRotation)
{
    drawBodyPicture(window, resources, loadout.hull, loadout.skin, center, 0.3f * zoom);

    // Вежа обертається навколо своєї осі (чверть висоти), а не навколо центру картинки
    const sf::Texture& texture = resources.getTurret(loadout.weapon, loadout.version);
    sf::Sprite turret(texture);
    sf::Vector2f size(texture.getSize());
    turret.setOrigin({ size.x / 2.0f, size.y * 0.25f });
    turret.setScale(sf::Vector2f(1.0f, 1.0f) * getHullStats(loadout.hull).turretScale * zoom);
    turret.setRotation(sf::degrees(180.0f) + turretRotation);
    turret.setPosition(center);
    window.draw(turret);
}

void drawStars(sf::RenderWindow& window, sf::Vector2f center, std::size_t count, float radius) {
    const std::size_t pointCount = 10;      // п'ять променів і п'ять западин між ними
    const float step = radius * 2.3f;
    float startX = center.x - step * (static_cast<float>(count) - 1.0f) / 2.0f;

    for (std::size_t i = 0; i < count; ++i) {
        sf::ConvexShape star(pointCount);
        for (std::size_t p = 0; p < pointCount; ++p) {
            // Точки по колу: парні далеко від центру, непарні близько. Перша вгорі
            float angle = PI * 2.0f * static_cast<float>(p) / static_cast<float>(pointCount) - PI / 2.0f;
            float distance = (p % 2 == 0) ? radius : radius * 0.45f;
            star.setPoint(p, sf::Vector2f(std::cos(angle), std::sin(angle)) * distance);
        }
        star.setPosition({ startX + step * static_cast<float>(i), center.y });
        star.setFillColor(sf::Color(255, 205, 70));
        star.setOutlineThickness(1.0f);
        star.setOutlineColor(sf::Color(90, 55, 5));
        window.draw(star);
    }
}
