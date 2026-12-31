#include "loadout_panel.h"
#include "steel.h"
#include "tank_picture.h"
#include "ui_sound.h"
#include <array>

namespace {
    // Порядок клітинок на панелі
    const std::array<HullType, HULL_COUNT> HULLS = { HullType::TURBO, HullType::MEDIUM, HullType::HEAVY };

    const std::size_t MAX_VERSIONS = 3; // більше версій немає в жодного дула

    const float GAP = 8.0f;             // відстань між клітинками
    const float PADDING = 12.0f;        // відступ від краю панелі
    const float PREVIEW_ZOOM = 1.2f;    // у скільки разів танк на панелі більший, ніж у бою

    // Прямокутник клітинки в ряду, де count клітинок ділять ширину панелі порівну
    sf::FloatRect rowTile(sf::Vector2f panel, std::size_t index, std::size_t count, float y, float height) {
        float rowWidth = LoadoutPanel::WIDTH - PADDING * 2.0f;
        float width = (rowWidth - GAP * static_cast<float>(count - 1)) / static_cast<float>(count);
        float x = PADDING + (width + GAP) * static_cast<float>(index);
        return { panel + sf::Vector2f(x, y), { width, height } };
    }
}

LoadoutPanel::LoadoutPanel(const Resources& resources, const std::string& label, sf::Color mainColor)
    : m_resources(resources),
    m_label(createText(resources.titleFont, label, 18, { 0.0f, 0.0f }, mainColor)),
    m_mainColor(mainColor),
    m_weaponTiles(ALL_WEAPONS.size()),
    m_versionTiles(MAX_VERSIONS),
    m_hullTiles(HULLS.size()),
    m_skinTiles(resources.skins.size())
{
}

void LoadoutPanel::setPosition(sf::Vector2f position) {
    m_position = position;
    m_label.setPosition(position + sf::Vector2f(PADDING, 8.0f));
}

sf::FloatRect LoadoutPanel::weaponTile(std::size_t index) const {
    return rowTile(m_position, index, ALL_WEAPONS.size(), 162.0f, 70.0f);
}

// Скільки версій у дула, на стільки клітинок ділиться ряд
sf::FloatRect LoadoutPanel::versionTile(std::size_t index, std::size_t count) const {
    return rowTile(m_position, index, count, 238.0f, 24.0f);
}

sf::FloatRect LoadoutPanel::hullTile(std::size_t index) const {
    return rowTile(m_position, index, HULLS.size(), 290.0f, 60.0f);
}

sf::FloatRect LoadoutPanel::skinTile(std::size_t index) const {
    return rowTile(m_position, index, m_resources.skins.size(), 360.0f, 22.0f);
}

void LoadoutPanel::handleClick(sf::Vector2f mousePos, Loadout& loadout) const {
    auto isClicked = [&](const sf::FloatRect& tile) {
        if (!tile.contains(mousePos)) return false;
        requestUiSound(UiSound::CLICK);
        return true;
    };

    for (std::size_t i = 0; i < ALL_WEAPONS.size(); ++i) {
        if (isClicked(weaponTile(i)) && loadout.weapon != ALL_WEAPONS[i]) {
            loadout.weapon = ALL_WEAPONS[i];
            loadout.version = STANDARD;     // у нового дула свої версії
        }
    }
    const std::size_t versionCount = getWeaponVersions(loadout.weapon).size();
    for (std::size_t i = 0; i < versionCount; ++i) {
        if (hasWeaponVersion(loadout.weapon, i) && isClicked(versionTile(i, versionCount))) loadout.version = i;
    }
    for (std::size_t i = 0; i < HULLS.size(); ++i) {
        if (isClicked(hullTile(i))) loadout.hull = HULLS[i];
    }
    for (std::size_t i = 0; i < m_resources.skins.size(); ++i) {
        if (isClicked(skinTile(i))) loadout.skin = i;
    }
}

// --- МАЛЮВАННЯ ---

