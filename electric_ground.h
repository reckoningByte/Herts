#ifndef ELECTRIC_GROUND_H
#define ELECTRIC_GROUND_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include "map.h"
#include "resources.h"
#include "tank.h"

// Електрика на картах третього розділу: паркани між стовпами і плити в підлозі.
// Вмикається й вимикається по колу, а перед увімкненням коротко попереджає.
// Стан кожного паркана й плити лежить у самій карті, тому його бачать і боти
class ElectricGround {
private:
    const Resources& m_resources;
    float m_time = 0.0f;                // секунди від початку матчу
    sf::Sound m_zapSound;

    void updateStates(BattleMap& map);
    void hurt(const BattleMap& map, Tank& tank) const;
    void stopBullets(const BattleMap& map, Tank& shooter) const;

public:
    explicit ElectricGround(const Resources& resources);

    // На початку матчу
    void reset(BattleMap& map);

    // На початку кожного раунду: усі плити знову працюють
    void startRound(BattleMap& map);

    // Гра через мережу: у друга струм вмикається за годинником господаря
    float getTime() const { return m_time; }
    void setTime(float time) { m_time = time; }

    // canHurt = false під час заставки і після кінця раунду: блискавки б'ють, але не ранять
    void update(BattleMap& map, Tank& first, Tank& second, bool canHurt);
    void drawFloor(sf::RenderWindow& window, const BattleMap& map) const;       // під танками
    void drawBolts(sf::RenderWindow& window, const BattleMap& map) const;       // над танками
};

#endif // ELECTRIC_GROUND_H
