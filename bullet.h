#ifndef BULLET_H
#define BULLET_H

#include <SFML/Graphics.hpp>

class Bullet {
private:
    sf::Sprite m_sprite;
    sf::Vector2f m_direction;
    float m_speed = 10.0f;
    int m_owner;
    bool m_alive = true;
    float m_lifetime = 3.0f;

    // Ефект миготіння (кулі подвійної гармати)
    bool m_isBlinking = false;
    int m_blinkCounter = 0;
    bool m_isLightBlue = false;

    void updateBlinking();

public:
    Bullet(sf::Vector2f position, float angleDeg, int owner, const sf::Texture& texture);

    void update();
    void draw(sf::RenderWindow& window) const;

    void setSpeed(float speed) { m_speed = speed; }
    void setBlinking(bool blink);
    void destroy() { m_alive = false; }

    bool isAlive() const { return m_alive; }
    int getOwner() const { return m_owner; }
    sf::Vector2f getVelocity() const { return m_direction * m_speed; }   // зсув за один кадр
    sf::Vector2f getPosition() const { return m_sprite.getPosition(); }
    sf::FloatRect getBounds() const { return m_sprite.getGlobalBounds(); }
};

#endif // BULLET_H
