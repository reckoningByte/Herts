#ifndef LEVELS_H
#define LEVELS_H

#include <SFML/System/Vector2.hpp>
#include <cstddef>
#include <string>
#include <vector>
#include "bot.h"
#include "loadout.h"
#include "map.h"
#include "tank.h"

// Опис одного рівня
struct Level {
    MapType map;
    Loadout botLoadout;                 // дуло, корпус і скін суперника
    BotSkill botSkill;                  // наскільки добре він грає
    TankTraits botTraits;               // здоров'я, швидкість, жароміцність
    bool isBoss;
    sf::Vector2f place;                 // місце жетона на мапі, частки від 0 до 1
};

// Розділ: кілька рівнів поспіль, останній з них - бос (у четвертому його ще немає)
struct Chapter {
    std::string title;
    std::size_t first;                  // номер першого рівня у списку getLevels()
    std::size_t count;
    Theme theme;
};

// Усі рівні всіх розділів по порядку
const std::vector<Level>& getLevels();
const std::vector<Chapter>& getChapters();

// У якому розділі рівень і який він там за рахунком (перший - 1)
std::size_t getChapterIndex(std::size_t level);
std::size_t getLevelNumber(std::size_t level);

#endif // LEVELS_H
