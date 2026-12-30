#ifndef FIRE_GROUND_H
#define FIRE_GROUND_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>
#include "map.h"
#include "resources.h"
#include "tank.h"

// Розплавлений метал у прямокутнику. Для карт і для мапи рівнів
void drawLava(sf::RenderWindow& window, const Resources& resources, const sf::FloatRect& rect, float time);

// Усе гаряче на підлозі: канали з лавою, решітки, що вивергаються, і вогняний слід боса.
// Коли раунд затягнувся, лава піднімається і заливає поле від країв до центру.
// Ранить обидва танки, крім жароміцних (Tank::isFireproof)
class FireGround {
private:
    // Вогонь, що лишився після боса
    struct Patch {
        sf::Vector2f position;
        float timeLeft;
    };

    // Частинка полум'я, лише для краси
    struct Particle {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float age;
        float lifetime;
        float size;
    };

    const Resources& m_resources;
    std::vector<sf::FloatRect> m_lava;
    std::vector<Vent> m_vents;
    std::vector<Patch> m_patches;
    std::vector<Particle> m_particles;
    float m_time = 0.0f;                // секунди від початку матчу
    float m_roundTime = 0.0f;           // секунди бою в цьому раунді
    bool m_canFlood = false;            // чи піднімається лава на цій карті
    sf::FloatRect m_field;
    sf::Sound m_ventSound;
    sf::Sound m_floodSound;

    float ventTime(const Vent& vent) const;     // скільки секунд триває цикл цієї решітки
    sf::FloatRect safeArea() const;             // куди лава ще не дійшла
    bool isFlooding() const;
    void drawFlood(sf::RenderWindow& window) const;
    bool isErupting(const Vent& vent) const;
    void hurt(Tank& tank) const;
    void addParticle(sf::Vector2f center, float spread, float rise);

public:
    explicit FireGround(const Resources& resources);

    void reset(const BattleMap& map);       // на початку матчу
    void startRound();                      // на початку раунду. Канали й решітки працюють далі
    void setField(const sf::FloatRect& field) { m_field = field; }
    void addPatch(sf::Vector2f position);

    // Гра через мережу: у друга все на карті відбувається за годинником господаря
    float getTime() const { return m_time; }
    float getRoundTime() const { return m_roundTime; }
    void setTime(float time, float roundTime);

    // canHurt = false після кінця раунду: вогонь горить далі, але вже не ранить
    void update(Tank& first, Tank& second, bool canHurt);
    void drawFloor(sf::RenderWindow& window) const;     // під танками
    void drawFlames(sf::RenderWindow& window) const;    // над танками
    void drawTimer(sf::RenderWindow& window) const;     // відлік до підйому лави
};

#endif // FIRE_GROUND_H
