#ifndef FIRE_BOSS_H
#define FIRE_BOSS_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include "fire_ground.h"
#include "resources.h"
#include "tank.h"

// Особливі вміння вогняного боса. Їздить і стріляє ним звичайний Bot, а тут лише додаткове:
// вогняний слід, лють на половині здоров'я і кільце вогню навколо себе
class FireBoss {
private:
    const Resources& m_resources;
    bool m_isActive = false;            // чи бере бос участь у цьому бою
    bool m_isRaging = false;
    sf::Vector2f m_center;              // де бос зараз
    sf::Vector2f m_lastPatch;           // де лишив останню пляму вогню
    float m_time = 0.0f;
    float m_novaTimer = 0.0f;           // секунди від початку циклу кільця
    bool m_hasNovaHit = false;          // кільце ранить лише раз
    sf::Sound m_novaSound;

    float novaRadius() const;           // який завширшки зараз вогонь, 0 - кільця немає
    void updateNova(const Tank& boss, Tank& player, bool canHurt);

public:
    explicit FireBoss(const Resources& resources);

    // Викликати на початку кожного раунду
    void reset(bool isActive);

    void update(Tank& boss, Tank& player, FireGround& ground, bool canHurt);
    void draw(sf::RenderWindow& window) const;      // під танками
};

#endif // FIRE_BOSS_H
