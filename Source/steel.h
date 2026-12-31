#ifndef STEEL_H
#define STEEL_H

#include <SFML/Graphics.hpp>
#include "resources.h"

// Спільні для кількох екранів деталі: ланцюги, таблички, світіння, монети.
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

// Падіння таблички з одним відскоком. part - частка часу від 0 до 1,
// повертає частку шляху: 0 - угорі, 1 - на місці
float bounceIn(float part);

// Світіння. BlendAdd додає колір до того, що вже намальовано, тому воно схоже на світло
void drawGlow(sf::RenderWindow& window, const Resources& resources, sf::Vector2f center, float radius, sf::Color color);

// Блискавка між двома точками. Щокадру інша, тому сама тремтить. jitter - наскільки вона ламана
void drawLightning(sf::RenderWindow& window, sf::Vector2f start, sf::Vector2f end, sf::Color color, float jitter = 7.0f);

// Той самий колір з іншою прозорістю: 0 - невидимий, 1 - суцільний
sf::Color withAlpha(sf::Color color, float alpha);

// Табличка з монетою і їх кількістю
void drawCoinPlate(sf::RenderWindow& window, const Resources& resources, sf::Vector2f center, int coins,
    bool isGlowing = false);

#endif // STEEL_H
