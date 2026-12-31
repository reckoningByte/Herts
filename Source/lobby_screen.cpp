#include "lobby_screen.h"
#include <string>

LobbyScreen::LobbyScreen(const Resources& resources)
    : m_resources(resources),
    m_leaveButton(resources.titleFont, "LEAVE", 16, sf::Vector2f(104.0f, 36.0f)),
    m_myPanel(resources, "YOU", sf::Color(0, 170, 220)),
    m_friendPanel(resources, "FRIEND", sf::Color(230, 80, 60)),
    m_mapSelector(resources),
    m_mainButton(resources.titleFont, "", 24, sf::Vector2f(240.0f, 48.0f), sf::Vector2f(400.0f, 544.0f))
{
}

void LobbyScreen::setField(const sf::FloatRect& field) {
    m_leaveButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));
}

void LobbyScreen::open(bool isHost) {
    m_isHost = isHost;
    m_isReady = false;
    m_entrance.set(0.0f);
}

void LobbyScreen::setFriend(const Loadout& loadout, bool isReady) {
    m_friendLoadout = loadout;
    m_isFriendReady = isReady;
}

bool LobbyScreen::handleClick(sf::Vector2f mousePos, Loadout& loadout) {
    m_myPanel.handleClick(mousePos, loadout);

    m_mainButton.setEnabled(!m_isHost || m_isFriendReady);
    if (m_isHost) {
        m_mapSelector.handleClick(mousePos);
        return m_mainButton.click(mousePos);
    }
    if (m_mainButton.click(mousePos)) m_isReady = !m_isReady;
    return false;
}

void LobbyScreen::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) {
    m_leaveButton.update(mousePos);
    m_leaveButton.draw(window);

    m_entrance.approach(1.0f, 0.16f);
    placePanels(m_myPanel, m_friendPanel, m_entrance.get());
    m_myPanel.draw(window, mousePos, loadout);
    m_friendPanel.draw(window, std::nullopt, m_friendLoadout);
    m_mapSelector.draw(window, mousePos, m_isHost);

    if (m_isHost) {
        m_mainButton.setLabel(m_isFriendReady ? "BATTLE!" : "WAITING...");
        m_mainButton.setStyle(ButtonStyle::MAIN);
        m_mainButton.setEnabled(m_isFriendReady);
    }
    else {
        m_mainButton.setLabel(m_isReady ? "READY!" : "READY?");
        m_mainButton.setStyle(m_isReady ? ButtonStyle::READY : ButtonStyle::MAIN);
        m_mainButton.setEnabled(true);
    }
    m_mainButton.update(mousePos);
    m_mainButton.draw(window);

    std::string hint = m_isHost
        ? (m_isFriendReady ? "Your friend is ready" : "Your friend is choosing a tank")
        : (m_isReady ? "Waiting for the host to start" : "The host chooses the map");
    sf::Text text = createText(m_resources.font, hint, 15, { 400.0f, 584.0f }, GRAY_TEXT);
    centerOrigin(text);
    window.draw(text);
}
