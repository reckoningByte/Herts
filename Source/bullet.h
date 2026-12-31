#ifndef BULLET_H
#define BULLET_H

#include <SFML/Graphics.hpp>

class Bullet {
private:
    sf::Sprite m_sprite;
    sf::Vector2f m_direction;
    float m_speed = 10.0f;
    float m_damage = 20.0f;
    int m_owner;
    unsigned int m_id = 0;              // номер, за яким кулю впізнають у грі через мережу
    bool m_alive = true;
    float m_lifetime = 3.0f;

    // Tesla і EMP: дві кулі одного залпу мають однаковий номер пари. 0 - куля сама по собі
    int m_pairId = 0;
    sf::Vector2f m_drift;               // зсув убік за кадр: кулі пари розходяться
    int m_driftFrames = 0;

    // Ефект миготіння (кулі подвійної гармати)
    bool m_isBlinking = false;
    int m_blinkCounter = 0;
    bool m_isLightBlue = false;

    // Електричний заряд навколо кулі: від 0 (немає) до 1
    float m_electricity = 0.0f;
    int m_age = 0;                      // скільки кадрів куля летить, від цього залежить анімація

    // Постріл лазера: замість круглої кулі гостра світла голка
    bool m_isBolt = false;

    void updateBlinking();
    void drawBolt(sf::RenderWindow& window) const;
    void drawElectricity(sf::RenderWindow& window) const;

public:
    Bullet(sf::Vector2f position, float angleDeg, int owner, const sf::Texture& texture);

    void update();
    void draw(sf::RenderWindow& window) const;

    void setSpeed(float speed) { m_speed = speed; }
    void setSizeFactor(float factor) { m_sprite.scale({ factor, factor }); }     // у скільки разів змінити розмір
    void setDamage(float damage) { m_damage = damage; }
    void setBlinking(bool blink);
    void setElectricity(float power) { m_electricity = power; }
    void makeBolt() { m_isBolt = true; }
    void destroy() { m_alive = false; }
    void setId(unsigned int id) { m_id = id; }
    void setPosition(sf::Vector2f position) { m_sprite.setPosition(position); }

    // drift - на скільки куля зсувається вбік за кадр, frames - скільки кадрів це триває
    void setPair(int pairId, sf::Vector2f drift, int frames);
    void breakPair() { m_pairId = 0; }

    bool isAlive() const { return m_alive; }
    unsigned int getId() const { return m_id; }
    float getAngle() const { return m_sprite.getRotation().asDegrees(); }
    float getSpeed() const { return m_speed; }
    float getElectricity() const { return m_electricity; }
    int getOwner() const { return m_owner; }
    float getDamage() const { return m_damage; }
    int getPairId() const { return m_pairId; }
    sf::Vector2f getVelocity() const { return m_direction * m_speed; }   // зсув за один кадр
    sf::Vector2f getPosition() const { return m_sprite.getPosition(); }
    sf::FloatRect getBounds() const { return m_sprite.getGlobalBounds(); }
};

#endif // BULLET_H
