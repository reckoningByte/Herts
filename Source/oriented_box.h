#ifndef ORIENTED_BOX_H
#define ORIENTED_BOX_H

#include <SFML/Graphics.hpp>

// Повернутий прямокутник: справжня форма корпусу танка.
// sf::FloatRect завжди рівний, тому танк під кутом займав би в ньому і порожні кути навколо себе
struct OrientedBox {
    sf::Vector2f center;
    sf::Vector2f size;
    sf::Angle rotation;

    // margin - на скільки пікселів більшим вважати прямокутник з кожного боку
    bool contains(sf::Vector2f point, float margin = 0.0f) const;
    OrientedBox expanded(float margin) const;

    // Точка в координатах самого прямокутника: його центр - (0, 0), а боки рівні
    sf::Vector2f toLocal(sf::Vector2f point) const;
};

// Чи торкаються два прямокутники
bool touches(const OrientedBox& first, const OrientedBox& second);
bool touches(const OrientedBox& box, const sf::FloatRect& rect);

#endif // ORIENTED_BOX_H
