#include "menu_background.h"
#include "config.h"
#include "steel.h"
#include "ui.h"
#include <cmath>
#include <cstddef>
#include <cstdlib>

namespace {
    const std::size_t SPARK_COUNT = 45;

    float randomFloat(float low, float high) {
        return low + (high - low) * static_cast<float>(std::rand() % 1000) / 999.0f;
    }
}

MenuBackground::MenuBackground(const Resources& resources)
    : m_resources(resources),
    m_sparks(SPARK_COUNT)
{
}

void MenuBackground::setField(const sf::FloatRect& field) {
    m_field = field;
    // Одразу по всьому екрану, інакше спершу він був би порожній
    for (auto& spark : m_sparks) {
        placeSpark(spark, field.position.y + randomFloat(0.0f, field.size.y));
    }
}

void MenuBackground::placeSpark(Spark& spark, float y) const {
    spark.position = { m_field.position.x + randomFloat(0.0f, m_field.size.x), y };
    spark.speed = randomFloat(18.0f, 70.0f);
    spark.phase = randomFloat(0.0f, 2.0f * PI);
    spark.size = randomFloat(1.0f, 2.6f);
}

void MenuBackground::update() {
    m_time += FRAME_TIME;
    float bottom = m_field.position.y + m_field.size.y;
    for (auto& spark : m_sparks) {
        spark.position.y -= spark.speed * FRAME_TIME;
        spark.position.x += std::sin(m_time * 1.3f + spark.phase) * 14.0f * FRAME_TIME;
        if (spark.position.y < m_field.position.y) placeSpark(spark, bottom);   // вилетіла вгорі - летить знову знизу
    }
}

void MenuBackground::draw(sf::RenderWindow& window) const {
    const float left = m_field.position.x;
    const float right = left + m_field.size.x;
    const float top = m_field.position.y;
    const float bottom = top + m_field.size.y;

    sf::Sprite plates(m_resources.steelPlates, sf::IntRect({ 0, 0 }, sf::Vector2i(m_field.size) + sf::Vector2i(1, 1)));
    plates.setPosition(m_field.position);
    plates.setColor(sf::Color(165, 160, 162));
    window.draw(plates);

    const sf::Color shade(66, 64, 68);
    sf::Angle angle = sf::degrees(m_time * 9.0f);
    drawSprite(window, m_resources.gear, { left + 30.0f, bottom - 30.0f }, 1.3f, shade, angle);
    drawSprite(window, m_resources.gear, { right - 10.0f, top + 60.0f }, 1.5f, shade, -angle);

    // Згори темніше, а знизу світиться, ніби там розпечений метал
    drawGradient(window, m_field, sf::Color(8, 9, 13, 170), sf::Color(20, 12, 8, 70));
    float light = 0.34f + 0.06f * std::sin(m_time * 1.4f);
    drawGlow(window, m_resources, { m_field.getCenter().x, bottom + 60.0f }, m_field.size.x * 0.62f,
        withAlpha(sf::Color(255, 120, 30), light));

    for (const auto& spark : m_sparks) {
        // Угорі іскра гасне
        float life = (spark.position.y - top) / m_field.size.y;
        float flicker = 0.7f + 0.3f * std::sin(m_time * 6.0f + spark.phase);
        sf::CircleShape shape(spark.size);
        shape.setOrigin({ spark.size, spark.size });
        shape.setPosition(spark.position);
        shape.setFillColor(withAlpha(sf::Color(255, 175, 80), life * flicker));
        window.draw(shape);
    }
}
