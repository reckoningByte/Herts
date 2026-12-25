#ifndef LEVELS_H
#define LEVELS_H

#include <SFML/System/Vector2.hpp>
#include <vector>
#include "bot.h"
#include "loadout.h"
#include "map.h"

// Опис одного рівня
struct Level {
    MapType map;
    Loadout botLoadout;                 // дуло, корпус і скін суперника
    BotSkill botSkill;                  // наскільки добре він грає
    float botHealth;                    // у скільки разів більше здоров'я, ніж дає корпус
    bool isBoss;
    sf::Vector2f place;                 // місце жетона на мапі, частки від 0 до 1
};

// Усі рівні першого розділу по порядку
const std::vector<Level>& getLevels();

#endif // LEVELS_H
