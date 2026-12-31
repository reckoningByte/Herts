#include "chest_screen.h"
#include "config.h"
#include "steel.h"
#include "tank_picture.h"
#include "ui_sound.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
    const sf::Vector2f CARD_SIZE(180.0f, 240.0f);
    const float CARD_STEP = 204.0f;         // відстань між центрами сусідніх карток
    const sf::Vector2f CHEST_SIZE(300.0f, 210.0f);      // разом із кришкою

    // Розклад відкриття в секундах від кліку
    const float SHAKE_END = 0.5f;           // скриня трясеться
    const float LID_END = 0.8f;             // кришка піднялася
    const float CARDS_START = 0.8f;
    const float CARD_FLIGHT = 0.6f;         // скільки летить одна картка
    const float CARD_DELAY = 0.15f;         // на скільки кожна наступна вилітає пізніше

    const sf::Color GOLD(255, 200, 90);

    float partOf(float time, float start, float end) {
        return std::clamp((time - start) / (end - start), 0.0f, 1.0f);
    }

    // Швидко на початку, повільно в кінці
    float slowDown(float part) {
        return 1.0f - (1.0f - part) * (1.0f - part);
    }
}

ChestScreen::ChestScreen(const Resources& resources)
    : m_resources(resources),
    m_title(createText(resources.titleFont, "BOSS CHEST", 34, { 0.0f, 0.0f }, GOLD)),
    m_hint(createText(resources.font, "", 17, { 0.0f, 0.0f }, sf::Color(200, 205, 212))),
    m_takeButton(resources.titleFont, "TAKE IT", 20, sf::Vector2f(200.0f, 48.0f), sf::Vector2f(), ButtonStyle::MAIN),
    m_openSound(resources.chestOpen)
{
    setTextOutline(m_title, 2.0f);
    centerOrigin(m_title);
}

void ChestScreen::setField(const sf::FloatRect& field) {
    m_field = field;
    sf::Vector2f center = field.getCenter();
    m_title.setPosition(center - sf::Vector2f(0.0f, 235.0f));
    m_hint.setPosition(center - sf::Vector2f(0.0f, 192.0f));
    m_takeButton.setCenter(center + sf::Vector2f(0.0f, 190.0f));
}

void ChestScreen::start(const std::vector<WeaponCard>& cards) {
    m_cards = cards;
    m_cardHovers.assign(cards.size(), Hover());
    m_selected.reset();
    m_isOpen = false;
    m_time = 0.0f;
}

void ChestScreen::update() {
    m_time += FRAME_TIME;
}

sf::Vector2f ChestScreen::chestCenter() const {
    sf::Vector2f center = m_field.getCenter() + sf::Vector2f(0.0f, 30.0f);
    if (!m_isOpen) return center;

    // Коли картки вилетіли, скриня їде вниз за екран
    float part = partOf(m_time, CARDS_START + 0.2f, CARDS_START + 0.9f);
    center.y += part * part * m_field.size.y * 0.8f;
    return center;
}

sf::Vector2f ChestScreen::cardCenter(std::size_t index) const {
    float offset = static_cast<float>(index) - static_cast<float>(m_cards.size() - 1) / 2.0f;
    return m_field.getCenter() + sf::Vector2f(offset * CARD_STEP, 0.0f);
}

float ChestScreen::cardPart(std::size_t index) const {
    if (!m_isOpen) return 0.0f;
    float start = CARDS_START + CARD_DELAY * static_cast<float>(index);
    return slowDown(partOf(m_time, start, start + CARD_FLIGHT));
}

bool ChestScreen::areCardsReady() const {
    return m_isOpen && cardPart(m_cards.size() - 1) >= 1.0f;
}

std::optional<std::size_t> ChestScreen::handleClick(sf::Vector2f mousePos) {
    if (!m_isOpen) {
        sf::FloatRect chest(chestCenter() - CHEST_SIZE / 2.0f, CHEST_SIZE);
        if (chest.contains(mousePos)) {
            m_isOpen = true;
            m_time = 0.0f;
            m_openSound.play();
        }
        return std::nullopt;
    }
    if (!areCardsReady()) return std::nullopt;

    for (std::size_t i = 0; i < m_cards.size(); ++i) {
        if (sf::FloatRect(cardCenter(i) - CARD_SIZE / 2.0f, CARD_SIZE).contains(mousePos)) {
            m_selected = i;
            requestUiSound(UiSound::CLICK);
        }
    }

    // Забирає кнопка, а не клік по картці, щоб не взяти зайве випадково
    if (m_selected && m_takeButton.click(mousePos)) return m_selected;
    return std::nullopt;
}

// --- МАЛЮВАННЯ ---

