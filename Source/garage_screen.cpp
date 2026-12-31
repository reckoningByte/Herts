#include "garage_screen.h"
#include "config.h"
#include "steel.h"
#include "tank_picture.h"
#include "ui_sound.h"
#include <array>
#include <cmath>

namespace {
    const std::array<HullType, HULL_COUNT> HULLS = { HullType::TURBO, HullType::MEDIUM, HullType::HEAVY };
    const std::size_t VERSION_COUNT = 3;    // рядків у таблиці дул

    // Усі місця - у базових координатах 800x600, тому гараж однаковий на будь-якому екрані
    const sf::Vector2f PREVIEW_POSITION(20.0f, 84.0f);
    const sf::Vector2f PREVIEW_SIZE(240.0f, 492.0f);
    const float PREVIEW_CENTER = PREVIEW_POSITION.x + PREVIEW_SIZE.x / 2.0f;

    const sf::Vector2f GRID_POSITION(282.0f, 110.0f);
    const sf::Vector2f WEAPON_SIZE(92.0f, 90.0f);
    const sf::Vector2f HULL_SIZE(157.0f, 112.0f);
    const float HULLS_Y = 464.0f;
    const float WEAPON_GAP = 9.0f;
    const float GAP = 12.0f;
    const float ROW_GAP = 10.0f;

    const sf::Color ORANGE(255, 170, 70);
    const sf::Color LIGHT(225, 230, 235);
    const sf::Color GRAY(160, 165, 173);
}

GarageScreen::GarageScreen(const Resources& resources)
    : m_resources(resources),
    m_title(createText(resources.titleFont, "GARAGE", 28, { 0.0f, 0.0f }, LIGHT)),
    m_backButton(resources.titleFont, "BACK", 16, sf::Vector2f(104.0f, 36.0f)),
    m_weaponTiles(ALL_WEAPONS.size() * VERSION_COUNT),
    m_hullTiles(HULLS.size()),
    m_skinTiles(resources.skins.size())
{
    setTextOutline(m_title, 2.0f);
    centerOrigin(m_title);
}

void GarageScreen::setField(const sf::FloatRect& field) {
    m_field = field;
    m_backButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));
    m_title.setPosition({ field.getCenter().x, field.position.y + 40.0f });
}

void GarageScreen::update() {
    m_time += FRAME_TIME;
}

sf::FloatRect GarageScreen::weaponTile(std::size_t column, std::size_t version) const {
    sf::Vector2f offset((WEAPON_SIZE.x + WEAPON_GAP) * static_cast<float>(column),
        (WEAPON_SIZE.y + ROW_GAP) * static_cast<float>(version));
    return { GRID_POSITION + offset, WEAPON_SIZE };
}

sf::FloatRect GarageScreen::hullTile(std::size_t index) const {
    float x = GRID_POSITION.x + (HULL_SIZE.x + GAP + 0.5f) * static_cast<float>(index);
    return { { x, HULLS_Y }, HULL_SIZE };
}

sf::FloatRect GarageScreen::skinTile(std::size_t index) const {
    const sf::Vector2f size(62.0f, 28.0f);
    float count = static_cast<float>(m_resources.skins.size());
    float rowWidth = size.x * count + GAP * (count - 1.0f);
    float x = PREVIEW_CENTER - rowWidth / 2.0f + (size.x + GAP) * static_cast<float>(index);
    return { { x, PREVIEW_POSITION.y + PREVIEW_SIZE.y - 46.0f }, size };
}

void GarageScreen::handleClick(sf::Vector2f mousePos, Loadout& loadout) {
    auto isClicked = [&](const sf::FloatRect& tile) {
        if (!tile.contains(mousePos)) return false;
        requestUiSound(UiSound::CLICK);
        return true;
    };

    for (std::size_t column = 0; column < ALL_WEAPONS.size(); ++column) {
        // Клітинки версій, яких ще немає, не натискаються
        std::size_t count = getWeaponVersions(ALL_WEAPONS[column]).size();
        for (std::size_t version = 0; version < count; ++version) {
            if (hasWeaponVersion(ALL_WEAPONS[column], version) && isClicked(weaponTile(column, version))) {
                loadout.weapon = ALL_WEAPONS[column];
                loadout.version = version;
            }
        }
    }
    for (std::size_t i = 0; i < HULLS.size(); ++i) {
        if (isClicked(hullTile(i))) loadout.hull = HULLS[i];
    }
    for (std::size_t i = 0; i < m_resources.skins.size(); ++i) {
        if (isClicked(skinTile(i))) loadout.skin = i;
    }
}

