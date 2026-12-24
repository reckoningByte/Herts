#include "bullet.h"
#include "config.h"
#include <cmath>

namespace {
    const float BULLET_SIZE = 12.0f;            // розмір кулі на екрані в пікселях
    const int BLINK_FRAMES = 5;                 // скільки кадрів тримається один колір
    const sf::Color BLINK_DARK(0, 100, 255);
    const sf::Color BLINK_LIGHT(100, 200, 255);
}

Bullet::Bullet(sf::Vector2f position, float angleDeg, int owner, const sf::Texture& texture)
    : m_sprite(texture), m_owner(owner)
{
    // Точка прив'язки в центрі текстури, щоб куля оберталася навколо центру
    sf::Vector2f texSize(texture.getSize());
    m_sprite.setOrigin(texSize / 2.0f);

    // Масштаб підбираємо так, щоб будь-яка текстура стала розміром BULLET_SIZE
    m_sprite.setScale({ BULLET_SIZE / texSize.x, BULLET_SIZE / texSize.y });

    m_sprite.setPosition(position);
    m_sprite.setRotation(sf::degrees(angleDeg));

    // Кут 0 означає "вгору", а cos/sin рахують від напрямку "вправо", тому віднімаємо 90 градусів
    float rad = (angleDeg - 90.0f) * PI / 180.0f;
    m_direction = sf::Vector2f(std::cos(rad), std::sin(rad));
}

void Bullet::update() {
    if (!m_alive) return;

    m_sprite.move(m_direction * m_speed);

    m_lifetime -= FRAME_TIME;
    if (m_lifetime <= 0.0f) {
        m_alive = false;
    }

    if (m_isBlinking) {
        updateBlinking();
    }
}

void Bullet::updateBlinking() {
    m_blinkCounter++;
    if (m_blinkCounter > BLINK_FRAMES) {
        m_isLightBlue = !m_isLightBlue;
        m_blinkCounter = 0;
    }
    m_sprite.setColor(m_isLightBlue ? BLINK_LIGHT : BLINK_DARK);
}

void Bullet::draw(sf::RenderWindow& window) const {
    if (m_alive) {
        window.draw(m_sprite);
    }
}

void Bullet::setBlinking(bool blink) {
    m_isBlinking = blink;
    if (blink) {
        m_sprite.setColor(BLINK_DARK);
    }
}