void ChestScreen::draw(sf::RenderWindow& window, sf::Vector2f mousePos) {
    sf::Sprite plates(m_resources.steelPlates, sf::IntRect({ 0, 0 }, sf::Vector2i(m_field.size) + sf::Vector2i(1, 1)));
    plates.setPosition(m_field.position);
    plates.setColor(sf::Color(150, 152, 160));
    window.draw(plates);

    drawChest(window);
    for (std::size_t i = 0; i < m_cards.size(); ++i) {
        bool isHovered = areCardsReady()
            && sf::FloatRect(cardCenter(i) - CARD_SIZE / 2.0f, CARD_SIZE).contains(mousePos);
        m_cardHovers[i].update(isHovered);
        drawCard(window, i);
    }

    m_hint.setString(m_isOpen ? "Choose one weapon" : "Click to open");
    centerOrigin(m_hint);
    window.draw(m_title);
    if (!m_isOpen || areCardsReady()) window.draw(m_hint);

    if (m_selected) {
        m_takeButton.update(mousePos);
        m_takeButton.draw(window);
    }
}

void ChestScreen::drawChest(sf::RenderWindow& window) const {
    sf::Vector2f center = chestCenter();
    float lift = 0.0f;                      // наскільки піднята кришка: від 0 до 1

    if (m_isOpen) {
        if (m_time < SHAKE_END) {
            center.x += 5.0f * std::sin(m_time * 70.0f);
        }
        lift = slowDown(partOf(m_time, SHAKE_END, LID_END));
    }

    // Світло за скринею: спершу тихо пульсує, а з відкриттям спалахує
    float strength = 0.35f + 0.15f * std::sin(m_time * 3.0f) + lift * 0.5f;
    float radius = 210.0f + 120.0f * lift;
    drawGlow(window, m_resources, center - sf::Vector2f(0.0f, 30.0f * lift), radius, withAlpha(GOLD, strength));

    // Нутро скрині видно в щілині між корпусом і кришкою
    if (lift > 0.0f) {
        sf::RectangleShape inside({ 280.0f, 62.0f * lift });
        inside.setOrigin({ 140.0f, 62.0f * lift });
        inside.setPosition(center + sf::Vector2f(0.0f, -30.0f));
        inside.setFillColor(sf::Color(255, 225, 140));
        window.draw(inside);
    }

    drawSprite(window, m_resources.chestBody, center + sf::Vector2f(0.0f, 35.0f), 1.0f);
    drawSprite(window, m_resources.chestLid, center + sf::Vector2f(0.0f, -66.0f - 60.0f * lift), 1.0f);
}

void ChestScreen::drawCard(sf::RenderWindow& window, std::size_t index) const {
    float part = cardPart(index);
    if (part <= 0.0f) return;

    const WeaponCard& card = m_cards[index];
    bool isSelected = m_selected == index;
    float hover = isSelected ? 1.0f : m_cardHovers[index].get();

    // Картка летить зі скрині на своє місце, росте і розгортається
    sf::Vector2f start = m_field.getCenter() + sf::Vector2f(0.0f, -10.0f);
    sf::Vector2f center = start + (cardCenter(index) - start) * part;
    float scale = (0.2f + 0.8f * part) * (1.0f + 0.05f * hover);
    float flip = std::abs(std::cos((1.0f - part) * 2.0f * PI));

    // Усе на картці малюємо відносно її центру (0, 0), а transform ставить це на місце
    sf::RenderStates states;
    states.transform.translate(center).scale({ scale * std::max(flip, 0.02f), scale });

    sf::RectangleShape plate(CARD_SIZE);
    plate.setOrigin(CARD_SIZE / 2.0f);
    plate.setFillColor(isSelected ? sf::Color(66, 60, 48) : sf::Color(44, 47, 52));
    plate.setOutlineThickness(isSelected ? 5.0f : 3.0f);
    plate.setOutlineColor(isSelected ? GOLD : mixColors(sf::Color(125, 130, 138), sf::Color(200, 205, 212), hover));
    window.draw(plate, states);

    auto drawLine = [&](const std::string& label, unsigned int size, float y, sf::Color color, bool isBold) {
        sf::Text text = createText(isBold ? m_resources.titleFont : m_resources.font, label, size, { 0.0f, y }, color);
        centerOrigin(text);
        window.draw(text, states);
    };

    // Дуло стволом угору: у файлі воно дивиться вниз
    const sf::Texture& texture = m_resources.getTurret(card.weapon, card.version);
    sf::Sprite turret(texture);
    turret.setOrigin(sf::Vector2f(texture.getSize()) / 2.0f);
    turret.setScale({ 0.36f, 0.36f });
    turret.setRotation(sf::degrees(180.0f));
    turret.setPosition({ 0.0f, -48.0f });
    window.draw(turret, states);

    // Стартова версія не має власної назви, тоді пишемо назву дула
    std::string weaponName = getWeaponName(card.weapon);
    std::string versionName = getWeaponVersions(card.weapon)[card.version];
    bool isStandard = card.version == STANDARD;
    drawLine(isStandard ? weaponName : versionName, 20, 26.0f, GOLD, true);
    if (!isStandard) drawLine(weaponName, 13, 48.0f, sf::Color(160, 165, 173), false);

    // Зірочки - як у гаражі. Під час польоту картки їх ще не видно
    if (part >= 1.0f) drawStars(window, center - sf::Vector2f(0.0f, 104.0f * scale), card.version, 8.0f);

    float y = 74.0f;
    for (const auto& line : getWeaponDescription(card.weapon, card.version)) {
        drawLine(line, 13, y, sf::Color(220, 224, 230), false);
        y += 18.0f;
    }
}
