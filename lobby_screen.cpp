#include "lobby_screen.h"

namespace {
    const sf::Color GREEN(40, 160, 60);
    const sf::Color GREEN_HOVERED(60, 200, 80);
    const sf::Color RED(200, 50, 50);
    const sf::Color RED_HOVERED(230, 70, 70);
    const sf::Color GRAY(80, 80, 80);
    const sf::Color GRAY_HOVERED(110, 110, 110);
}

LobbyScreen::LobbyScreen(const Resources& resources)
    : m_resources(resources),
    m_leaveButton(createCenteredButton(resources.font, "LEAVE", 16, { 100.0f, 34.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_myPanel(resources, "YOU", sf::Color(0, 170, 220)),
    m_friendPanel(resources, "FRIEND", sf::Color(230, 80, 60)),
    m_prevMap(createArrowButton(resources.font, "<", 20, 35.0f, { 290.0f, 470.0f }, { 11.0f, 3.0f })),
    m_nextMap(createArrowButton(resources.font, ">", 20, 35.0f, { 475.0f, 470.0f }, { 12.0f, 3.0f })),
    m_mapName(createText(resources.font, "", 18, { 400.0f, 477.0f })),
    m_mainButton(createCenteredButton(resources.font, "", 24, { 220.0f, 45.0f }, { 400.0f, 545.0f }, 3.0f))
{
    m_myPanel.setPosition({ 385.0f - LoadoutPanel::WIDTH, 64.0f });
    m_friendPanel.setPosition({ 415.0f, 64.0f });
    setMap(0);
}

void LobbyScreen::setField(const sf::FloatRect& field) {
    m_leaveButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));
}

void LobbyScreen::open(bool isHost) {
    m_isHost = isHost;
    m_isReady = false;
}

void LobbyScreen::setMap(std::size_t index) {
    m_mapIndex = index;
    m_mapName.setString("Map: " + getMapName(static_cast<MapType>(index)));
    centerOriginX(m_mapName);
}

void LobbyScreen::setFriend(const Loadout& loadout, bool isReady) {
    m_friendLoadout = loadout;
    m_isFriendReady = isReady;
}

bool LobbyScreen::handleClick(sf::Vector2f mousePos, Loadout& loadout) {
    m_myPanel.handleClick(mousePos, loadout);

    if (m_isHost) {
        // Номер карти змінюється по колу
        if (m_prevMap.contains(mousePos)) setMap((m_mapIndex + MAP_TYPE_COUNT - 1) % MAP_TYPE_COUNT);
        if (m_nextMap.contains(mousePos)) setMap((m_mapIndex + 1) % MAP_TYPE_COUNT);
        return m_isFriendReady && m_mainButton.contains(mousePos);
    }

    if (m_mainButton.contains(mousePos)) m_isReady = !m_isReady;
    return false;
}

void LobbyScreen::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) {
    m_leaveButton.updateHover(mousePos, GRAY, GRAY_HOVERED);
    m_leaveButton.draw(window);

    m_myPanel.draw(window, loadout);
    m_friendPanel.draw(window, m_friendLoadout);

    if (m_isHost) {
        m_prevMap.draw(window);
        m_nextMap.draw(window);
    }
    window.draw(m_mapName);

    if (m_isHost) {
        m_mainButton.setLabel(m_isFriendReady ? "BATTLE!" : "WAITING...");
        if (m_isFriendReady) m_mainButton.updateHover(mousePos, RED, RED_HOVERED);
        else m_mainButton.shape.setFillColor(sf::Color(55, 55, 58));
    }
    else {
        m_mainButton.setLabel(m_isReady ? "READY!" : "READY?");
        if (m_isReady) m_mainButton.updateHover(mousePos, GREEN, GREEN_HOVERED);
        else m_mainButton.updateHover(mousePos, GRAY, GRAY_HOVERED);
    }
    m_mainButton.draw(window);

    std::string hint = m_isHost
        ? (m_isFriendReady ? "Your friend is ready" : "Your friend is choosing a tank")
        : (m_isReady ? "Waiting for the host to start" : "The host chooses the map");
    sf::Text text = createText(m_resources.font, hint, 15, { 400.0f, 584.0f }, sf::Color(170, 175, 182));
    centerOrigin(text);
    window.draw(text);
}
