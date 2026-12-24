#include "game.h"
#include "config.h"
#include <iostream>
#include <string>

namespace {
    const sf::Color GREEN(40, 160, 60);
    const sf::Color GREEN_HOVERED(60, 200, 80);

    // Вікно тієї ж форми, що й монітор, але менше: дві третини його ширини і висоти
    sf::VideoMode createWindowMode() {
        sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
        return sf::VideoMode(desktop * 2u / 3u);
    }

    sf::Font loadFont(const std::string& path) {
        sf::Font font;
        if (!font.openFromFile(path)) {
            std::cout << "Помилка завантаження шрифту " << path << "!" << std::endl;
        }
        return font;
    }

    TankControls createControls1() {
        using Key = sf::Keyboard::Key;
        TankControls controls{};
        controls.up = Key::W;
        controls.down = Key::S;
        controls.left = Key::A;
        controls.right = Key::D;
        controls.turretLeft = Key::Q;
        controls.turretRight = Key::E;
        controls.shoot = Key::Space;
        controls.nitro = Key::LShift;
        controls.laserToggle = Key::T;
        return controls;
    }

    TankControls createControls2() {
        using Key = sf::Keyboard::Key;
        TankControls controls{};
        controls.up = Key::Up;
        controls.down = Key::Down;
        controls.left = Key::Left;
        controls.right = Key::Right;
        controls.turretLeft = Key::K;
        controls.turretRight = Key::L;
        controls.shoot = Key::Period;
        controls.nitro = Key::RShift;
        controls.laserToggle = Key::U;
        return controls;
    }
}

