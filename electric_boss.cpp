#include "electric_boss.h"
#include "config.h"
#include "steel.h"
#include "ui.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
    const float RETREAT_HEALTH = 0.5f;      // з якої частки здоров'я їде лікуватися

    // Заряджання на плиті
    const float CHARGE_TIME = 2.2f;         // секунд до повного заряду
    const float CHARGE_LEAK = 0.25f;        // яка частка втрачається за секунду поза плитою
    const float HEALING = 20.0f;            // здоров'я за секунду
    const float PLATE_DRAIN_TIME = 14.0f;   // стільки секунд випита плита не працює
    // Гравець із вогнеметом: на скільки далі за його вогонь має бути плита
    const float SAFE_TO_START = 130.0f;     // щоб поїхати на неї
    const float SAFE_TO_STAY = 40.0f;       // щоб не кинути її

    // Заряджений
    const float POWER_TIME = 6.0f;
    const float POWER_SPEED = 1.3f;         // у скільки разів швидше їздить
    const float POWER_RELOAD = 1.6f;        // у скільки разів швидше перезаряджається

    const float RING_RADIUS = 52.0f;
    const float HINT_TIME = 7.0f;           // скільки секунд на початку раунду видно підказку

    const sf::Color SPARK(110, 210, 255);
    const sf::Color HEAL(120, 255, 140);

    // Дуга навколо боса: part від 0 до 1 показує, яку частину кола заповнено
    void drawArcBar(sf::RenderWindow& window, sf::Vector2f center, float part, sf::Color color) {
        const int count = 60;
        int filled = static_cast<int>(std::ceil(part * count));
        const float width = 5.0f;

        sf::VertexArray ring(sf::PrimitiveType::TriangleStrip);
        for (int i = 0; i <= filled; ++i) {
            float angle = 2.0f * PI * static_cast<float>(i) / count - PI / 2.0f;    // починаємо згори
            sf::Vector2f direction(std::cos(angle), std::sin(angle));
            ring.append(sf::Vertex{ center + direction * RING_RADIUS, color });
            ring.append(sf::Vertex{ center + direction * (RING_RADIUS + width), color });
        }
        window.draw(ring);
    }
}

ElectricBoss::ElectricBoss(const Resources& resources)
    : m_resources(resources),
    m_chargeSound(resources.shotCharge),
    m_powerSound(resources.zap)
{
    m_powerSound.setPitch(0.7f);
    m_powerSound.setVolume(70.0f);
}

void ElectricBoss::reset(bool isActive) {
    m_isActive = isActive;
    m_center = { -1000.0f, -1000.0f };
    m_time = 0.0f;
    m_charge = 0.0f;
    m_powerTime = 0.0f;
    m_isCharging = false;
    m_plate.reset();
    m_chargeSound.stop();
}

void ElectricBoss::update(Tank& boss, Bot& driver, const Tank& player, BattleMap& map, bool canHurt) {
    if (!m_isActive) return;
    if (boss.isDead() || !canHurt) {
        m_isCharging = false;
        m_chargeSound.stop();
        if (boss.isDead()) m_powerTime = 0.0f;
        return;
    }

    m_center = boss.getPosition();
    m_time += FRAME_TIME;

    if (isPowered()) {
        m_powerTime -= FRAME_TIME;
    }
    else {
        // Почав заряджатися - не кидає, навіть якщо здоров'я вже вище половини
        if (boss.getHealthPart() < RETREAT_HEALTH || m_isCharging) choosePlate(player, map);
        else m_plate.reset();
        updateCharge(boss, map);
    }
    giveOrders(boss, driver, map);
}

// На плиті бос стоїть нерухомо, тому з вогнеметом поруч його просто спалили б
bool ElectricBoss::isPlateSafe(sf::Vector2f plate, const Tank& player) const {
    if (player.getWeapon() != WeaponType::FLAMETHROWER) return true;

    bool isChosen = m_plate.has_value();
    float margin = isChosen ? SAFE_TO_STAY : SAFE_TO_START;
    return (plate - player.getPosition()).length() > player.getFlameReach() + margin;
}

// Найближча робоча плита. З двох однаково близьких бере ту, що далі від гравця.
// Якщо гравець із вогнеметом під'їхав, кидає її і шукає іншу
void ElectricBoss::choosePlate(const Tank& player, const BattleMap& map) {
    if (m_plate) {
        const ShockPlate& plate = map.plates[*m_plate];
        if (plate.drainTime <= 0.0f && isPlateSafe(plate.area.getCenter(), player)) return;     // уже їде
    }

    m_plate.reset();
    float best = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < map.plates.size(); ++i) {
        if (map.plates[i].drainTime > 0.0f) continue;

        sf::Vector2f center = map.plates[i].area.getCenter();
        if (!isPlateSafe(center, player)) continue;
        float cost = (center - m_center).length() - 0.8f * (center - player.getPosition()).length();
        if (cost < best) {
            best = cost;
            m_plate = i;
        }
    }
}

