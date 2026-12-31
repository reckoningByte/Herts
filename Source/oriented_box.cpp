#include "oriented_box.h"
#include <cmath>

namespace {
    // Напрямок боку x прямокутника. Бік y перпендикулярний до нього
    sf::Vector2f sideOf(const OrientedBox& box) {
        return { std::cos(box.rotation.asRadians()), std::sin(box.rotation.asRadians()) };
    }

    // Наскільки далеко від свого центру прямокутник сягає вздовж напрямку axis
    float reachAlong(const OrientedBox& box, sf::Vector2f axis) {
        sf::Vector2f side = sideOf(box);
        return std::abs(side.dot(axis)) * box.size.x / 2.0f + std::abs(side.perpendicular().dot(axis)) * box.size.y / 2.0f;
    }
}

sf::Vector2f OrientedBox::toLocal(sf::Vector2f point) const {
    sf::Vector2f side = sideOf(*this);
    sf::Vector2f offset = point - center;
    return { offset.dot(side), offset.dot(side.perpendicular()) };
}

bool OrientedBox::contains(sf::Vector2f point, float margin) const {
    sf::Vector2f local = toLocal(point);
    return std::abs(local.x) <= size.x / 2.0f + margin && std::abs(local.y) <= size.y / 2.0f + margin;
}

OrientedBox OrientedBox::expanded(float margin) const {
    return { center, size + sf::Vector2f(margin, margin) * 2.0f, rotation };
}

// Два прямокутники НЕ торкаються, якщо між ними можна провести пряму лінію.
// Досить перевірити чотири напрямки: два боки першого і два боки другого
bool touches(const OrientedBox& first, const OrientedBox& second) {
    sf::Vector2f between = second.center - first.center;
    for (sf::Vector2f side : { sideOf(first), sideOf(second) }) {
        for (sf::Vector2f axis : { side, side.perpendicular() }) {
            float distance = std::abs(between.dot(axis));
            if (distance >= reachAlong(first, axis) + reachAlong(second, axis)) return false;
        }
    }
    return true;
}

bool touches(const OrientedBox& box, const sf::FloatRect& rect) {
    return touches(box, OrientedBox{ rect.getCenter(), rect.size, sf::Angle::Zero });
}
