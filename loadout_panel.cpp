#include "loadout_panel.h"
#include "ui.h"
#include <array>

namespace {
    // Порядок клітинок на панелі
    const std::array<WeaponType, 4> WEAPONS = {
        WeaponType::CLASSIC, WeaponType::DOUBLE, WeaponType::FLAMETHROWER, WeaponType::LASER
    };
    const std::array<HullType, HULL_COUNT> HULLS = { HullType::TURBO, HullType::MEDIUM, HullType::HEAVY };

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
    m_label(createText(resources.font, label, 18, { 0.0f, 0.0f }, mainColor)),
    m_mainColor(mainColor)
{
    m_label.setStyle(sf::Text::Bold);
}

void LoadoutPanel::setPosition(sf::Vector2f position) {
    m_position = position;
    m_label.setPosition(position + sf::Vector2f(PADDING, 8.0f));
}

sf::FloatRect LoadoutPanel::weaponTile(std::size_t index) const {
    return rowTile(m_position, index, WEAPONS.size(), 162.0f, 70.0f);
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
    for (std::size_t i = 0; i < WEAPONS.size(); ++i) {
        if (weaponTile(i).contains(mousePos) && loadout.weapon != WEAPONS[i]) {
            loadout.weapon = WEAPONS[i];
            loadout.version = STANDARD;     // у нового дула свої версії
        }
    }
    const std::size_t versionCount = getWeaponVersions(loadout.weapon).size();
    for (std::size_t i = 0; i < versionCount; ++i) {
        if (versionTile(i, versionCount).contains(mousePos)) loadout.version = i;
    }
    for (std::size_t i = 0; i < HULLS.size(); ++i) {
        if (hullTile(i).contains(mousePos)) loadout.hull = HULLS[i];
    }
    for (std::size_t i = 0; i < m_resources.skins.size(); ++i) {
        if (skinTile(i).contains(mousePos)) loadout.skin = i;
    }
}

// --- МАЛЮВАННЯ ---

void LoadoutPanel::draw(sf::RenderWindow& window, const Loadout& loadout) const {
    sf::RectangleShape background({ WIDTH, HEIGHT });
    background.setPosition(m_position);
    background.setFillColor(sf::Color(42, 42, 46));
    background.setOutlineThickness(2.0f);
    background.setOutlineColor(sf::Color(90, 90, 95));
    window.draw(background);
    window.draw(m_label);

    drawTank(window, loadout);

    drawCaption(window, "Weapon: " + getWeaponName(loadout.weapon), 142.0f);
    for (std::size_t i = 0; i < WEAPONS.size(); ++i) {
        sf::FloatRect tile = weaponTile(i);
        drawTile(window, tile, WEAPONS[i] == loadout.weapon);
        drawTexture(window, m_resources.getTurret(WEAPONS[i]), tile.getCenter(), 0.24f);
    }

    drawVersions(window, loadout);

    drawCaption(window, "Hull: " + getHullStats(loadout.hull).name, 270.0f);
    for (std::size_t i = 0; i < HULLS.size(); ++i) {
        sf::FloatRect tile = hullTile(i);
        drawTile(window, tile, HULLS[i] == loadout.hull);
        // Масштаб у всіх однаковий, тому видно, який корпус більший
        drawTexture(window, m_resources.getBody(HULLS[i], loadout.skin), tile.getCenter(), 0.2f);
    }

    for (std::size_t i = 0; i < m_resources.skins.size(); ++i) {
        sf::FloatRect tile = skinTile(i);
        drawTile(window, tile, i == loadout.skin);

        sf::RectangleShape color(tile.size - sf::Vector2f(8.0f, 8.0f));
        color.setPosition(tile.position + sf::Vector2f(4.0f, 4.0f));
        color.setFillColor(m_resources.skins[i].color);
        window.draw(color);
    }
}

void LoadoutPanel::drawVersions(sf::RenderWindow& window, const Loadout& loadout) const {
    const auto& names = getWeaponVersions(loadout.weapon);
    for (std::size_t i = 0; i < names.size(); ++i) {
        sf::FloatRect tile = versionTile(i, names.size());
        drawTile(window, tile, i == loadout.version);

        sf::Text name = createText(m_resources.font, names[i], 12, tile.getCenter());
        centerOrigin(name);
        window.draw(name);
    }
}

// Зібраний танк і його характеристики
void LoadoutPanel::drawTank(sf::RenderWindow& window, const Loadout& loadout) const {
    sf::Vector2f center = m_position + sf::Vector2f(62.0f, 84.0f);
    const HullStats& stats = getHullStats(loadout.hull);

    // У грі масштаб корпусу 0.3. Тут усе в PREVIEW_ZOOM разів більше
    drawTexture(window, m_resources.getBody(loadout.hull, loadout.skin), center, 0.3f * PREVIEW_ZOOM);

    // Вежа обертається навколо своєї осі (чверть висоти), а не навколо центру картинки
    const sf::Texture& texture = m_resources.getTurret(loadout.weapon);
    sf::Sprite turret(texture);
    sf::Vector2f size(texture.getSize());
    turret.setOrigin({ size.x / 2.0f, size.y * 0.25f });
    turret.setScale(sf::Vector2f(1.0f, 1.0f) * stats.turretScale * PREVIEW_ZOOM);
    turret.setRotation(sf::degrees(180.0f));
    turret.setPosition(center);
    window.draw(turret);

    // Довжина смужки - частка від найкращого корпусу
    drawStat(window, "Speed", stats.speed / getHullStats(HullType::TURBO).speed, 44.0f);
    drawStat(window, "Health", stats.maxHp / getHullStats(HullType::HEAVY).maxHp, 76.0f);
    drawStat(window, "Nitro", stats.maxNitro / getHullStats(HullType::TURBO).maxNitro, 108.0f);
}

void LoadoutPanel::drawStat(sf::RenderWindow& window, const std::string& name, float part, float y) const {
    sf::Vector2f position = m_position + sf::Vector2f(124.0f, y);
    window.draw(createText(m_resources.font, name, 12, position));

    const sf::Vector2f size{ 124.0f, 6.0f };
    sf::RectangleShape bar(size);
    bar.setPosition(position + sf::Vector2f(0.0f, 17.0f));
    bar.setFillColor(sf::Color(70, 70, 75));
    window.draw(bar);

    bar.setSize({ size.x * part, size.y });
    bar.setFillColor(m_mainColor);
    window.draw(bar);
}

void LoadoutPanel::drawCaption(sf::RenderWindow& window, const std::string& text, float y) const {
    window.draw(createText(m_resources.font, text, 13, m_position + sf::Vector2f(PADDING, y)));
}

void LoadoutPanel::drawTile(sf::RenderWindow& window, const sf::FloatRect& tile, bool isSelected) const {
    sf::RectangleShape shape(tile.size);
    shape.setPosition(tile.position);
    shape.setFillColor(isSelected ? sf::Color(85, 90, 100) : sf::Color(62, 62, 68));
    shape.setOutlineThickness(isSelected ? 2.0f : 1.0f);
    shape.setOutlineColor(isSelected ? m_mainColor : sf::Color(100, 100, 105));
    window.draw(shape);
}

// Картинка по центру, розвернута вгору: у файлах танки й дула дивляться вниз
void LoadoutPanel::drawTexture(sf::RenderWindow& window, const sf::Texture& texture, sf::Vector2f center, float scale) const {
    sf::Sprite sprite(texture);
    sprite.setOrigin(sf::Vector2f(texture.getSize()) / 2.0f);
    sprite.setScale({ scale, scale });
    sprite.setRotation(sf::degrees(180.0f));
    sprite.setPosition(center);
    window.draw(sprite);
}
