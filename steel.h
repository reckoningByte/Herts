#ifndef STEEL_H
#define STEEL_H

#include <SFML/Graphics.hpp>
#include "resources.h"

// Спільні для кількох екранів сталеві деталі: ланцюги й таблички.
// Це звичайні функції, а не клас: вони нічого не пам'ятають, лише малюють

// Картинка, прив'язана до свого центру
void drawSprite(sf::RenderWindow& window, const sf::Texture& texture, sf::Vector2f center, float scale,
    sf::Color color = sf::Color::White, sf::Angle rotation = sf::Angle::Zero);

// Ланцюг між двома точками. sag - на скільки пікселів він провисає посередині
void drawChain(sf::RenderWindow& window, const Resources& resources, sf::Vector2f start, sf::Vector2f end,
    float sag = 0.0f, sf::Color color = sf::Color::White);

// Табличка із заклепками, що висить на двох ланцюгах. ceilingY - звідки звисають ланцюги
void drawHangingPlate(sf::RenderWindow& window, const Resources& resources, sf::Vector2f center,
    sf::Vector2f size, float ceilingY, sf::Color borderColor);

#endif // STEEL_H
