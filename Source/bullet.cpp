#include "bullet.h"
#include "config.h"
#include <cmath>
#include <cstdint>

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
    m_age++;

    m_sprite.move(m_direction * m_speed);
    if (m_driftFrames > 0) {
        m_sprite.move(m_drift);
        m_driftFrames--;
    }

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
    if (!m_alive) return;

    if (m_isBolt) {
        drawBolt(window);
        return;
    }

    // Світіння під кулею, щоб дві сусідні кулі було видно окремо
    if (m_electricity > 0.0f) {
        drawElectricity(window);
    }
    window.draw(m_sprite);
}

// Голка з трьох шарів: широке червоне світіння, яскравіша середина і біла серцевина.
// Спереду вістря, а ззаду довгий хвіст, що тане
void Bullet::drawBolt(sf::RenderWindow& window) const {
    struct Layer {
        float width;
        float tail;
        sf::Color color;
    };
    const Layer layers[] = {
        { 13.0f, 95.0f, sf::Color(255, 25, 25, 130) },
        { 7.0f, 85.0f, sf::Color(255, 80, 60, 230) },
        { 3.5f, 75.0f, sf::Color(255, 250, 245) }
    };

    sf::Vector2f side = m_direction.perpendicular();
    for (const auto& layer : layers) {
        sf::Color transparent = layer.color;
        transparent.a = 0;

        // Чотирикутник: кінчик хвоста, дві бокові точки і вістря. TriangleStrip ділить його на два трикутники
        sf::VertexArray shape(sf::PrimitiveType::TriangleStrip, 4);
        shape[0] = sf::Vertex{ getPosition() - m_direction * layer.tail, transparent };
        shape[1] = sf::Vertex{ getPosition() + side * (layer.width / 2.0f), layer.color };
        shape[2] = sf::Vertex{ getPosition() - side * (layer.width / 2.0f), layer.color };
        shape[3] = sf::Vertex{ getPosition() + m_direction * (6.0f + layer.width), layer.color };
        window.draw(shape, sf::BlendAdd);
    }
}

// Невелике світіння, що пульсує, і кілька коротких розрядів навколо кулі.
// Радіуси малі, бо кулі одного залпу летять за 12 пікселів одна від одної
void Bullet::drawElectricity(sf::RenderWindow& window) const {
    sf::Vector2f center = m_sprite.getPosition();
    float time = static_cast<float>(m_age);
    float pulse = 1.0f + 0.1f * std::sin(time * 0.5f);

    // Два кола одне в одному. BlendAdd додає світло, тому ближче до кулі яскравіше
    for (float radius : { 8.5f, 7.0f }) {
        float size = radius * pulse * (0.5f + 0.5f * m_electricity);
        sf::CircleShape glow(size);
        glow.setOrigin({ size, size });
        glow.setPosition(center);
        glow.setFillColor(sf::Color(40, 120, 255, static_cast<std::uint8_t>(80.0f * m_electricity)));
        window.draw(glow, sf::BlendAdd);
    }

    const int sparkCount = 3;
    for (int i = 0; i < sparkCount; ++i) {
        // Розряди стоять рівномірно по колу і разом обертаються. Кожен - ламана з двох відрізків
        float angle = 2.0f * PI * static_cast<float>(i) / sparkCount + time * 0.35f;
        float bend = 0.5f * std::sin(time * 1.7f + static_cast<float>(i) * 2.0f);
        sf::Vector2f start = center + sf::Vector2f(std::cos(angle), std::sin(angle)) * 6.0f;
        sf::Vector2f middle = center + sf::Vector2f(std::cos(angle + bend), std::sin(angle + bend)) * 8.5f;
        sf::Vector2f end = center + sf::Vector2f(std::cos(angle - bend), std::sin(angle - bend)) * 11.0f;

        sf::Color color(200, 235, 255, static_cast<std::uint8_t>(255.0f * m_electricity));
        sf::VertexArray line(sf::PrimitiveType::LineStrip, 3);
        line[0] = sf::Vertex{ start, color };
        line[1] = sf::Vertex{ middle, color };
        line[2] = sf::Vertex{ end, sf::Color(80, 160, 255, 0) };       // кінчик прозорий
        window.draw(line);
    }
}

void Bullet::setPair(int pairId, sf::Vector2f drift, int frames) {
    m_pairId = pairId;
    m_drift = drift;
    m_driftFrames = frames;
}

void Bullet::setBlinking(bool blink) {
    m_isBlinking = blink;
    if (blink) {
        m_sprite.setColor(BLINK_DARK);
    }
}
