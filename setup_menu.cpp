#include "setup_menu.h"
#include <string>

namespace {
    struct Skin {
        std::string name;
        std::string path;
    };

    // Щоб додати новий скін, достатньо дописати рядок сюди
    const std::vector<Skin> SKINS = {
        { "Default", "tank_body.png" },
        { "Armor 2", "tank_body2.png" }
    };

    // Порядок такий самий, як у MapType
    const std::vector<std::string> MAP_NAMES = { "Cross", "Bunkers", "Random" };

    const sf::Color INACTIVE_COLOR(60, 60, 60);
    const sf::Color BLUE(0, 150, 200);
    const sf::Color ORANGE(200, 100, 0);

    // Наступний або попередній номер у списку по колу
    std::size_t nextIndex(std::size_t index, std::size_t count) {
        return (index + 1) % count;
    }

    std::size_t prevIndex(std::size_t index, std::size_t count) {
        return (index + count - 1) % count;
    }
}

// --- ПАНЕЛЬ ОДНОГО ГРАВЦЯ ---

PlayerPanel::PlayerPanel(const sf::Font& font, const std::string& label, sf::Color labelColor,
    float skinX, float weaponX, sf::Color mainColor)
    : m_label(createText(font, label, 18, { skinX + 30.0f, 135.0f }, labelColor)),
    m_prevSkin(createArrowButton(font, "<", 18, 30.0f, { skinX, 160.0f }, { 10.0f, 2.0f })),
    m_nextSkin(createArrowButton(font, ">", 18, 30.0f, { skinX + 155.0f, 160.0f }, { 10.0f, 2.0f })),
    m_skinName(createText(font, "Skin: " + SKINS[0].name, 14, { skinX + 40.0f, 166.0f }))
{
    const sf::Vector2f size{ 160.0f, 28.0f };

    m_weaponButtons = {
        { createButton(font, "Classic", 14, size, { weaponX, 200.0f }),
            WeaponType::CLASSIC, mainColor },
        { createButton(font, "Laser", 14, size, { weaponX, 232.0f }),
            WeaponType::LASER, mainColor },
        { createButton(font, "Flamethrower", 12, size, { weaponX, 264.0f }),
            WeaponType::FLAMETHROWER, sf::Color(230, 120, 0) },
        { createButton(font, "Double Barrel", 12, size, { weaponX, 296.0f }),
            WeaponType::DOUBLE, sf::Color(50, 100, 255) }
    };
}

void PlayerPanel::selectSkin(std::size_t index, Tank& tank) {
    m_skinIndex = index;
    tank.setBodySkin(SKINS[index].path);
    m_skinName.setString("Skin: " + SKINS[index].name);
}

void PlayerPanel::handleClick(sf::Vector2f mousePos, Tank& tank) {
    if (m_prevSkin.contains(mousePos)) {
        selectSkin(prevIndex(m_skinIndex, SKINS.size()), tank);
    }
    if (m_nextSkin.contains(mousePos)) {
        selectSkin(nextIndex(m_skinIndex, SKINS.size()), tank);
    }

    for (const auto& item : m_weaponButtons) {
        if (item.button.contains(mousePos)) {
            tank.setWeapon(item.weapon);
        }
    }
}

void PlayerPanel::draw(sf::RenderWindow& window, const Tank& tank) {
    window.draw(m_label);
    m_prevSkin.draw(window);
    m_nextSkin.draw(window);
    window.draw(m_skinName);

    for (auto& item : m_weaponButtons) {
        bool isSelected = tank.getWeapon() == item.weapon;
        item.button.shape.setFillColor(isSelected ? item.activeColor : INACTIVE_COLOR);
        item.button.draw(window);
    }
}

// --- ЕКРАН НАЛАШТУВАНЬ ---

SetupMenu::SetupMenu(const sf::Font& font)
    : m_title(createText(font, "CUSTOMIZATION & SETTINGS", 24, { 400.0f, 20.0f }, sf::Color::Yellow)),
    m_modeLabel(createText(font, "GAME MODE", 18, { 400.0f, 60.0f }, sf::Color::Cyan)),
    m_pvpButton(createButton(font, "2 Players", 16, { 160.0f, 35.0f }, { 230.0f, 90.0f })),
    m_botButton(createButton(font, "VS Bot", 16, { 160.0f, 35.0f }, { 410.0f, 90.0f })),
    m_panel1(font, "PLAYER 1", sf::Color::Cyan, 90.0f, 120.0f, BLUE),
    m_panel2(font, "PLAYER 2", sf::Color::Red, 500.0f, 500.0f, ORANGE),
    m_mapLabel(createText(font, "MAP SELECTION", 18, { 400.0f, 335.0f }, sf::Color::Green)),
    m_prevMap(createArrowButton(font, "<", 20, 35.0f, { 290.0f, 365.0f }, { 11.0f, 3.0f })),
    m_nextMap(createArrowButton(font, ">", 20, 35.0f, { 475.0f, 365.0f }, { 12.0f, 3.0f })),
    m_mapName(createText(font, "", 18, { 400.0f, 372.0f })),
    m_battleButton(createCenteredButton(font, "BATTLE!", 24, { 220.0f, 45.0f }, { 400.0f, 435.0f }, 3.0f))
{
    m_title.setStyle(sf::Text::Bold);
    centerOriginX(m_title, m_title.getLocalBounds().position.y);
    centerOriginX(m_modeLabel);
    centerOriginX(m_mapLabel);
    selectMap(0);
}

void SetupMenu::selectMode(GameMode mode) {
    m_gameMode = mode;
    m_panel2.setLabel(mode == GameMode::VS_BOT ? "BOT (AI)" : "PLAYER 2");
}

void SetupMenu::selectMap(std::size_t index) {
    m_mapIndex = index;
    m_mapName.setString("Map: " + MAP_NAMES[index]);
    centerOriginX(m_mapName);
}

bool SetupMenu::handleClick(sf::Vector2f mousePos, Tank& player1, Tank& player2) {
    if (m_pvpButton.contains(mousePos)) {
        selectMode(GameMode::TWO_PLAYERS);
    }
    else if (m_botButton.contains(mousePos)) {
        selectMode(GameMode::VS_BOT);
    }

    m_panel1.handleClick(mousePos, player1);
    m_panel2.handleClick(mousePos, player2);

    if (m_prevMap.contains(mousePos)) {
        selectMap(prevIndex(m_mapIndex, MAP_NAMES.size()));
    }
    if (m_nextMap.contains(mousePos)) {
        selectMap(nextIndex(m_mapIndex, MAP_NAMES.size()));
    }

    return m_battleButton.contains(mousePos);
}

void SetupMenu::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Tank& player1, const Tank& player2) {
    window.draw(m_title);

    window.draw(m_modeLabel);
    m_pvpButton.shape.setFillColor(m_gameMode == GameMode::TWO_PLAYERS ? BLUE : INACTIVE_COLOR);
    m_botButton.shape.setFillColor(m_gameMode == GameMode::VS_BOT ? BLUE : INACTIVE_COLOR);
    m_pvpButton.draw(window);
    m_botButton.draw(window);

    m_panel1.draw(window, player1);
    m_panel2.draw(window, player2);

    window.draw(m_mapLabel);
    m_prevMap.draw(window);
    m_nextMap.draw(window);
    window.draw(m_mapName);

    m_battleButton.updateHover(mousePos, sf::Color(200, 50, 50), sf::Color(230, 70, 70));
    m_battleButton.draw(window);
}
