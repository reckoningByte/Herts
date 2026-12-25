#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <string>
#include "bot.h"
#include "map.h"
#include "resources.h"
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
    // а всьому нижче потрібні вже завантажені ресурси (шрифт, картинки, звуки)
    sf::RenderWindow m_window;
    sf::View m_view;
    Resources m_resources;

    GameState m_state = GameState::MENU;
    int m_winner = 0;                   // хто виграв раунд: 0 - ще триває, 1 або 2 - номер гравця
    int m_wins1 = 0;                    // скільки раундів матчу виграв кожен гравець
    int m_wins2 = 0;
    sf::Vector2f m_mousePos;

    // Головне меню та екран налаштувань
    Button m_startButton;
    SetupMenu m_setupMenu;

    // Елементи екрана бою
    Button m_menuButton;
    Button m_nextButton;                // наступний раунд або новий матч
    sf::Text m_scoreText;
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

    // Логіка бою. Матч складається з раундів і триває до WINS_NEEDED перемог (game.cpp)
    void startMatch();
    void startRound();
    bool isMatchOver() const;
    void updateScoreText();
    void exitToMenu();
    void updateBattle();
    void checkWinner();
    void setWinner(int winner);
    std::string getPlayerName(int player) const;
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
