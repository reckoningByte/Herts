#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <string>
#include "bot.h"
#include "map.h"
#include "setup_menu.h"
#include "tank.h"
#include "ui.h"

// Стани гри
enum class GameState {
    MENU,
    WEAPON_SELECT,
    PLAYING
};

class Game {
private:
    // Порядок полів важливий: C++ створює їх зверху вниз,
    // а всім написам нижче потрібен уже завантажений шрифт
    sf::RenderWindow m_window;
    sf::View m_view;
    sf::Font m_font;

    GameState m_state = GameState::MENU;
    int m_winner = 0;                   // 0 - бій триває, 1 або 2 - номер переможця
    sf::Vector2f m_mousePos;

    // Головне меню та екран налаштувань
    Button m_startButton;
    SetupMenu m_setupMenu;

    // Елементи екрана бою
    Button m_menuButton;
    Button m_playAgainButton;
    sf::Text m_winText;

    // Ігрові об'єкти
    TankControls m_controls1;
    TankControls m_controls2;
    Tank m_player1;
    Tank m_player2;
    Bot m_bot;                          // керує другим танком у режимі VS_BOT
    Obstacles m_obstacles;
    sf::FloatRect m_field;              // видима частина світу, вона ж поле бою

    // Події
    void handleEvents();
    void handleResize(sf::Vector2u windowSize);
    void placeBattleUi();
    void handleClick();
    void handleKey(sf::Keyboard::Key key);

    // Логіка бою
    void startBattle();
    void exitToMenu();
    void updateBattle();
    void checkWinner();
    void setWinner(int winner, const std::string& message);
    void handleBulletHits(Tank& shooter, Tank& target);

    // Малювання
    void draw();
    void drawMainMenu();
    void drawBattle();

public:
    Game();
    void run();
};

#endif // GAME_H
