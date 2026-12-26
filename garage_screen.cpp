#include "garage_screen.h"
#include "config.h"
#include "steel.h"
#include "tank_picture.h"
#include <array>
#include <cmath>

namespace {
    const std::array<WeaponType, 4> WEAPONS = {
        WeaponType::CLASSIC, WeaponType::DOUBLE, WeaponType::FLAMETHROWER, WeaponType::LASER
    };
    const std::array<HullType, HULL_COUNT> HULLS = { HullType::TURBO, HullType::MEDIUM, HullType::HEAVY };
    const std::size_t VERSION_COUNT = 3;    // рядків у таблиці дул

    // Усі місця - у базових координатах 800x600, тому гараж однаковий на будь-якому екрані
    const sf::Vector2f PREVIEW_POSITION(20.0f, 84.0f);
    const sf::Vector2f PREVIEW_SIZE(240.0f, 492.0f);
    const float PREVIEW_CENTER = PREVIEW_POSITION.x + PREVIEW_SIZE.x / 2.0f;

    const sf::Vector2f GRID_POSITION(282.0f, 110.0f);
    const sf::Vector2f WEAPON_SIZE(116.0f, 90.0f);
    const sf::Vector2f HULL_SIZE(157.0f, 112.0f);
    const float HULLS_Y = 464.0f;
    const float GAP = 12.0f;
    const float ROW_GAP = 10.0f;

    const sf::Color ORANGE(255, 170, 70);
    const sf::Color LIGHT(225, 230, 235);
    const sf::Color GRAY(160, 165, 173);
}

