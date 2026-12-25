#ifndef SETUP_MENU_H
#define SETUP_MENU_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include <vector>
#include "map.h"
#include "resources.h"
#include "tank.h"
#include "ui.h"

// Режими гри
enum class GameMode {
    TWO_PLAYERS,
    VS_BOT
};

// Кнопка зброї: яку зброю вмикає і яким кольором світиться, коли вибрана
struct WeaponButton {
    Button button;
    WeaponType weapon;
    sf::Color activeColor;
};

// Налаштування одного гравця: скін і зброя.
// Обидва гравці мають однакову панель, відрізняються лише координати й кольори
class PlayerPanel {
private:
    const std::vector<Skin>& m_skins;
    sf::Text m_label;
    Button m_prevSkin;
    Button m_nextSkin;
    sf::Text m_skinName;
    std::vector<WeaponButton> m_weaponButtons;
    std::size_t m_skinIndex = 0;

    void selectSkin(std::size_t index, Tank& tank);

public:
    // skinX - ліва межа рядка зі скіном, weaponX - ліва межа кнопок зброї,
    // mainColor - колір вибраних кнопок Classic і Laser
    PlayerPanel(const Resources& resources, const std::string& label, sf::Color labelColor,
        float skinX, float weaponX, sf::Color mainColor);

    void setLabel(const std::string& label) { m_label.setString(label); }
    void handleClick(sf::Vector2f mousePos, Tank& tank);
    void draw(sf::RenderWindow& window, const Tank& tank);
};

// Екран налаштувань перед боєм: режим, скіни, зброя, карта
class SetupMenu {
private:
    sf::Text m_title;

    sf::Text m_modeLabel;
    Button m_pvpButton;
    Button m_botButton;
    GameMode m_gameMode = GameMode::TWO_PLAYERS;

    PlayerPanel m_panel1;
    PlayerPanel m_panel2;

    sf::Text m_mapLabel;
    Button m_prevMap;
    Button m_nextMap;
    sf::Text m_mapName;
    std::size_t m_mapIndex = 0;

    Button m_battleButton;

    void selectMode(GameMode mode);
    void selectMap(std::size_t index);

public:
    explicit SetupMenu(const Resources& resources);

    // Повертає true, якщо натиснуто BATTLE!
    bool handleClick(sf::Vector2f mousePos, Tank& player1, Tank& player2);
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Tank& player1, const Tank& player2);

    GameMode getGameMode() const { return m_gameMode; }
    MapType getMap() const { return static_cast<MapType>(m_mapIndex); }
};

#endif // SETUP_MENU_H