// --- МАЛЮВАННЯ ---

void GarageScreen::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout, int coins) {
    m_animation.update(loadout);
    drawBackground(window);
    drawPreview(window, loadout);
    drawSkins(window, mousePos, loadout);
    drawWeapons(window, mousePos, loadout);
    drawHulls(window, mousePos, loadout);

    float right = m_field.position.x + m_field.size.x;
    drawCoinPlate(window, m_resources, { right - 90.0f, m_field.position.y + 40.0f }, coins);

    window.draw(m_title);
    m_backButton.update(mousePos);
    m_backButton.draw(window);
}

void GarageScreen::drawBackground(sf::RenderWindow& window) const {
    sf::Sprite plates(m_resources.steelPlates, sf::IntRect({ 0, 0 }, sf::Vector2i(m_field.size) + sf::Vector2i(1, 1)));
    plates.setPosition(m_field.position);
    window.draw(plates);

    // Шестерні по краях: на широкому екрані їх добре видно, на вузькому вони ховаються
    const sf::Color shade(80, 83, 90);
    float left = m_field.position.x;
    float right = left + m_field.size.x;
    float bottom = m_field.position.y + m_field.size.y;
    sf::Angle angle = sf::degrees(m_time * 14.0f);
    drawSprite(window, m_resources.gear, { left + 20.0f, bottom - 60.0f }, 0.9f, shade, angle);
    drawSprite(window, m_resources.gear, { right - 10.0f, m_field.position.y + 250.0f }, 0.9f, shade, -angle);
}

// Табличка на ланцюгах: танк на підсвіченому колі, назва дула, опис і характеристики
void GarageScreen::drawPreview(sf::RenderWindow& window, const Loadout& loadout) const {
    drawHangingPlate(window, m_resources, PREVIEW_POSITION + PREVIEW_SIZE / 2.0f, PREVIEW_SIZE,
        m_field.position.y, sf::Color(125, 130, 138));

    sf::Vector2f tank(PREVIEW_CENTER, PREVIEW_POSITION.y + 112.0f);
    sf::CircleShape platform(88.0f);
    platform.setOrigin({ 88.0f, 88.0f });
    platform.setPosition(tank);
    platform.setFillColor(sf::Color(28, 30, 34));
    platform.setOutlineThickness(3.0f);
    platform.setOutlineColor(sf::Color(90, 95, 103));
    window.draw(platform);
    drawGlow(window, m_resources, tank, 120.0f, withAlpha(ORANGE, 0.25f + 0.08f * std::sin(m_time * 2.0f)));

    // Дуло повільно водить стволом, ніби шукає ціль
    drawTankPicture(window, m_resources, loadout, tank, 2.0f * m_animation.getScale(), sf::degrees(28.0f * std::sin(m_time * 0.9f)));

    float y = PREVIEW_POSITION.y + 226.0f;
    drawLabel(window, getWeaponVersions(loadout.weapon)[loadout.version], 22, { PREVIEW_CENTER, y }, ORANGE, true);
    drawLabel(window, getWeaponName(loadout.weapon), 14, { PREVIEW_CENTER, y + 23.0f }, GRAY);
    y += 48.0f;
    for (const auto& line : getWeaponDescription(loadout.weapon, loadout.version)) {
        drawLabel(window, line, 14, { PREVIEW_CENTER, y }, LIGHT);
        y += 18.0f;
    }

    // Довжина смужки - частка від найкращого корпусу
    float statsY = PREVIEW_POSITION.y + 326.0f;
    drawStat(window, "Speed", m_animation.getSpeed(), statsY);
    drawStat(window, "Health", m_animation.getHealth(), statsY + 36.0f);
    drawStat(window, "Nitro", m_animation.getNitro(), statsY + 72.0f);
}

void GarageScreen::drawStat(sf::RenderWindow& window, const std::string& name, float part, float y) const {
    const sf::Vector2f size(200.0f, 8.0f);
    sf::Vector2f position(PREVIEW_CENTER - size.x / 2.0f, y);
    window.draw(createText(m_resources.font, name, 13, position, LIGHT));

    drawStatBar(window, { position + sf::Vector2f(0.0f, 19.0f), size }, part, ORANGE);
}