GarageScreen::GarageScreen(const Resources& resources)
    : m_resources(resources),
    m_title(createText(resources.font, "GARAGE", 28, { 0.0f, 0.0f }, LIGHT)),
    m_backButton(createCenteredButton(resources.font, "BACK", 16, { 100.0f, 34.0f }, { 0.0f, 0.0f }, 2.0f))
{
    m_title.setStyle(sf::Text::Bold);
    m_title.setOutlineThickness(2.0f);
    m_title.setOutlineColor(sf::Color::Black);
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
    sf::Vector2f offset((WEAPON_SIZE.x + GAP) * static_cast<float>(column),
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

void GarageScreen::handleClick(sf::Vector2f mousePos, Loadout& loadout) const {
    for (std::size_t column = 0; column < WEAPONS.size(); ++column) {
        // Клітинки версій, яких ще немає, не натискаються
        std::size_t count = getWeaponVersions(WEAPONS[column]).size();
        for (std::size_t version = 0; version < count; ++version) {
            if (weaponTile(column, version).contains(mousePos)) {
                loadout.weapon = WEAPONS[column];
                loadout.version = version;
            }
        }
    }
    for (std::size_t i = 0; i < HULLS.size(); ++i) {
        if (hullTile(i).contains(mousePos)) loadout.hull = HULLS[i];
    }
    for (std::size_t i = 0; i < m_resources.skins.size(); ++i) {
        if (skinTile(i).contains(mousePos)) loadout.skin = i;
    }
}

// --- МАЛЮВАННЯ ---

void GarageScreen::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout, int coins) {
    drawBackground(window);
    drawPreview(window, loadout);
    drawSkins(window, loadout);
    drawWeapons(window, mousePos, loadout);
    drawHulls(window, mousePos, loadout);

    float right = m_field.position.x + m_field.size.x;
    drawCoinPlate(window, m_resources, { right - 90.0f, m_field.position.y + 40.0f }, coins);

    window.draw(m_title);
    m_backButton.updateHover(mousePos, sf::Color(70, 74, 80), sf::Color(110, 115, 122));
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
    drawTankPicture(window, m_resources, loadout, tank, 2.0f, sf::degrees(28.0f * std::sin(m_time * 0.9f)));

    float y = PREVIEW_POSITION.y + 226.0f;
    drawLabel(window, getWeaponVersions(loadout.weapon)[loadout.version], 22, { PREVIEW_CENTER, y }, ORANGE, true);
    drawLabel(window, getWeaponName(loadout.weapon), 14, { PREVIEW_CENTER, y + 23.0f }, GRAY);
    y += 48.0f;
    for (const auto& line : getWeaponDescription(loadout.weapon, loadout.version)) {
        drawLabel(window, line, 14, { PREVIEW_CENTER, y }, LIGHT);
        y += 18.0f;
    }

    // Довжина смужки - частка від найкращого корпусу
    const HullStats& stats = getHullStats(loadout.hull);
    float statsY = PREVIEW_POSITION.y + 326.0f;
    drawStat(window, "Speed", stats.speed / getHullStats(HullType::TURBO).speed, statsY);
    drawStat(window, "Health", stats.maxHp / getHullStats(HullType::HEAVY).maxHp, statsY + 36.0f);
    drawStat(window, "Nitro", stats.maxNitro / getHullStats(HullType::TURBO).maxNitro, statsY + 72.0f);
}

void GarageScreen::drawStat(sf::RenderWindow& window, const std::string& name, float part, float y) const {
    const sf::Vector2f size(200.0f, 8.0f);
    sf::Vector2f position(PREVIEW_CENTER - size.x / 2.0f, y);
    window.draw(createText(m_resources.font, name, 13, position, LIGHT));

    sf::RectangleShape bar(size);
    bar.setPosition(position + sf::Vector2f(0.0f, 19.0f));
    bar.setFillColor(sf::Color(22, 24, 27));
    window.draw(bar);

    bar.setSize({ size.x * part, size.y });
    bar.setFillColor(ORANGE);
    window.draw(bar);
}

void GarageScreen::drawWeapons(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) const {
    for (std::size_t column = 0; column < WEAPONS.size(); ++column) {
        WeaponType weapon = WEAPONS[column];
        const auto& versions = getWeaponVersions(weapon);

        sf::FloatRect first = weaponTile(column, 0);
        drawLabel(window, getWeaponName(weapon), 14, { first.getCenter().x, first.position.y - 14.0f }, LIGHT, true);

        for (std::size_t version = 0; version < VERSION_COUNT; ++version) {
            sf::FloatRect tile = weaponTile(column, version);
            sf::Vector2f center = tile.getCenter();

            if (version >= versions.size()) {
                // Цю версію ще не придумали
                drawTile(window, tile, false, false);
                drawSprite(window, m_resources.lock, center - sf::Vector2f(0.0f, 8.0f), 0.42f, sf::Color(95, 98, 105));
                drawLabel(window, "SOON", 11, { center.x, tile.position.y + tile.size.y - 13.0f }, GRAY);
                continue;
            }

            bool isSelected = loadout.weapon == weapon && loadout.version == version;
            bool isHovered = tile.contains(mousePos);
            drawTile(window, tile, isSelected, isHovered);

            // Дуло лежить стволом праворуч, а під мишею трохи більшає
            float scale = isHovered ? 0.4f : 0.36f;
            drawTurretPicture(window, m_resources, weapon, center, scale, sf::degrees(90.0f));

            drawStars(window, { center.x, tile.position.y + 16.0f }, version, 8.0f);
            drawLabel(window, versions[version], 12, { center.x, tile.position.y + tile.size.y - 14.0f },
                isSelected ? ORANGE : GRAY);
        }
    }
}

void GarageScreen::drawHulls(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) const {
    drawLabel(window, "Hull", 14, { hullTile(1).getCenter().x, HULLS_Y - 18.0f }, LIGHT, true);

    for (std::size_t i = 0; i < HULLS.size(); ++i) {
        sf::FloatRect tile = hullTile(i);
        bool isSelected = HULLS[i] == loadout.hull;
        bool isHovered = tile.contains(mousePos);
        drawTile(window, tile, isSelected, isHovered);

        // Масштаб у всіх однаковий, тому видно, який корпус більший
        drawBodyPicture(window, m_resources, HULLS[i], loadout.skin, tile.getCenter() - sf::Vector2f(0.0f, 9.0f),
            isHovered ? 0.34f : 0.31f);
        drawLabel(window, getHullStats(HULLS[i]).name, 13, { tile.getCenter().x, tile.position.y + tile.size.y - 12.0f },
            isSelected ? ORANGE : GRAY);
    }
}

void GarageScreen::drawSkins(sf::RenderWindow& window, const Loadout& loadout) const {
    for (std::size_t i = 0; i < m_resources.skins.size(); ++i) {
        sf::FloatRect tile = skinTile(i);
        drawTile(window, tile, i == loadout.skin, false);

        sf::RectangleShape color(tile.size - sf::Vector2f(10.0f, 10.0f));
        color.setPosition(tile.position + sf::Vector2f(5.0f, 5.0f));
        color.setFillColor(m_resources.skins[i].color);
        window.draw(color);
    }
}

void GarageScreen::drawTile(sf::RenderWindow& window, const sf::FloatRect& tile, bool isSelected, bool isHovered) const {
    if (isSelected) {
        drawGlow(window, m_resources, tile.getCenter(), tile.size.x * 0.85f,
            withAlpha(ORANGE, 0.45f + 0.15f * std::sin(m_time * 3.5f)));
    }

    sf::RectangleShape shape(tile.size);
    shape.setPosition(tile.position);
    shape.setFillColor(isSelected ? sf::Color(66, 62, 56) : isHovered ? sf::Color(58, 62, 69) : sf::Color(40, 43, 48));
    shape.setOutlineThickness(isSelected ? 3.0f : 2.0f);
    shape.setOutlineColor(isSelected ? ORANGE : isHovered ? sf::Color(170, 176, 184) : sf::Color(92, 97, 105));
    window.draw(shape);
}

void GarageScreen::drawLabel(sf::RenderWindow& window, const std::string& label, unsigned int size,
    sf::Vector2f center, sf::Color color, bool isBold) const
{
    sf::Text text = createText(m_resources.font, label, size, center, color);
    if (isBold) text.setStyle(sf::Text::Bold);
    // По вертикалі центруємо за розміром шрифту, а не за літерами: інакше "Auto" і "Heavy" стояли б на різній висоті
    centerOriginX(text, static_cast<float>(size) * 0.6f);
    window.draw(text);
}
