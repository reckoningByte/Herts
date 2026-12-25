#include "game.h"
#include "config.h"
#include <string>

namespace {
    const int WINS_NEEDED = 2;      // скільки раундів треба виграти, щоб перемогти в матчі

    const sf::Color GREEN(40, 160, 60);
    const sf::Color GREEN_HOVERED(60, 200, 80);

    // Вікно тієї ж форми, що й монітор, але менше: дві третини його ширини і висоти
    sf::VideoMode createWindowMode() {
        sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
        return sf::VideoMode(desktop * 2u / 3u);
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
    : m_window(createWindowMode(), "Herts"),
    m_title(createText(m_resources.font, "HERTS", 72, { 400.0f, 150.0f }, sf::Color::Yellow)),
    m_campaignButton(createCenteredButton(m_resources.font, "PLAY", 30, { 260.0f, 70.0f }, { 400.0f, 300.0f }, 3.0f)),
    m_friendButton(createCenteredButton(m_resources.font, "WITH A FRIEND", 18, { 200.0f, 44.0f }, { 400.0f, 395.0f }, 2.0f)),
    m_levelMap(m_resources),
    m_setupMenu(m_resources),
    m_menuButton(createCenteredButton(m_resources.font, "MENU", 18, { 140.0f, 36.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_nextButton(createCenteredButton(m_resources.font, "NEXT ROUND", 18, { 180.0f, 40.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_scoreText(createText(m_resources.font, "", 20, { 0.0f, 0.0f })),
    m_winText(createText(m_resources.font, "", 36, { 0.0f, 0.0f }, sf::Color::Yellow)),
    m_controls1(createControls1()),
    m_controls2(createControls2()),
    m_player1(m_resources, 1),
    m_player2(m_resources, 2)
{
    m_window.setFramerateLimit(60);
    m_title.setStyle(sf::Text::Bold);
    centerOrigin(m_title);
    m_winText.setStyle(sf::Text::Bold);
    m_winText.setOutlineThickness(2.0f);        // обводка, щоб напис було видно на тлі стін
    m_winText.setOutlineColor(sf::Color::Black);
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
        else if (m_state == GameState::LEVEL_MAP) {
            m_levelMap.update();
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

    m_levelMap.setField(m_field);
    m_setupMenu.setField(m_field);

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
    m_scoreText.setPosition({ centerX, top + 66.0f });
    m_winText.setPosition({ centerX, top + 110.0f });
    m_nextButton.setCenter({ centerX, bottom - 60.0f });

    m_player1.setNitroBarPosition({ left + 50.0f, bottom - 40.0f });
    m_player2.setNitroBarPosition({ right - 250.0f, bottom - 40.0f });
}

void Game::handleClick() {
    switch (m_state) {
    case GameState::MENU:
        if (m_campaignButton.contains(m_mousePos)) {
            m_state = GameState::LEVEL_MAP;
        }
        else if (m_friendButton.contains(m_mousePos)) {
            m_state = GameState::SETUP;
        }
        break;

    case GameState::LEVEL_MAP:
        if (m_levelMap.isBackClicked(m_mousePos)) {
            m_state = GameState::MENU;
        }
        else if (auto level = m_levelMap.handleClick(m_mousePos, m_loadout1)) {
            m_levelIndex = *level;
            startMatch(GameMode::CAMPAIGN);
        }
        break;

    case GameState::SETUP:
        if (m_setupMenu.isBackClicked(m_mousePos)) {
            m_state = GameState::MENU;
        }
        else if (m_setupMenu.handleClick(m_mousePos, m_loadout1, m_loadout2)) {
            startMatch(GameMode::TWO_PLAYERS);
        }
        break;

    case GameState::PLAYING:
        handleBattleClick();
        break;
    }
}

void Game::handleBattleClick() {
    if (m_menuButton.contains(m_mousePos)) {
        exitBattle();
    }
    else if (m_winner != 0 && m_nextButton.contains(m_mousePos)) {
        if (isLevelWon()) {
            exitBattle();
        }
        else if (isMatchOver()) {
            startMatch(m_mode);
        }
        else {
            startRound();
        }
    }
}

void Game::handleKey(sf::Keyboard::Key key) {
    if (m_state != GameState::PLAYING) return;

    if (key == m_controls1.laserToggle) {
        m_player1.toggleLaser();
    }
    if (m_mode == GameMode::TWO_PLAYERS && key == m_controls2.laserToggle) {
        m_player2.toggleLaser();
    }
}

// --- ЛОГІКА БОЮ ---

// Новий матч: рахунок 0:0 і карта, яка не зміниться до кінця матчу
void Game::startMatch(GameMode mode) {
    m_mode = mode;
    m_player1.setLoadout(m_loadout1);

    if (mode == GameMode::CAMPAIGN) {
        // Карту і танк бота задає рівень
        const Level& level = getLevels()[m_levelIndex];
        m_player2.setLoadout(level.botLoadout, level.botHealth);
        m_map = createMap(level.map);
        m_menuButton.setLabel("MAP");
    }
    else {
        m_player2.setLoadout(m_loadout2);
        m_map = createMap(m_setupMenu.getMap());
        m_menuButton.setLabel("MENU");
    }

    m_wins1 = 0;
    m_wins2 = 0;
    updateScoreText();
    startRound();
}

// Новий раунд: танки цілі й на своїх місцях, рахунок і карта ті самі
void Game::startRound() {
    // Танки стартують біля лівого і правого краю поля
    float centerY = m_field.getCenter().y;
    m_player1.reset({ m_field.position.x + 100.0f, centerY });
    m_player2.reset({ m_field.position.x + m_field.size.x - 100.0f, centerY });

    m_bot.reset(getLevels()[m_levelIndex].botSkill);
    m_winner = 0;
    m_state = GameState::PLAYING;
}

bool Game::isMatchOver() const {
    return m_wins1 == WINS_NEEDED || m_wins2 == WINS_NEEDED;
}

void Game::updateScoreText() {
    m_scoreText.setString(getPlayerName(1) + "   " + std::to_string(m_wins1)
        + " : " + std::to_string(m_wins2) + "   " + getPlayerName(2));
    centerOrigin(m_scoreText);
}

std::string Game::getPlayerName(int player) const {
    if (player == 1) return "PLAYER 1";
    if (m_mode == GameMode::TWO_PLAYERS) return "PLAYER 2";
    return isBossFight() ? "BOSS" : "BOT";
}

bool Game::isBossFight() const {
    return m_mode == GameMode::CAMPAIGN && getLevels()[m_levelIndex].isBoss;
}

// Чи пройдено рівень щойно закінченим матчем
bool Game::isLevelWon() const {
    return m_mode == GameMode::CAMPAIGN && m_wins1 == WINS_NEEDED;
}

void Game::exitBattle() {
    m_player1.stopSounds();
    m_player2.stopSounds();
    m_winner = 0;
    m_state = (m_mode == GameMode::CAMPAIGN) ? GameState::LEVEL_MAP : GameState::SETUP;
}

void Game::updateBattle() {
    checkWinner();

    m_player1.update(readKeyboard(m_controls1), m_map.obstacles, m_field, m_player2);

    TankInput input2;
    if (m_mode == GameMode::CAMPAIGN) {
        input2 = m_bot.decide(m_player2, m_player1, m_map, m_field);
    }
    else {
        input2 = readKeyboard(m_controls2);
    }
    m_player2.update(input2, m_map.obstacles, m_field, m_player1);

    handleBulletHits(m_player1, m_player2);
    handleBulletHits(m_player2, m_player1);
}

void Game::checkWinner() {
    if (m_winner != 0) return;

    if (m_player1.isDead()) {
        m_player1.stopSounds();
        setWinner(2);
    }
    else if (m_player2.isDead()) {
        m_player2.stopSounds();
        setWinner(1);
    }
}

// Записує перемогу в раунді і готує написи: раунд чи вже весь матч
void Game::setWinner(int winner) {
    m_winner = winner;
    if (winner == 1) {
        m_wins1++;
    }
    else {
        m_wins2++;
    }
    updateScoreText();

    m_winText.setString(getPlayerName(winner) + (isMatchOver() ? " WINS THE MATCH!" : " WINS THE ROUND"));
    if (isLevelWon() && isBossFight()) {
        m_winText.setString("THE BOSS IS DEFEATED!");
    }
    centerOrigin(m_winText);

    if (isLevelWon()) {
        m_levelMap.completeLevel(m_levelIndex);
        m_nextButton.setLabel("TO THE MAP");
    }
    else {
        m_nextButton.setLabel(isMatchOver() ? "PLAY AGAIN" : "NEXT ROUND");
    }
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
    m_window.clear(m_state == GameState::PLAYING ? m_map.groundColor : sf::Color(30, 30, 30));
    m_window.setView(m_view);

    switch (m_state) {
    case GameState::MENU:
        drawMainMenu();
        break;
    case GameState::LEVEL_MAP:
        m_levelMap.draw(m_window, m_mousePos, m_loadout1);
        break;
    case GameState::SETUP:
        m_setupMenu.draw(m_window, m_mousePos, m_loadout1, m_loadout2);
        break;
    case GameState::PLAYING:
        drawBattle();
        break;
    }

    m_window.display();
}

void Game::drawMainMenu() {
    m_window.draw(m_title);

    m_campaignButton.updateHover(m_mousePos, GREEN, GREEN_HOVERED);
    m_campaignButton.draw(m_window);

    m_friendButton.updateHover(m_mousePos, sf::Color(80, 80, 80), sf::Color(110, 110, 110));
    m_friendButton.draw(m_window);
}

void Game::drawBattle() {
    if (m_map.isSteel) drawGround();
    for (const auto& block : m_map.obstacles) {
        drawBlock(block);
    }

    m_player1.draw(m_window);
    m_player2.draw(m_window);
    drawBushes();       // після танків, щоб кущі їх закривали

    m_menuButton.updateHover(m_mousePos, sf::Color(80, 80, 80), sf::Color(110, 110, 110));
    m_menuButton.draw(m_window);
    m_window.draw(m_scoreText);

    if (m_winner != 0) {
        m_window.draw(m_winText);
        m_nextButton.updateHover(m_mousePos, GREEN, GREEN_HOVERED);
        m_nextButton.draw(m_window);
    }
}

// Підлога зі сталевих плит, трохи темніша, ніж на мапі рівнів, щоб танки було добре видно
void Game::drawGround() {
    sf::Sprite plates(m_resources.steelPlates, sf::IntRect({ 0, 0 }, sf::Vector2i(m_field.size) + sf::Vector2i(1, 1)));
    plates.setPosition(m_field.position);
    plates.setColor(sf::Color(215, 218, 225));
    m_window.draw(plates);
}

void Game::drawBlock(const sf::RectangleShape& block) {
    m_window.draw(block);
    if (!m_map.isSteel) return;

    sf::Vector2f position = block.getPosition();
    sf::Vector2f size = block.getSize();

    // Світла смуга зверху і темна знизу: блок здається об'ємним
    sf::RectangleShape edge({ size.x, 4.0f });
    edge.setPosition(position);
    edge.setFillColor(sf::Color(165, 172, 180));
    m_window.draw(edge);
    edge.setPosition({ position.x, position.y + size.y - 4.0f });
    edge.setFillColor(sf::Color(55, 59, 65));
    m_window.draw(edge);

    // Заклепки в кутах
    sf::CircleShape rivet(2.5f);
    rivet.setOrigin({ 2.5f, 2.5f });
    rivet.setFillColor(sf::Color(200, 206, 212));
    rivet.setOutlineThickness(1.0f);
    rivet.setOutlineColor(sf::Color(40, 43, 48));
    for (float x : { 8.0f, size.x - 8.0f }) {
        for (float y : { 11.0f, size.y - 11.0f }) {
            rivet.setPosition(position + sf::Vector2f(x, y));
            m_window.draw(rivet);
        }
    }
}

void Game::drawBushes() {
    sf::Vector2f size(m_resources.bush.getSize());

    for (const auto& bush : m_map.bushes) {
        sf::Sprite sprite(m_resources.bush);
        sprite.setOrigin(size / 2.0f);
        sprite.setScale(sf::Vector2f(1.0f, 1.0f) * (bush.radius * 2.0f / size.x));
        sprite.setPosition(bush.center);

        // Проти бота свій кущ стає напівпрозорим, щоб гравець бачив себе.
        // З другом екран спільний, тому там кущі ховають обох однаково
        float distance = (m_player1.getPosition() - bush.center).length();
        if (m_mode == GameMode::CAMPAIGN && distance < bush.radius) {
            sprite.setColor(sf::Color(255, 255, 255, 120));
        }
        m_window.draw(sprite);
    }
}