void ElectricBoss::updateCharge(Tank& boss, BattleMap& map) {
    auto plate = std::find_if(map.plates.begin(), map.plates.end(), [&](const ShockPlate& item) {
        return m_plate && item.drainTime <= 0.0f && item.area.contains(m_center);
    });

    bool wasCharging = m_isCharging;
    m_isCharging = plate != map.plates.end();
    if (!m_isCharging) {
        m_charge = std::max(m_charge - CHARGE_LEAK * FRAME_TIME, 0.0f);
        m_chargeSound.stop();
        return;
    }

    if (!wasCharging) m_chargeSound.play();
    boss.heal(HEALING * FRAME_TIME);
    m_charge += FRAME_TIME / CHARGE_TIME;
    if (m_charge < 1.0f) return;

    // Повний: плита випита і якийсь час не працює
    plate->drainTime = PLATE_DRAIN_TIME;
    m_charge = 0.0f;
    m_powerTime = POWER_TIME;
    m_isCharging = false;
    m_plate.reset();
    m_chargeSound.stop();
    m_powerSound.play();
    boss.createSparks(m_center, SPARK, 70);
}

void ElectricBoss::giveOrders(Tank& boss, Bot& driver, const BattleMap& map) const {
    boss.setPower(isPowered() ? POWER_SPEED : 1.0f, isPowered() ? POWER_RELOAD : 1.0f);

    if (m_plate && !isPowered()) driver.setGoal(map.plates[*m_plate].area.getCenter());
    else driver.setGoal(std::nullopt);
}

// --- МАЛЮВАННЯ ---

void ElectricBoss::draw(sf::RenderWindow& window) const {
    if (!m_isActive) return;

    if (isPowered()) {
        // Останню секунду світіння блимає: зараз згасне
        bool isEnding = m_powerTime < 1.0f && static_cast<int>(m_powerTime * 12.0f) % 2 == 0;
        float alpha = isEnding ? 0.3f : 0.75f + 0.15f * std::sin(m_time * 9.0f);
        drawGlow(window, m_resources, m_center, RING_RADIUS * 1.7f, withAlpha(SPARK, alpha));

        for (int i = 0; i < 3; ++i) {
            float angle = m_time * 4.0f + static_cast<float>(i) * 2.0f * PI / 3.0f;
            sf::Vector2f from = sf::Vector2f(std::cos(angle), std::sin(angle)) * 30.0f;
            sf::Vector2f to = sf::Vector2f(std::cos(angle + 0.9f), std::sin(angle + 0.9f)) * RING_RADIUS;
            drawLightning(window, m_center + from, m_center + to, withAlpha(SPARK, alpha), 5.0f);
        }
        drawArcBar(window, m_center, m_powerTime / POWER_TIME, withAlpha(SPARK, 0.9f));
        return;
    }

    if (m_isCharging) {
        // Струм тече з плити в танк, а зелене світіння показує, що бос лікується
        drawGlow(window, m_resources, m_center, RING_RADIUS * 1.3f, withAlpha(HEAL, 0.35f + 0.2f * std::sin(m_time * 8.0f)));
        for (int i = 0; i < 4; ++i) {
            float angle = PI / 4.0f + static_cast<float>(i) * PI / 2.0f;
            sf::Vector2f edge = sf::Vector2f(std::cos(angle), std::sin(angle)) * 58.0f;
            drawLightning(window, m_center + edge, m_center + edge * 0.3f, withAlpha(SPARK, 0.8f), 6.0f);
        }
    }
    if (m_charge > 0.0f) {
        drawArcBar(window, m_center, 1.0f, sf::Color(20, 26, 34, 170));
        drawArcBar(window, m_center, m_charge, m_isCharging ? HEAL : SPARK);
    }
}

void ElectricBoss::drawHint(sf::RenderWindow& window, sf::Vector2f position) const {
    if (!m_isActive || m_time > HINT_TIME) return;

    float alpha = std::min(HINT_TIME - m_time, 1.0f);
    sf::Text text = createText(m_resources.font, "BELOW HALF HEALTH THE BOSS HEALS ON PLATES. FINISH HIM FAST!", 17, position,
        withAlpha(sf::Color(170, 230, 255), alpha));
    text.setStyle(sf::Text::Bold);
    text.setOutlineThickness(2.0f);
    text.setOutlineColor(withAlpha(sf::Color::Black, alpha));
    centerOrigin(text);
    window.draw(text);
}
