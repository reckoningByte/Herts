#ifndef ELECTRIC_BOSS_H
#define ELECTRIC_BOSS_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <cstddef>
#include <optional>
#include "bot.h"
#include "map.h"
#include "resources.h"
#include "tank.h"

// Особливі вміння боса електростанції. Їздить і стріляє ним звичайний Bot, а тут додаткове:
// коли здоров'я падає нижче половини, бос тікає на плиту. Там він лікується і заряджається,
// а потім якийсь час швидший і частіше стріляє
class ElectricBoss {
private:
    const Resources& m_resources;
    bool m_isActive = false;
    sf::Vector2f m_center;              // де бос зараз
    float m_time = 0.0f;
    float m_charge = 0.0f;              // скільки вже набрав на плиті: від 0 до 1
    float m_powerTime = 0.0f;           // скільки секунд він ще заряджений
    bool m_isCharging = false;          // чи стоїть зараз на робочій плиті
    std::optional<std::size_t> m_plate; // до якої плити їде
    sf::Sound m_chargeSound;
    sf::Sound m_powerSound;

    bool isPowered() const { return m_powerTime > 0.0f; }
    bool isPlateSafe(sf::Vector2f plate, const Tank& player) const;
    void choosePlate(const Tank& player, const BattleMap& map);
    void updateCharge(Tank& boss, BattleMap& map);
    void giveOrders(Tank& boss, Bot& driver, const BattleMap& map) const;

public:
    explicit ElectricBoss(const Resources& resources);

    // Викликати на початку кожного раунду
    void reset(bool isActive);

    void update(Tank& boss, Bot& driver, const Tank& player, BattleMap& map, bool canHurt);
    void draw(sf::RenderWindow& window) const;          // над танками
    void drawHint(sf::RenderWindow& window, sf::Vector2f position) const;
};

#endif // ELECTRIC_BOSS_H
