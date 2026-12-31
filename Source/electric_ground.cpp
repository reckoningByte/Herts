#include "electric_ground.h"
#include "config.h"
#include "steel.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
    // Цикл у секундах: спершу вимкнено, потім попередження, потім струм до кінця циклу
    const float FENCE_CYCLE = 5.4f;
    const float FENCE_WARNING = 2.6f;
    const float FENCE_ON = 3.4f;

    const float PLATE_CYCLE = 5.0f;
    const float PLATE_WARNING = 3.2f;
    const float PLATE_ON = 4.3f;

    const float FENCE_DAMAGE = 45.0f;       // за секунду
    const float PLATE_DAMAGE = 10.0f;       // за один удар
    const float PLATE_SHOCK_TIME = 1.5f;    // стільки секунд танк повільний і без нітро

    const sf::Color SPARK(130, 210, 255);

    ElectricState stateAt(float time, float cycle, float warning, float on) {
        float part = std::fmod(time, cycle);
        return part >= on ? ElectricState::ON : part >= warning ? ElectricState::WARNING : ElectricState::OFF;
    }

    ElectricTimer timerAt(float time, float cycle, float on) {
        float part = std::fmod(time, cycle);
        return { std::max(on - part, 0.0f), cycle - part };
    }

    bool touches(const sf::FloatRect& a, const sf::FloatRect& b) {
        return a.findIntersection(b).has_value();
    }
}

ElectricGround::ElectricGround(const Resources& resources)
    : m_resources(resources),
    m_zapSound(resources.zap)
{
    m_zapSound.setVolume(45.0f);
}

void ElectricGround::reset(BattleMap& map) {
    m_time = 0.0f;
    updateStates(map);
}

void ElectricGround::startRound(BattleMap& map) {
    for (auto& plate : map.plates) {
        plate.drainTime = 0.0f;
    }
}

void ElectricGround::updateStates(BattleMap& map) {
    for (auto& fence : map.fences) {
        fence.state = stateAt(m_time + fence.delay, FENCE_CYCLE, FENCE_WARNING, FENCE_ON);
        fence.timer = timerAt(m_time + fence.delay, FENCE_CYCLE, FENCE_ON);
    }
    for (auto& plate : map.plates) {
        // Випита плита мовчить, поки не набере заряд знову
        if (plate.drainTime > 0.0f) {
            plate.drainTime = std::max(plate.drainTime - FRAME_TIME, 0.0f);
            plate.state = ElectricState::OFF;
            plate.timer = { plate.drainTime, plate.drainTime };
            continue;
        }
        plate.state = stateAt(m_time + plate.delay, PLATE_CYCLE, PLATE_WARNING, PLATE_ON);
        plate.timer = timerAt(m_time + plate.delay, PLATE_CYCLE, PLATE_ON);
    }
}

void ElectricGround::update(BattleMap& map, Tank& first, Tank& second, bool canHurt) {
    if (map.fences.empty() && map.plates.empty()) return;

    std::size_t before = map.countLive();
    m_time += FRAME_TIME;
    updateStates(map);
    if (map.countLive() > before) m_zapSound.play();

    stopBullets(map, first);
    stopBullets(map, second);
    if (canHurt) {
        hurt(map, first);
        hurt(map, second);
    }
}

void ElectricGround::hurt(const BattleMap& map, Tank& tank) const {
    if (tank.isDead()) return;

    for (const auto& fence : map.fences) {
        if (fence.state != ElectricState::ON || !touches(fence.getBounds(), tank.getBounds())) continue;
        tank.takeDamage(FENCE_DAMAGE * FRAME_TIME);
        if (std::rand() % 3 == 0) tank.createSparks(tank.getPosition(), SPARK, 3);
    }

    // Босові плита не шкодить: він на ній заряджається (electric_boss.cpp).
    // Решту б'є один раз: поки танк паралізований, shock() повертає false
    if (!tank.isFireproof() && map.isOnLivePlate(tank.getPosition()) && tank.shock(PLATE_SHOCK_TIME)) {
        tank.takeDamage(PLATE_DAMAGE);
    }
}

// Крізь увімкнений паркан не прострілити
void ElectricGround::stopBullets(const BattleMap& map, Tank& shooter) const {
    for (auto& bullet : shooter.getBullets()) {
        if (!bullet.isAlive()) continue;

        // Куля за кадр пролітає більше, ніж товщина паркана, тому перевіряємо весь її шлях
        sf::Vector2f end = bullet.getPosition();
        sf::Vector2f start = end - bullet.getVelocity();
        for (float part : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f }) {
            sf::Vector2f point = start + (end - start) * part;
            if (!map.isInLiveFence(point)) continue;

            shooter.createSparks(point, SPARK, 14);
            bullet.destroy();
            break;
        }
    }
}