void LoadoutPanel::draw(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePos, const Loadout& loadout) {
    m_animation.update(loadout);
    drawPanel(window, { m_position, { WIDTH, HEIGHT } }, m_mainColor);
    window.draw(m_label);

    drawTank(window, loadout);

    drawCaption(window, "Weapon: " + getWeaponName(loadout.weapon)
        + (loadout.version == STANDARD ? "" : " " + getWeaponVersions(loadout.weapon)[loadout.version]), 142.0f);
    for (std::size_t i = 0; i < ALL_WEAPONS.size(); ++i) {
        sf::FloatRect area = weaponTile(i);
        m_weaponTiles[i].update(mousePos && area.contains(*mousePos), ALL_WEAPONS[i] == loadout.weapon);
        m_weaponTiles[i].draw(window, area, m_mainColor);
        drawTurretPicture(window, m_resources, ALL_WEAPONS[i], STANDARD, area.getCenter(), 0.24f * m_weaponTiles[i].getScale());
    }

    drawVersions(window, mousePos, loadout);

    drawCaption(window, "Hull: " + getHullStats(loadout.hull).name, 270.0f);
    for (std::size_t i = 0; i < HULLS.size(); ++i) {
        sf::FloatRect area = hullTile(i);
        m_hullTiles[i].update(mousePos && area.contains(*mousePos), HULLS[i] == loadout.hull);
        m_hullTiles[i].draw(window, area, m_mainColor);
        // Масштаб у всіх однаковий, тому видно, який корпус більший
        drawBodyPicture(window, m_resources, HULLS[i], loadout.skin, area.getCenter(), 0.2f * m_hullTiles[i].getScale());
    }

    for (std::size_t i = 0; i < m_resources.skins.size(); ++i) {
        sf::FloatRect area = skinTile(i);
        m_skinTiles[i].update(mousePos && area.contains(*mousePos), i == loadout.skin);
        m_skinTiles[i].draw(window, area, m_mainColor);

        sf::RectangleShape color(area.size - sf::Vector2f(12.0f, 10.0f));
        color.setPosition(area.position + sf::Vector2f(6.0f, 5.0f));
        color.setFillColor(m_resources.skins[i].color);
        window.draw(color);
    }
}

void LoadoutPanel::drawVersions(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePos, const Loadout& loadout) {
    const std::size_t count = getWeaponVersions(loadout.weapon).size();
    for (std::size_t i = 0; i < count; ++i) {
        sf::FloatRect area = versionTile(i, count);
        bool isReady = hasWeaponVersion(loadout.weapon, i);
        m_versionTiles[i].update(isReady && mousePos && area.contains(*mousePos), i == loadout.version);
        m_versionTiles[i].draw(window, area, m_mainColor);
        if (!isReady) {
            drawSprite(window, m_resources.lock, area.getCenter(), 0.2f, sf::Color(95, 98, 105));
            continue;
        }

        // Те саме дуло, а праворуч зірочки: одна або дві
        sf::Vector2f center = area.getCenter();
        float shift = 7.0f * static_cast<float>(i);
        drawTurretPicture(window, m_resources, loadout.weapon, i, center - sf::Vector2f(shift, 0.0f), 0.15f, sf::degrees(90.0f));
        drawStars(window, center + sf::Vector2f(24.0f, 0.0f), i, 5.0f);
    }
}

// Зібраний танк і його характеристики
void LoadoutPanel::drawTank(sf::RenderWindow& window, const Loadout& loadout) const {
    sf::Vector2f center = m_position + sf::Vector2f(62.0f, 84.0f);
    drawTankPicture(window, m_resources, loadout, center, PREVIEW_ZOOM * m_animation.getScale());

    // Довжина смужки - частка від найкращого корпусу
    drawStat(window, "Speed", m_animation.getSpeed(), 44.0f);
    drawStat(window, "Health", m_animation.getHealth(), 76.0f);
    drawStat(window, "Nitro", m_animation.getNitro(), 108.0f);
}

void LoadoutPanel::drawStat(sf::RenderWindow& window, const std::string& name, float part, float y) const {
    sf::Vector2f position = m_position + sf::Vector2f(124.0f, y);
    window.draw(createText(m_resources.font, name, 12, position));

    drawStatBar(window, { position + sf::Vector2f(0.0f, 17.0f), { 124.0f, 6.0f } }, part, m_mainColor);
}

void LoadoutPanel::drawCaption(sf::RenderWindow& window, const std::string& text, float y) const {
    window.draw(createText(m_resources.font, text, 13, m_position + sf::Vector2f(PADDING, y)));
}

void placePanels(LoadoutPanel& left, LoadoutPanel& right, float part) {
    const float y = 64.0f;
    float shift = 500.0f * (1.0f - part);
    left.setPosition({ 385.0f - LoadoutPanel::WIDTH - shift, y });
    right.setPosition({ 415.0f + shift, y });
}
