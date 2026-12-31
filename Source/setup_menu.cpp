#include "setup_menu.h"

SetupMenu::SetupMenu(const Resources& resources)
    : m_backButton(resources.titleFont, "BACK", 16, sf::Vector2f(104.0f, 36.0f)),
    m_panel1(resources, "PLAYER 1", sf::Color(0, 170, 220)),
    m_panel2(resources, "PLAYER 2", sf::Color(230, 80, 60)),
    m_mapSelector(resources),
    m_battleButton(resources.titleFont, "BATTLE!", 24, sf::Vector2f(240.0f, 52.0f), sf::Vector2f(400.0f, 550.0f), ButtonStyle::MAIN)
{
}

void SetupMenu::setField(const sf::FloatRect& field) {
    m_backButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));
}

bool SetupMenu::handleClick(sf::Vector2f mousePos, Loadout& loadout1, Loadout& loadout2) {
    m_panel1.handleClick(mousePos, loadout1);
    m_panel2.handleClick(mousePos, loadout2);
    m_mapSelector.handleClick(mousePos);
    return m_battleButton.click(mousePos);
}

void SetupMenu::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout1, const Loadout& loadout2) {
    m_backButton.update(mousePos);
    m_backButton.draw(window);

    m_entrance.approach(1.0f, 0.16f);
    placePanels(m_panel1, m_panel2, m_entrance.get());
    m_panel1.draw(window, mousePos, loadout1);
    m_panel2.draw(window, mousePos, loadout2);

    m_mapSelector.draw(window, mousePos);
    m_battleButton.update(mousePos);
    m_battleButton.draw(window);
}