void GarageScreen::drawWeapons(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) {
    for (std::size_t column = 0; column < ALL_WEAPONS.size(); ++column) {
        WeaponType weapon = ALL_WEAPONS[column];
        const auto& versions = getWeaponVersions(weapon);

        sf::FloatRect first = weaponTile(column, 0);
        drawLabel(window, getWeaponName(weapon), 12, { first.getCenter().x, first.position.y - 14.0f }, LIGHT, true);

        for (std::size_t version = 0; version < VERSION_COUNT; ++version) {
            Tile& state = m_weaponTiles[version * ALL_WEAPONS.size() + column];
            sf::FloatRect tile = weaponTile(column, version);
            sf::Vector2f center = tile.getCenter();

            if (!hasWeaponVersion(weapon, version)) {
                // Лазер унікальний, інших версій у нього не буде
                if (weapon == WeaponType::LASER) break;

                // Цю версію ще не придумали
                drawTile(window, state, tile);
                drawSprite(window, m_resources.lock, center - sf::Vector2f(0.0f, 8.0f), 0.42f, sf::Color(95, 98, 105));
                drawLabel(window, "SOON", 11, { center.x, tile.position.y + tile.size.y - 13.0f }, GRAY);
                continue;
            }

            bool isSelected = loadout.weapon == weapon && loadout.version == version;
            state.update(tile.contains(mousePos), isSelected);
            drawTile(window, state, tile);

            // Дуло лежить стволом праворуч, а під мишею трохи більшає
            drawTurretPicture(window, m_resources, weapon, version, center, 0.31f * state.getScale(), sf::degrees(90.0f));

            drawStars(window, { center.x, tile.position.y + 16.0f }, version, 8.0f);
            drawLabel(window, versions[version], 12, { center.x, tile.position.y + tile.size.y - 14.0f },
                isSelected ? ORANGE : GRAY);
        }
    }
}

void GarageScreen::drawHulls(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) {
    drawLabel(window, "Hull", 14, { hullTile(1).getCenter().x, HULLS_Y - 18.0f }, LIGHT, true);

    for (std::size_t i = 0; i < HULLS.size(); ++i) {
        sf::FloatRect tile = hullTile(i);
        bool isSelected = HULLS[i] == loadout.hull;
        m_hullTiles[i].update(tile.contains(mousePos), isSelected);
        drawTile(window, m_hullTiles[i], tile);

        // Масштаб у всіх однаковий, тому видно, який корпус більший
        drawBodyPicture(window, m_resources, HULLS[i], loadout.skin, tile.getCenter() - sf::Vector2f(0.0f, 9.0f),
            0.31f * m_hullTiles[i].getScale());
        drawLabel(window, getHullStats(HULLS[i]).name, 13, { tile.getCenter().x, tile.position.y + tile.size.y - 12.0f },
            isSelected ? ORANGE : GRAY);
    }
}

void GarageScreen::drawSkins(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) {
    for (std::size_t i = 0; i < m_resources.skins.size(); ++i) {
        sf::FloatRect tile = skinTile(i);
        m_skinTiles[i].update(tile.contains(mousePos), i == loadout.skin);
        drawTile(window, m_skinTiles[i], tile);

        sf::RectangleShape color(tile.size - sf::Vector2f(10.0f, 10.0f));
        color.setPosition(tile.position + sf::Vector2f(5.0f, 5.0f));
        color.setFillColor(m_resources.skins[i].color);
        window.draw(color);
    }
}

void GarageScreen::drawTile(sf::RenderWindow& window, const Tile& tile, const sf::FloatRect& area) const {
    // Вибрана клітинка тихо пульсує світлом
    float light = (0.45f + 0.15f * std::sin(m_time * 3.5f)) * tile.getSelect();
    drawGlow(window, m_resources, area.getCenter(), area.size.x * 0.85f, withAlpha(ORANGE, light));
    tile.draw(window, area, ORANGE);
}

void GarageScreen::drawLabel(sf::RenderWindow& window, const std::string& label, unsigned int size,
    sf::Vector2f center, sf::Color color, bool isBold) const
{
    sf::Text text = createText(isBold ? m_resources.titleFont : m_resources.font, label, size, center, color);
    // По вертикалі центруємо за розміром шрифту, а не за літерами: інакше "Auto" і "Heavy" стояли б на різній висоті
    centerOriginX(text, static_cast<float>(size) * 0.6f);
    window.draw(text);
}
