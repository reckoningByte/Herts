#include "round_intro.h"
#include "config.h"
#include "steel.h"
#include "ui.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {
    // Розклад заставки в секундах від її початку
    const float DROP_END = 0.6f;            // табличка впала і зупинилася
    const float DRIVE_END = 1.4f;           // танки доїхали
    const float TURRET_START = 1.0f;        // дула починають повертатися, коли танки ще гальмують
    const float TURRET_END = 1.9f;
    const float LIFT_START = 2.1f;          // табличка їде назад угору
    const float FIGHT_START = 2.4f;         // бій! Далі керують гравці
    const float FIGHT_TEXT_TIME = 0.8f;     // скільки видно напис FIGHT!

    const sf::Vector2f SIGN_SIZE(330.0f, 96.0f);

    // Яка частина відрізка часу від start до end уже минула: від 0 до 1
    float partOf(float time, float start, float end) {
        return std::clamp((time - start) / (end - start), 0.0f, 1.0f);
    }

    // Швидко на початку, повільно в кінці: так гальмує танк
    float slowDown(float part) {
        return 1.0f - (1.0f - part) * (1.0f - part);
    }

    // Повільно на початку і в кінці, швидко посередині
    float smooth(float part) {
        return part * part * (3.0f - 2.0f * part);
    }

    // Падіння з одним відскоком: 0 - угорі, 1 - на місці
    float bounce(float part) {
        const float hit = 0.6f;             // у цю мить табличка вперше долітає донизу
        if (part < hit) return (part / hit) * (part / hit);

        float after = (part - hit) / (1.0f - hit);
        return 1.0f - 0.12f * 4.0f * after * (1.0f - after);
    }
}

RoundIntro::RoundIntro(const Resources& resources)
    : m_resources(resources),
    m_title(createText(resources.font, "", 38, { 0.0f, 0.0f })),
    m_subtitle(createText(resources.font, "", 16, { 0.0f, 0.0f }, sf::Color(185, 190, 198))),
    m_fightText(createText(resources.font, "FIGHT!", 80, { 0.0f, 0.0f }))
{
    m_title.setStyle(sf::Text::Bold);
    m_fightText.setStyle(sf::Text::Bold);
    m_fightText.setOutlineThickness(4.0f);
    centerOrigin(m_fightText);
}

void RoundIntro::start(const std::string& title, const std::string& subtitle, bool isBoss) {
    m_title.setString(title);
    m_title.setFillColor(isBoss ? sf::Color(255, 90, 65) : sf::Color(255, 190, 110));
    centerOrigin(m_title);

    m_subtitle.setString(subtitle);
    centerOrigin(m_subtitle);

    m_borderColor = isBoss ? sf::Color(170, 45, 30) : sf::Color(125, 130, 138);
    m_time = 0.0f;
}

void RoundIntro::skip() {
    m_time = std::max(m_time, FIGHT_START);
}

void RoundIntro::update() {
    m_time += FRAME_TIME;
}

bool RoundIntro::isActive() const {
    return m_time < FIGHT_START;
}

float RoundIntro::getDrivePart() const {
    return slowDown(partOf(m_time, 0.0f, DRIVE_END));
}

float RoundIntro::getTurretPart() const {
    return smooth(partOf(m_time, TURRET_START, TURRET_END));
}

void RoundIntro::draw(sf::RenderWindow& window) {
    if (isActive()) {
        drawSign(window);
    }
    else if (m_time < FIGHT_START + FIGHT_TEXT_TIME) {
        drawFight(window);
    }
}

void RoundIntro::drawSign(sf::RenderWindow& window) {
    float ceiling = m_field.position.y;
    float hiddenY = ceiling - SIGN_SIZE.y;                  // табличка повністю за екраном
    float shownY = m_field.getCenter().y - 95.0f;

    float part = bounce(partOf(m_time, 0.0f, DROP_END));
    float lift = partOf(m_time, LIFT_START, FIGHT_START);
    part -= lift * lift;                                    // угору - дедалі швидше

    sf::Vector2f center(m_field.getCenter().x, hiddenY + (shownY - hiddenY) * part);
    drawHangingPlate(window, m_resources, center, SIGN_SIZE, ceiling, m_borderColor);

    m_title.setPosition(center - sf::Vector2f(0.0f, 12.0f));
    m_subtitle.setPosition(center + sf::Vector2f(0.0f, 26.0f));
    window.draw(m_title);
    window.draw(m_subtitle);
}

// Напис з'являється великим, швидко стискається до свого розміру і тане
void RoundIntro::drawFight(sf::RenderWindow& window) {
    float part = partOf(m_time, FIGHT_START, FIGHT_START + FIGHT_TEXT_TIME);
    float scale = 1.0f + 0.7f * (1.0f - slowDown(std::min(part * 4.0f, 1.0f)));
    float alpha = 1.0f - partOf(part, 0.5f, 1.0f);
    auto alphaByte = static_cast<std::uint8_t>(alpha * 255.0f);

    m_fightText.setPosition({ m_field.getCenter().x, m_field.getCenter().y - 95.0f });
    m_fightText.setScale({ scale, scale });
    m_fightText.setFillColor(sf::Color(255, 150, 50, alphaByte));
    m_fightText.setOutlineColor(sf::Color(0, 0, 0, alphaByte));
    window.draw(m_fightText);
}