// --- МАЛЮВАННЯ ---

void ElectricGround::drawFloor(sf::RenderWindow& window, const BattleMap& map) const {
    for (const auto& plate : map.plates) {
        sf::Vector2f center = plate.area.getCenter();
        float size = plate.area.size.x;
        drawSprite(window, m_resources.shockPlate, center, size / static_cast<float>(m_resources.shockPlate.getSize().x));

        if (plate.drainTime > 0.0f) {
            sf::RectangleShape shade(plate.area.size);      // темна: заряду немає
            shade.setPosition(plate.area.position);
            shade.setFillColor(sf::Color(0, 0, 0, 150));
            window.draw(shade);
        }
        else if (plate.state == ElectricState::WARNING) {
            // Блимає дедалі частіше
            float passed = std::fmod(m_time + plate.delay, PLATE_CYCLE) - PLATE_WARNING;
            float light = 0.5f + 0.5f * std::sin(passed * passed * 30.0f);
            drawGlow(window, m_resources, center, size * 0.75f, withAlpha(SPARK, 0.25f + 0.55f * light));
        }
        else if (plate.state == ElectricState::ON) {
            drawGlow(window, m_resources, center, size, SPARK);
        }
    }

    // Слід на підлозі показує, де буде паркан, навіть коли він вимкнений
    for (const auto& fence : map.fences) {
        sf::FloatRect bounds = fence.getBounds();
        sf::RectangleShape groove(bounds.size);
        groove.setPosition(bounds.position);
        groove.setFillColor(sf::Color(18, 24, 32));
        groove.setOutlineThickness(1.5f);
        groove.setOutlineColor(sf::Color(110, 125, 140));
        window.draw(groove);

        if (fence.state == ElectricState::WARNING) {
            groove.setFillColor(withAlpha(SPARK, 0.35f + 0.35f * std::sin(m_time * 30.0f)));
            window.draw(groove);
        }
    }
}

void ElectricGround::drawBolts(sf::RenderWindow& window, const BattleMap& map) const {
    for (const auto& plate : map.plates) {
        if (plate.state != ElectricState::ON) continue;

        // Розряди від центра плити до випадкових точок на її краю
        for (int i = 0; i < 4; ++i) {
            float angle = m_time * 9.0f + static_cast<float>(i) * PI / 2.0f + static_cast<float>(std::rand() % 100) / 100.0f;
            sf::Vector2f edge = sf::Vector2f(std::cos(angle), std::sin(angle)) * plate.area.size.x * 0.48f;
            drawLightning(window, plate.area.getCenter(), plate.area.getCenter() + edge, SPARK);
        }
    }

    for (const auto& fence : map.fences) {
        if (fence.state == ElectricState::ON) {
            drawLightning(window, fence.start, fence.end, SPARK, 9.0f);
            drawLightning(window, fence.start, fence.end, SPARK, 5.0f);
        }
        // Під час попередження проскакують окремі тонкі розряди
        else if (fence.state == ElectricState::WARNING && std::rand() % 4 == 0) {
            drawLightning(window, fence.start, fence.end, sf::Color(130, 210, 255, 90), 6.0f);
        }

        // Стовпи з мідною котушкою і кулею нагорі
        for (sf::Vector2f pole : { fence.start, fence.end }) {
            bool isLive = fence.state != ElectricState::OFF;
            if (isLive) drawGlow(window, m_resources, pole, 34.0f, withAlpha(SPARK, 0.6f));

            const float radii[] = { 13.0f, 11.0f, 6.5f };
            const sf::Color colors[] = { sf::Color(14, 17, 22), sf::Color(196, 122, 66),
                isLive ? sf::Color(200, 240, 255) : sf::Color(150, 165, 180) };
            for (int i = 0; i < 3; ++i) {
                sf::CircleShape circle(radii[i]);
                circle.setOrigin({ radii[i], radii[i] });
                circle.setPosition(pole);
                circle.setFillColor(colors[i]);
                circle.setOutlineThickness(i == 2 ? 2.0f : 0.0f);
                circle.setOutlineColor(colors[0]);
                window.draw(circle);
            }
        }
    }
}
