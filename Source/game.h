#ifndef GAME_H
#define GAME_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include "bot.h"
#include "chest_screen.h"
#include "electric_boss.h"
#include "electric_ground.h"
#include "fire_boss.h"
#include "fire_ground.h"
#include "garage_screen.h"
#include "level_map.h"
#include "lobby_screen.h"
#include "loadout.h"
#include "main_menu.h"
#include "map.h"
#include "menu_background.h"
#include "mouse_control.h"
#include "net_link.h"
#include "net_messages.h"
#include "online_battle.h"
#include "online_menu.h"
#include "pause_menu.h"
#include "progress.h"
#include "resources.h"
#include "result_panel.h"
#include "round_intro.h"
#include "screen_transition.h"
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
    ONLINE_MENU,    // пошук друга для гри через мережу
    LOBBY,          // друг знайшовся: вибір танків і карти
    PLAYING
};

// Режими гри
enum class GameMode {
    CAMPAIGN,       // рівні проти ботів
    TWO_PLAYERS,    // з другом за одним комп'ютером
    ONLINE          // з другом через мережу
};

class Game {
private:
    // Порядок полів важливий: C++ створює їх зверху вниз,
    // а всьому нижче потрібні вже завантажені ресурси (шрифт, картинки, звуки)
    sf::RenderWindow m_window;
    bool m_isFullscreen = false;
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
    MenuBackground m_menuBackground;    // спільне тло для меню і вибору танків
    MainMenu m_mainMenu;
    Progress m_progress;                // рівні, монети і зброя, збережені у файлі
    LevelMap m_levelMap;
    ChestScreen m_chestScreen;
    GarageScreen m_garageScreen;
    SetupMenu m_setupMenu;
    OnlineMenu m_onlineMenu;
    LobbyScreen m_lobby;

    ScreenTransition m_transition;      // затемнення і ворота між екранами
    sf::Sound m_hoverSound;
    sf::Sound m_clickSound;
    sf::Sound m_gateSound;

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

    // Гра через мережу (game_online.cpp). Господар грає першим танком, його друг - другим
    NetLink m_link;
    bool m_isGreeted = false;           // чи друг уже назвав версію своєї гри
    LobbyMessage m_sentLobby;           // що про мене вже знає друг
    RemoteInput m_remoteInput;          // у господаря: кнопки друга
    SnapshotQueue m_snapshots;          // у друга: стани бою від господаря
    std::deque<InputMessage> m_sentInputs;      // у друга: кнопки, яких господар ще не врахував
    std::uint32_t m_inputNumber = 0;
    bool m_switchesMode = false;        // у друга: щойно натиснув T або праву кнопку миші

    // Події
    void openWindow();
    void toggleFullscreen();
    void handleEvents();
    void handleResize(sf::Vector2u windowSize);
    void placeBattleUi();
    void handleClick();
    void handleBattleClick();
    void handleKey(sf::Keyboard::Key key);
    bool isFighting() const;
    void switchMyMode();

    // Екрани меню
    void handleMainMenuClick();
    void openScreen(GameState state);
    void playUiSounds();
    bool hasMenuBackground() const;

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
    void restartMatch();
    void leaveBattle();
    void updateHazards();
    std::string getPlayerName(int player) const;
    bool isBossFight() const;
    bool isBossFight(Theme theme) const;
    void handleArcHits(Tank& shooter, Tank& target);
    void handleBulletHits(Tank& shooter, Tank& target);

    // Гра через мережу (game_online.cpp)
    bool isOnlineHost() const { return m_mode == GameMode::ONLINE && m_link.isHost(); }
    bool isOnlineGuest() const { return m_mode == GameMode::ONLINE && !m_link.isHost(); }
    Tank& getMyTank() { return isOnlineGuest() ? m_player2 : m_player1; }
    void updateOnline();
    void revealScreen();
    void leaveOnline(const std::string& message = "");
    void handleOnlineMenuClick();
    void joinOnline();
    void handleLobbyClick();
    void openLobby();
    void sendLobby();
    void handleMessage(sf::Packet& packet);
    void prepareOnlineMatch(const StartMatchMessage& message);
    void startOnlineMatch();
    TankInput readMyInput();
    void sendSnapshot();
    void updateGuestBattle();
    void applySnapshot(const SnapshotMessage& snapshot);
    void showOnlineResult();

    // Малювання
    void draw();
    void drawFieldEdges();
    void drawBattle();
    void drawGround();
    void drawBlock(const sf::RectangleShape& block);
    void drawBushes();

public:
    Game();
    void run();
};

#endif // GAME_H
