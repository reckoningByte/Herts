#include "setup_menu.h"

SetupMenu::SetupMenu(const Resources& resources)
    : m_backButton(createCenteredButton(resources.font, "BACK", 16, { 100.0f, 34.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_panel1(resources, "PLAYER 1", sf::Color(0, 170, 220)),
    m_panel2(resources, "PLAYER 2", sf::Color(230, 80, 60)),
    m_prevMap(createArrowButton(resources.font, "<", 20, 35.0f, { 290.0f, 470.0f }, { 11.0f, 3.0f })),
    m_nextMap(createArrowButton(resources.font, ">", 20, 35.0f, { 475.0f, 470.0f }, { 12.0f, 3.0f })),
    m_mapName(createText(resources.font, "", 18, { 400.0f, 477.0f })),
    m_battleButton(createCenteredButton(resources.font, "BATTLE!", 24, { 220.0f, 45.0f }, { 400.0f, 545.0f }, 3.0f))
{
    // Панелі стоять симетрично відносно середини екрана (x = 400)
    m_panel1.setPosition({ 385.0f - LoadoutPanel::WIDTH, 72.0f });
    m_panel2.setPosition({ 415.0f, 72.0f });
    selectMap(0);
}

void SetupMenu::setField(const sf::FloatRect& field) {
    m_backButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));
}

void SetupMenu::selectMap(std::size_t index) {
    m_mapIndex = index;
    m_mapName.setString("Map: " + getMapName(static_cast<MapType>(index)));
    centerOriginX(m_mapName);
}

bool SetupMenu::handleClick(sf::Vector2f mousePos, Loadout& loadout1, Loadout& loadout2) {
    m_panel1.handleClick(mousePos, loadout1);
    m_panel2.handleClick(mousePos, loadout2);

    // Номер карти змінюється по колу
    const std::size_t count = MAP_TYPE_COUNT;
    if (m_prevMap.contains(mousePos)) selectMap((m_mapIndex + count - 1) % count);
    if (m_nextMap.contains(mousePos)) selectMap((m_mapIndex + 1) % count);

    return m_battleButton.contains(mousePos);
}

void SetupMenu::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout1, const Loadout& loadout2) {
    m_backButton.updateHover(mousePos, sf::Color(80, 80, 80), sf::Color(110, 110, 110));
    m_backButton.draw(window);

    m_panel1.draw(window, loadout1);
    m_panel2.draw(window, loadout2);

    m_prevMap.draw(window);
    m_nextMap.draw(window);
    window.draw(m_mapName);

    m_battleButton.updateHover(mousePos, sf::Color(200, 50, 50), sf::Color(230, 70, 70));
    m_battleButton.draw(window);
}