Game::Game()
    : m_window(createWindowMode(), "Tank Battle - SFML 3.0"),
    m_font(loadFont("arial.ttf")),
    m_startButton(createCenteredButton(m_font, "START", 28, { 200.0f, 60.0f }, { 400.0f, 300.0f }, 3.0f)),
    m_setupMenu(m_font),
    m_menuButton(createCenteredButton(m_font, "MENU", 18, { 140.0f, 36.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_playAgainButton(createCenteredButton(m_font, "PLAY AGAIN", 18, { 180.0f, 40.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_winText(createText(m_font, "", 36, { 0.0f, 0.0f }, sf::Color::Yellow)),
    m_controls1(createControls1()),
    m_controls2(createControls2()),
    m_player1("tank_body.png", "tank_turret.png", 1),
    m_player2("tank_body.png", "tank_turret.png", 2)
{
    m_window.setFramerateLimit(60);
    m_winText.setStyle(sf::Text::Bold);
    handleResize(m_window.getSize());   // задає поле, камеру і місця елементів бою
}

void Game::run() {
    while (m_window.isOpen()) {
        // Переводимо пікселі вікна в логічні координати гри
        m_mousePos = m_window.mapPixelToCoords(sf::Mouse::getPosition(m_window), m_view);

        handleEvents();
        if (m_state == GameState::PLAYING) {
            updateBattle();
        }
        draw();
    }
}

// --- ПОДІЇ ---

void Game::handleEvents() {
    while (const auto event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        }
        else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
            handleResize(resized->size);
        }
        else if (const auto* mousePress = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (mousePress->button == sf::Mouse::Button::Left) {
                handleClick();
            }
        }
        else if (const auto* keyPress = event->getIf<sf::Event::KeyPressed>()) {
            handleKey(keyPress->code);
        }
    }
}

// Підганяє поле під вікно: картинка не розтягується і чорних смуг немає.
// Менша сторона лишається базовою (800 або 600), а друга стає більшою
void Game::handleResize(sf::Vector2u windowSize) {
    if (windowSize.x == 0 || windowSize.y == 0) return;

    float windowAspect = static_cast<float>(windowSize.x) / static_cast<float>(windowSize.y);
    float baseAspect = BASE_WIDTH / BASE_HEIGHT;

    sf::Vector2f fieldSize(BASE_WIDTH, BASE_HEIGHT);
    if (windowAspect > baseAspect) {
        fieldSize.x = BASE_HEIGHT * windowAspect;   // широке вікно: додаємо місце з боків
    }
    else {
        fieldSize.y = BASE_WIDTH / windowAspect;    // високе вікно: додаємо зверху і знизу
    }

    // Центр не рухається, тому меню і карта завжди посередині екрана.
    // Лівий верхній кут поля на широкому екрані має від'ємний x
    sf::Vector2f center(BASE_WIDTH / 2.0f, BASE_HEIGHT / 2.0f);
    m_field = sf::FloatRect(center - fieldSize / 2.0f, fieldSize);
    m_view = sf::View(m_field);

    placeBattleUi();
}

// Прив'язує елементи екрана бою до країв поля
void Game::placeBattleUi() {
    float left = m_field.position.x;
    float right = left + m_field.size.x;
    float top = m_field.position.y;
    float bottom = top + m_field.size.y;
    float centerX = m_field.getCenter().x;

    m_menuButton.setCenter({ centerX, top + 30.0f });
    m_winText.setPosition({ centerX, top + 90.0f });
    m_playAgainButton.setCenter({ centerX, bottom - 60.0f });

    m_player1.setNitroBarPosition({ left + 50.0f, bottom - 40.0f });
    m_player2.setNitroBarPosition({ right - 250.0f, bottom - 40.0f });
}

void Game::handleClick() {
    switch (m_state) {
    case GameState::MENU:
        if (m_startButton.contains(m_mousePos)) {
            m_state = GameState::WEAPON_SELECT;
        }
        break;

    case GameState::WEAPON_SELECT:
        if (m_setupMenu.handleClick(m_mousePos, m_player1, m_player2)) {
            startBattle();
        }
        break;

    case GameState::PLAYING:
        if (m_menuButton.contains(m_mousePos)) {
            exitToMenu();
        }
        else if (m_winner != 0 && m_playAgainButton.contains(m_mousePos)) {
            startBattle();
        }
        break;
    }
}

void Game::handleKey(sf::Keyboard::Key key) {
    if (m_state != GameState::PLAYING) return;

    if (key == m_controls1.laserToggle) {
        m_player1.toggleLaser();
    }
    if (m_setupMenu.getGameMode() == GameMode::TWO_PLAYERS && key == m_controls2.laserToggle) {
        m_player2.toggleLaser();
    }
}

// --- ЛОГІКА БОЮ ---

void Game::startBattle() {
    // Танки стартують біля лівого і правого краю поля
    float centerY = m_field.getCenter().y;
    m_player1.reset({ m_field.position.x + 100.0f, centerY });
    m_player2.reset({ m_field.position.x + m_field.size.x - 100.0f, centerY });

    m_obstacles = createMap(m_setupMenu.getMap());
    m_bot.reset();
    m_winner = 0;
    m_state = GameState::PLAYING;
}

void Game::exitToMenu() {
    m_player1.stopSounds();
    m_player2.stopSounds();
    m_winner = 0;
    m_state = GameState::MENU;
}

void Game::updateBattle() {
    checkWinner();

    m_player1.update(readKeyboard(m_controls1), m_obstacles, m_field, m_player2);

    TankInput input2;
    if (m_setupMenu.getGameMode() == GameMode::VS_BOT) {
        input2 = m_bot.decide(m_player2, m_player1, m_obstacles, m_field);
    }
    else {
        input2 = readKeyboard(m_controls2);
    }
    m_player2.update(input2, m_obstacles, m_field, m_player1);

    handleBulletHits(m_player1, m_player2);
    handleBulletHits(m_player2, m_player1);
}

void Game::checkWinner() {
    if (m_winner != 0) return;

    if (m_player1.isDead()) {
        m_player1.stopSounds();
        bool isBot = m_setupMenu.getGameMode() == GameMode::VS_BOT;
        setWinner(2, isBot ? "BOT WINS!" : "PLAYER 2 WINS!");
    }
    else if (m_player2.isDead()) {
        m_player2.stopSounds();
        setWinner(1, "PLAYER 1 WINS!");
    }
}

void Game::setWinner(int winner, const std::string& message) {
    m_winner = winner;
    m_winText.setString(message);
    centerOrigin(m_winText);
}

void Game::handleBulletHits(Tank& shooter, Tank& target) {
    for (auto& bullet : shooter.getBullets()) {
        if (!bullet.isAlive() || target.isDead()) continue;

        if (bullet.getBounds().findIntersection(target.getBounds())) {
            // Після перемоги кулі, що ще летять, уже не ранять
            if (m_winner == 0) {
                target.takeDamage(shooter.getDamage());
            }
            shooter.createSparks(bullet.getPosition(), sf::Color(255, 50, 50), 12);
            bullet.destroy();
        }
    }
}

// --- МАЛЮВАННЯ ---

void Game::draw() {
    m_window.clear(sf::Color(30, 30, 30));
    m_window.setView(m_view);

    switch (m_state) {
    case GameState::MENU:
        drawMainMenu();
        break;
    case GameState::WEAPON_SELECT:
        m_setupMenu.draw(m_window, m_mousePos, m_player1, m_player2);
        break;
    case GameState::PLAYING:
        drawBattle();
        break;
    }

    m_window.display();
}

void Game::drawMainMenu() {
    m_startButton.updateHover(m_mousePos, GREEN, GREEN_HOVERED);
    m_startButton.draw(m_window);
}

void Game::drawBattle() {
    for (const auto& block : m_obstacles) {
        m_window.draw(block);
    }

    m_menuButton.updateHover(m_mousePos, sf::Color(80, 80, 80), sf::Color(110, 110, 110));
    m_menuButton.draw(m_window);

    m_player1.draw(m_window);
    m_player2.draw(m_window);

    if (m_winner != 0) {
        m_window.draw(m_winText);
        m_playAgainButton.updateHover(m_mousePos, GREEN, GREEN_HOVERED);
        m_playAgainButton.draw(m_window);
    }
}
