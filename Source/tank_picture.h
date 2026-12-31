#ifndef TANK_PICTURE_H
#define TANK_PICTURE_H

#include <SFML/Graphics.hpp>
#include "loadout.h"
#include "resources.h"

// Картинки танка для меню: корпус, дуло або все разом.
// У файлах вони дивляться вниз, а тут rotation = 0 означає "вгору"

// Корпус у грі має масштаб 0.3
void drawBodyPicture(sf::RenderWindow& window, const Resources& resources, HullType hull, std::size_t skin,
    sf::Vector2f center, float scale);

void drawTurretPicture(sf::RenderWindow& window, const Resources& resources, WeaponType weapon, std::size_t version,
    sf::Vector2f center, float scale, sf::Angle rotation = sf::Angle::Zero);

// Зібраний танк. zoom - у скільки разів він більший, ніж у бою
void drawTankPicture(sf::RenderWindow& window, const Resources& resources, const Loadout& loadout,
    sf::Vector2f center, float zoom, sf::Angle turretRotation = sf::Angle::Zero);

// Ряд золотих зірочок: скільки їх, така й версія дула
void drawStars(sf::RenderWindow& window, sf::Vector2f center, std::size_t count, float radius);

#endif // TANK_PICTURE_H
