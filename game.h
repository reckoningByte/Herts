#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include "bot.h"
#include "level_map.h"
#include "loadout.h"
#include "map.h"
#include "resources.h"
#include "setup_menu.h"
#include "tank.h"
#include "ui.h"

// Стани гри
enum class GameState {
    MENU,           // вибір режиму
    LEVEL_MAP,      // мапа рівнів
    SETUP,          // налаштування гри з другом
    PLAYING
};

// Режими гри
enum class GameMode {
    CAMPAIGN,       // рівні проти ботів
    TWO_PLAYERS     // з другом за одним комп'ютером
};

class Game {
private:
    // Порядок полів важливий: C++ створює їх зверху вниз,
    // а всьому нижче потрібні вже завантажені ресурси (шрифт, картинки, звуки)
    sf::RenderWindow m_window;
    sf::View m_view;
    Resources m_resources;

    GameState m_state = GameState::MENU;
    GameMode m_mode = GameMode::CAMPAIGN;
    std::size_t m_levelIndex = 0;       // рівень, який зараз граємо
    int m_winner = 0;                   // хто виграв раунд: 0 - ще триває, 1 або 2 - номер гравця
    int m_wins1 = 0;                    // скільки раундів матчу виграв кожен гравець
    int m_wins2 = 0;
    sf::Vector2f m_mousePos;

    // Екрани до бою
    sf::Text m_title;
    Button m_campaignButton;
    Button m_friendButton;
    LevelMap m_levelMap;
    SetupMenu m_setupMenu;

    // Що вибрали гравці
    Loadout m_loadout1;
    Loadout m_loadout2;

    // Елементи екрана бою
    Button m_menuButton;
    Button m_nextButton;                // наступний раунд, новий матч або назад на мапу
    sf::Text m_scoreText;
    sf::Text m_winText;

    // Ігрові об'єкти
    TankControls m_controls1;
    TankControls m_controls2;
    Tank m_player1;
    Tank m_player2;
    Bot m_bot;                          // керує другим танком у режимі CAMPAIGN
    BattleMap m_map;
    sf::FloatRect m_field;              // видима частина світу, вона ж поле бою

    // Події
    void handleEvents();
    void handleResize(sf::Vector2u windowSize);
    void placeBattleUi();
    void handleClick();
    void handleBattleClick();
    void handleKey(sf::Keyboard::Key key);

    // Логіка бою. Матч складається з раундів і триває до WINS_NEEDED перемог (game.cpp)
    void startMatch(GameMode mode);
    void startRound();
    bool isMatchOver() const;
    void updateScoreText();
    void exitBattle();
    bool isLevelWon() const;
    void updateBattle();
    void checkWinner();
    void setWinner(int winner);
    std::string getPlayerName(int player) const;
    bool isBossFight() const;
    void handleBulletHits(Tank& shooter, Tank& target);

    // Малювання
    void draw();
    void drawMainMenu();
    void drawBattle();
    void drawGround();
    void drawBlock(const sf::RectangleShape& block);
    void drawBushes();

public:
    Game();
    void run();
};

#endif // GAME_H
