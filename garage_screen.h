#ifndef GARAGE_SCREEN_H
#define GARAGE_SCREEN_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include "loadout.h"
#include "resources.h"
#include "ui.h"

// Гараж: тут гравець збирає свій танк.
// Ліворуч готовий танк і його характеристики, праворуч усі дула й корпуси.
// Дула стоять таблицею: стовпчик - вид дула, рядок - версія
class GarageScreen {
private:
    const Resources& m_resources;
    sf::Text m_title;
    Button m_backButton;
    sf::FloatRect m_field;
    float m_time = 0.0f;                // для анімацій

    // Де стоїть клітинка. Однаково і для кліку, і для малювання
    sf::FloatRect weaponTile(std::size_t column, std::size_t version) const;
    sf::FloatRect hullTile(std::size_t index) const;
    sf::FloatRect skinTile(std::size_t index) const;

    void drawBackground(sf::RenderWindow& window) const;
    void drawPreview(sf::RenderWindow& window, const Loadout& loadout) const;
    void drawStat(sf::RenderWindow& window, const std::string& name, float part, float y) const;
    void drawWeapons(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) const;
    void drawHulls(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) const;
    void drawSkins(sf::RenderWindow& window, const Loadout& loadout) const;
    void drawTile(sf::RenderWindow& window, const sf::FloatRect& tile, bool isSelected, bool isHovered) const;
    void drawLabel(sf::RenderWindow& window, const std::string& label, unsigned int size, sf::Vector2f center,
        sf::Color color, bool isBold = false) const;

public:
    explicit GarageScreen(const Resources& resources);

    void setField(const sf::FloatRect& field);
    void update();
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout, int coins);

    void handleClick(sf::Vector2f mousePos, Loadout& loadout) const;
    bool isBackClicked(sf::Vector2f mousePos) const { return m_backButton.contains(mousePos); }
};

#endif // GARAGE_SCREEN_H
