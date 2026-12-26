#ifndef LOADOUT_PANEL_H
#define LOADOUT_PANEL_H

#include <SFML/Graphics.hpp>
#include <string>
#include "loadout.h"
#include "resources.h"

// Панель вибору танка: дуло, корпус і колір картинками, зверху - готовий танк.
// Сама нічого не зберігає: читає і змінює Loadout, який їй передають
class LoadoutPanel {
private:
    const Resources& m_resources;
    sf::Text m_label;
    sf::Color m_mainColor;              // колір рамки вибраного
    sf::Vector2f m_position;            // лівий верхній кут

    // Де стоїть клітинка з таким номером. Однакова і для кліку, і для малювання
    sf::FloatRect weaponTile(std::size_t index) const;
    sf::FloatRect versionTile(std::size_t index, std::size_t count) const;
    sf::FloatRect hullTile(std::size_t index) const;
    sf::FloatRect skinTile(std::size_t index) const;

    void drawTile(sf::RenderWindow& window, const sf::FloatRect& tile, bool isSelected) const;
    void drawTexture(sf::RenderWindow& window, const sf::Texture& texture, sf::Vector2f center, float scale) const;
    void drawTank(sf::RenderWindow& window, const Loadout& loadout) const;
    void drawVersions(sf::RenderWindow& window, const Loadout& loadout) const;
    void drawStat(sf::RenderWindow& window, const std::string& name, float part, float y) const;
    void drawCaption(sf::RenderWindow& window, const std::string& text, float y) const;

public:
    static constexpr float WIDTH = 260.0f;
    static constexpr float HEIGHT = 394.0f;

    LoadoutPanel(const Resources& resources, const std::string& label, sf::Color mainColor);

    void setPosition(sf::Vector2f position);
    void handleClick(sf::Vector2f mousePos, Loadout& loadout) const;
    void draw(sf::RenderWindow& window, const Loadout& loadout) const;
};

#endif // LOADOUT_PANEL_H
