#ifndef SETUP_MENU_H
#define SETUP_MENU_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include "loadout.h"
#include "loadout_panel.h"
#include "map.h"
#include "resources.h"
#include "ui.h"

// Екран налаштувань для гри з другом: танки обох гравців і карта
class SetupMenu {
private:
    Button m_backButton;
    LoadoutPanel m_panel1;
    LoadoutPanel m_panel2;

    Button m_prevMap;
    Button m_nextMap;
    sf::Text m_mapName;
    std::size_t m_mapIndex = 0;

    Button m_battleButton;

    void selectMap(std::size_t index);

public:
    explicit SetupMenu(const Resources& resources);

    void setField(const sf::FloatRect& field);

    // Повертає true, якщо натиснуто BATTLE!
    bool handleClick(sf::Vector2f mousePos, Loadout& loadout1, Loadout& loadout2);
    bool isBackClicked(sf::Vector2f mousePos) const { return m_backButton.contains(mousePos); }
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout1, const Loadout& loadout2);

    MapType getMap() const { return static_cast<MapType>(m_mapIndex); }
};

#endif // SETUP_MENU_H
