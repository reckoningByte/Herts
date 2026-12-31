#ifndef LOADOUT_PANEL_H
#define LOADOUT_PANEL_H

#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <vector>
#include "loadout.h"
#include "loadout_animation.h"
#include "resources.h"
#include "ui.h"

// Панель вибору танка: дуло, корпус і колір картинками, зверху - готовий танк.
// Сама нічого не зберігає: читає і змінює Loadout, який їй передають
class LoadoutPanel {
private:
    const Resources& m_resources;
    sf::Text m_label;
    sf::Color m_mainColor;              // колір рамки вибраного
    sf::Vector2f m_position;            // лівий верхній кут

    std::vector<Tile> m_weaponTiles;
    std::vector<Tile> m_versionTiles;
    std::vector<Tile> m_hullTiles;
    std::vector<Tile> m_skinTiles;
    LoadoutAnimation m_animation;

    // Де стоїть клітинка з таким номером. Однакова і для кліку, і для малювання
    sf::FloatRect weaponTile(std::size_t index) const;
    sf::FloatRect versionTile(std::size_t index, std::size_t count) const;
    sf::FloatRect hullTile(std::size_t index) const;
    sf::FloatRect skinTile(std::size_t index) const;

    void drawTank(sf::RenderWindow& window, const Loadout& loadout) const;
    void drawVersions(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePos, const Loadout& loadout);
    void drawStat(sf::RenderWindow& window, const std::string& name, float part, float y) const;
    void drawCaption(sf::RenderWindow& window, const std::string& text, float y) const;

public:
    static constexpr float WIDTH = 260.0f;
    static constexpr float HEIGHT = 394.0f;

    LoadoutPanel(const Resources& resources, const std::string& label, sf::Color mainColor);

    void setPosition(sf::Vector2f position);
    void handleClick(sf::Vector2f mousePos, Loadout& loadout) const;
    // Клітинки оживають під мишею. Панель, у якій вибирає хтось інший, миші не отримує
    void draw(sf::RenderWindow& window, std::optional<sf::Vector2f> mousePos, const Loadout& loadout);
};

// Ставить дві панелі симетрично відносно середини екрана (x = 400).
// part - наскільки вони вже заїхали з боків: від 0 до 1
void placePanels(LoadoutPanel& left, LoadoutPanel& right, float part);

#endif // LOADOUT_PANEL_H
