#ifndef SETUP_MENU_H
#define SETUP_MENU_H

#include <SFML/Graphics.hpp>
#include "loadout.h"
#include "loadout_panel.h"
#include "map.h"
#include "map_selector.h"
#include "resources.h"
#include "ui.h"

// Екран налаштувань для гри з другом: танки обох гравців і карта
class SetupMenu {
private:
    Button m_backButton;
    LoadoutPanel m_panel1;
    LoadoutPanel m_panel2;

    MapSelector m_mapSelector;
    Button m_battleButton;
    Smooth m_entrance;              // панелі заїжджають з боків: 0 - ще за екраном, 1 - на місці

public:
    explicit SetupMenu(const Resources& resources);

    void setField(const sf::FloatRect& field);

    void open() { m_entrance.set(0.0f); }

    // Повертає true, якщо натиснуто BATTLE!
    bool handleClick(sf::Vector2f mousePos, Loadout& loadout1, Loadout& loadout2);
    bool isBackClicked(sf::Vector2f mousePos) { return m_backButton.click(mousePos); }
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout1, const Loadout& loadout2);

    MapType getMap() const { return static_cast<MapType>(m_mapSelector.getMap()); }
};

#endif // SETUP_MENU_H
