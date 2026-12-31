#include "fire_boss.h"
#include "config.h"
#include "steel.h"
#include <algorithm>
#include <cmath>

namespace {
    const float PATCH_STEP = 20.0f;         // через скільки пікселів шляху лишає вогонь

    // Лють
    const float RAGE_HEALTH = 0.5f;         // з якої частки здоров'я
    const float RAGE_SPEED = 1.15f;         // у скільки разів стає швидшим

    // Кільце вогню: пауза, попередження, вибух. У секундах від початку циклу
    const float NOVA_WARNING = 3.5f;
    const float NOVA_START = 4.5f;
    const float NOVA_END = 4.9f;
    const float NOVA_RADIUS = 165.0f;
    const float NOVA_DAMAGE = 20.0f;

    const sf::Color HOT(255, 120, 30);
}

FireBoss::FireBoss(const Resources& resources)
    : m_resources(resources),
    m_novaSound(resources.flameStart)
{
}

void FireBoss::reset(bool isActive) {
    m_isActive = isActive;
    m_isRaging = false;
    m_time = 0.0f;
    m_novaTimer = 0.0f;
    m_hasNovaHit = false;
    m_center = { -1000.0f, -1000.0f };
    m_lastPatch = m_center;
}

void FireBoss::update(Tank& boss, Tank& player, FireGround& ground, bool canHurt) {
    if (!m_isActive || boss.isDead()) return;
    m_time += FRAME_TIME;
    m_center = boss.getPosition();

    if ((m_center - m_lastPatch).length() > PATCH_STEP) {
        ground.addPatch(m_center);
        m_lastPatch = m_center;
    }

    if (!m_isRaging && boss.getHealthPart() <= RAGE_HEALTH) {
        m_isRaging = true;
        boss.setSpeedBoost(RAGE_SPEED);
        boss.createSparks(m_center, HOT, 60);
        m_novaTimer = NOVA_WARNING;         // перше кільце одразу
        m_novaSound.play();
    }

    if (m_isRaging) {
        // Корпус пульсує, ніби розжарений
        auto shade = static_cast<std::uint8_t>(150.0f + 50.0f * std::sin(m_time * 8.0f));
        boss.setTint(sf::Color(255, shade, 110));
        updateNova(boss, player, canHurt);
    }
}

void FireBoss::updateNova(const Tank& boss, Tank& player, bool canHurt) {
    float before = m_novaTimer;
    m_novaTimer += FRAME_TIME;
    if (before < NOVA_START && m_novaTimer >= NOVA_START) m_novaSound.play();

    float radius = novaRadius();
    float distance = (player.getPosition() - boss.getPosition()).length();
    if (canHurt && radius > 0.0f && !m_hasNovaHit && distance < radius + 15.0f) {
        player.takeDamage(NOVA_DAMAGE);
        player.ignite(1.0f);
        m_hasNovaHit = true;
    }

    if (m_novaTimer >= NOVA_END) {
        m_novaTimer = 0.0f;
        m_hasNovaHit = false;
    }
}

float FireBoss::novaRadius() const {
    if (!m_isRaging || m_novaTimer < NOVA_START) return 0.0f;
    return NOVA_RADIUS * std::min((m_novaTimer - NOVA_START) / (NOVA_END - NOVA_START), 1.0f);
}

void FireBoss::draw(sf::RenderWindow& window) const {
    if (!m_isActive) return;
    drawGlow(window, m_resources, m_center, m_isRaging ? 95.0f : 65.0f,
        withAlpha(HOT, (m_isRaging ? 0.6f : 0.3f) + 0.1f * std::sin(m_time * 5.0f)));
    if (!m_isRaging) return;

    auto drawRing = [&](float radius, float thickness, sf::Color color) {
        sf::CircleShape ring(radius, 60);
        ring.setOrigin({ radius, radius });
        ring.setPosition(m_center);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(thickness);
        ring.setOutlineColor(color);
        window.draw(ring, sf::BlendAdd);
    };

    // Попередження: тонке коло показує, докуди дістане вогонь
    if (m_novaTimer >= NOVA_WARNING && m_novaTimer < NOVA_START) {
        float part = (m_novaTimer - NOVA_WARNING) / (NOVA_START - NOVA_WARNING);
        drawRing(NOVA_RADIUS, 2.0f, withAlpha(HOT, 0.3f + 0.7f * part));
        drawGlow(window, m_resources, m_center, NOVA_RADIUS, withAlpha(HOT, 0.4f * part));
    }

    float radius = novaRadius();
    if (radius > 0.0f) {
        drawRing(radius, 5.0f, sf::Color(255, 220, 120));
        drawRing(radius * 0.9f, 14.0f, sf::Color(255, 120, 30, 190));
        drawRing(radius * 0.75f, 20.0f, sf::Color(220, 50, 15, 110));
    }
}
