#ifndef LOBBY_SCREEN_H
#define LOBBY_SCREEN_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include "loadout.h"
#include "loadout_panel.h"
#include "map_selector.h"
#include "resources.h"
#include "ui.h"

// Екран перед боєм через мережу: мій танк, танк друга і карта.
// Карту вибирає і бій починає господар, а друг натискає READY
class LobbyScreen {
private:
    const Resources& m_resources;
    Button m_leaveButton;
    LoadoutPanel m_myPanel;
    LoadoutPanel m_friendPanel;
    MapSelector m_mapSelector;
    Button m_mainButton;                // BATTLE! у господаря, READY у друга

    Smooth m_entrance;                  // панелі заїжджають з боків

    bool m_isHost = false;
    bool m_isReady = false;             // чи готовий я (кнопка READY)
    bool m_isFriendReady = false;
    Loadout m_friendLoadout;

public:
    explicit LobbyScreen(const Resources& resources);

    void setField(const sf::FloatRect& field);
    void open(bool isHost);             // повернулися на цей екран: друг знову не готовий
    void setMap(std::size_t index) { m_mapSelector.setMap(index); }
    void setFriend(const Loadout& loadout, bool isReady);

    // Повертає true, якщо треба починати бій
    bool handleClick(sf::Vector2f mousePos, Loadout& loadout);
    bool isLeaveClicked(sf::Vector2f mousePos) { return m_leaveButton.click(mousePos); }
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout);

    std::size_t getMap() const { return m_mapSelector.getMap(); }
    bool isReady() const { return m_isReady; }
    const Loadout& getFriendLoadout() const { return m_friendLoadout; }
};

#endif // LOBBY_SCREEN_H
