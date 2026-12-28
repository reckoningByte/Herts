#ifndef GAME_H
#define GAME_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include "bot.h"
#include "chest_screen.h"
#include "electric_boss.h"
#include "electric_ground.h"
#include "fire_boss.h"
#include "fire_ground.h"
#include "garage_screen.h"
#include "level_map.h"
#include "loadout.h"
#include "map.h"
#include "mouse_control.h"
#include "pause_menu.h"
#include "progress.h"
#include "resources.h"
#include "result_panel.h"
#include "round_intro.h"
#include "setup_menu.h"
#include "tank.h"
#include "ui.h"

// Стани гри
enum class GameState {
    MENU,           // вибір режиму
    LEVEL_MAP,      // мапа рівнів
    CHEST,          // скриня після боса
    GARAGE,         // вибір дула, корпусу й кольору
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
    float m_nextRoundTime = 0.0f;       // скільки секунд до наступного раунду
    int m_wins1 = 0;                    // скільки раундів матчу виграв кожен гравець
    int m_wins2 = 0;
    bool m_isPaused = false;
    sf::Vector2f m_mousePos;

    // Екрани до бою
    sf::Text m_title;
    Button m_campaignButton;
    Button m_friendButton;
    Progress m_progress;                // рівні, монети і зброя, збережені у файлі
    LevelMap m_levelMap;
    ChestScreen m_chestScreen;
    GarageScreen m_garageScreen;
    SetupMenu m_setupMenu;

    // Що вибрали гравці
    Loadout m_loadout1;
    Loadout m_loadout2{ WeaponType::CLASSIC, HullType::MEDIUM, RED_SKIN };    // щоб гравці відрізнялися

    // Елементи екрана бою
    RoundIntro m_intro;                 // заставка перед раундом
    PauseMenu m_pauseMenu;
    ResultPanel m_resultPanel;          // велика табличка після кінця матчу
    Button m_nextButton;                // наступний раунд
    sf::Text m_scoreText;
    sf::Text m_winText;
    sf::Sound m_roundEndSound;
    sf::Sound m_matchWinSound;

    // Ігрові об'єкти
    TankControls m_controls1;
    TankControls m_controls2;
    MouseControl m_mouseControl;        // друге керування першого гравця
    Tank m_player1;
    Tank m_player2;
    Bot m_bot;                          // керує другим танком у режимі CAMPAIGN
    BattleMap m_map;
    FireGround m_fireGround;            // лава, решітки й вогонь на підлозі
    FireBoss m_fireBoss;                // особливі вміння боса ливарні
    ElectricGround m_electricGround;    // паркани й плити під струмом
    ElectricBoss m_electricBoss;        // заряд боса електростанції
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
    void startIntro();
    void placeTanksForIntro();
    bool canPause() const;
    void setPaused(bool isPaused);
    bool isMatchOver() const;
    void updateScoreText();
    void openMap();
    void exitBattle();
    void showResult();
    std::string giveReward();
    bool isLevelWon() const;
    void updateBattle();
    void checkWinner();
    void setWinner(int winner);
    void updateNextRound();
    void updateNextButton();
    void pressNextButton();
    void pressResultButton(ResultButton button);
    void updateHazards();
    std::string getPlayerName(int player) const;
    bool isBossFight() const;
    bool isBossFight(Theme theme) const;
    void handleArcHits(Tank& shooter, Tank& target);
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
