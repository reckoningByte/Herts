#include "game.h"
#include "config.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace {
    const int WINS_NEEDED = 2;      // скільки раундів треба виграти, щоб перемогти в матчі
    const float NEXT_ROUND_DELAY = 5.0f;    // через скільки секунд наступний раунд почнеться сам

    const sf::Vector2f ONLINE_FIELD(BASE_HEIGHT * 16.0f / 9.0f, BASE_HEIGHT);   // як на звичайному моніторі 16:9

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
    m_onlineButton(createCenteredButton(m_resources.font, "ONLINE", 18, { 200.0f, 44.0f }, { 400.0f, 460.0f }, 2.0f)),
    m_levelMap(m_resources, m_progress),
    m_chestScreen(m_resources),
    m_garageScreen(m_resources),
    m_setupMenu(m_resources),
    m_onlineMenu(m_resources),
    m_lobby(m_resources),
    m_intro(m_resources),
    m_pauseMenu(m_resources),
    m_resultPanel(m_resources),
    m_nextButton(createCenteredButton(m_resources.font, "NEXT ROUND", 18, { 210.0f, 40.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_scoreText(createText(m_resources.font, "", 20, { 0.0f, 0.0f })),
    m_winText(createText(m_resources.font, "", 36, { 0.0f, 0.0f }, sf::Color::Yellow)),
    m_roundEndSound(m_resources.roundEnd),
    m_matchWinSound(m_resources.matchWin),
    m_controls1(createControls1()),
    m_controls2(createControls2()),
    m_player1(m_resources, 1),
    m_player2(m_resources, 2),
    m_fireGround(m_resources),
    m_fireBoss(m_resources),
    m_electricGround(m_resources),
    m_electricBoss(m_resources)
{
    m_window.setFramerateLimit(60);
    m_window.setKeyRepeatEnabled(false);        // затиснута клавіша - одне натискання, інакше пауза блимала б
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
        updateOnline();
        m_levelMap.update();            // мапа живе завжди, навіть коли на екрані гараж, меню чи бій
        if (m_state == GameState::PLAYING) {
            updateBattle();
        }
        else if (m_state == GameState::CHEST) {
            m_chestScreen.update();
        }
        else if (m_state == GameState::GARAGE) {
            m_garageScreen.update();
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
        else if (const auto* mouseRelease = event->getIf<sf::Event::MouseButtonReleased>()) {
            if (mouseRelease->button == sf::Mouse::Button::Left) {
                m_mouseControl.releaseShoot();
            }
        }
        else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
            bool isFighting = m_state == GameState::PLAYING && !m_isPaused && !m_intro.isActive();
            if (isFighting && wheel->wheel == sf::Mouse::Wheel::Vertical) {
                m_mouseControl.turnWheel(wheel->delta);
            }
        }
        else if (const auto* keyPress = event->getIf<sf::Event::KeyPressed>()) {
            bool isPaste = keyPress->control && keyPress->code == sf::Keyboard::Key::V;
            if (isPaste && m_state == GameState::ONLINE_MENU) {
                m_onlineMenu.paste(sf::Clipboard::getString().toAnsiString());
            }
            else {
                handleKey(keyPress->code);
            }
        }
        else if (const auto* text = event->getIf<sf::Event::TextEntered>()) {
            if (m_state == GameState::ONLINE_MENU) m_onlineMenu.typeCharacter(text->unicode);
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

    // Через мережу поле має бути в обох однакове, хоч монітори й різні.
    // Якщо воно іншої форми, ніж вікно, з боків лишаються чорні смуги (drawFieldEdges)
    if (m_mode == GameMode::ONLINE) {
        m_field = sf::FloatRect(center - ONLINE_FIELD / 2.0f, ONLINE_FIELD);
        float scale = std::max(ONLINE_FIELD.x / fieldSize.x, ONLINE_FIELD.y / fieldSize.y);
        m_view = sf::View(center, fieldSize * scale);
    }

    m_levelMap.setField(m_field);
    m_chestScreen.setField(m_field);
    m_garageScreen.setField(m_field);
    m_setupMenu.setField(m_field);
    m_onlineMenu.setField(m_field);
    m_lobby.setField(m_field);
    m_intro.setField(m_field);
    m_pauseMenu.setField(m_field);
    m_resultPanel.setField(m_field);
    m_fireGround.setField(m_field);

    placeBattleUi();
}

// Прив'язує елементи екрана бою до країв поля
void Game::placeBattleUi() {
    float left = m_field.position.x;
    float right = left + m_field.size.x;
    float top = m_field.position.y;
    float bottom = top + m_field.size.y;
    float centerX = m_field.getCenter().x;

    m_scoreText.setPosition({ centerX, top + 66.0f });
    m_scoreText.setOutlineThickness(2.0f);      // щоб читалося й на лаві
    m_scoreText.setOutlineColor(sf::Color::Black);
    m_winText.setPosition({ centerX, top + 110.0f });
    m_nextButton.setCenter({ centerX, bottom - 60.0f });

    m_player1.setNitroBarPosition({ left + 50.0f, bottom - 40.0f });
    m_player2.setNitroBarPosition({ right - 250.0f, bottom - 40.0f });
}

void Game::handleClick() {
    switch (m_state) {
    case GameState::MENU:
        if (m_campaignButton.contains(m_mousePos)) {
            openMap();
        }
        else if (m_friendButton.contains(m_mousePos)) {
            m_state = GameState::SETUP;
        }
        else if (m_onlineButton.contains(m_mousePos)) {
            m_onlineMenu.showChoice();
            m_state = GameState::ONLINE_MENU;
        }
        break;

    case GameState::ONLINE_MENU:
        handleOnlineMenuClick();
        break;

    case GameState::LOBBY:
        handleLobbyClick();
        break;

    case GameState::LEVEL_MAP:
        if (m_levelMap.isBackClicked(m_mousePos)) {
            m_state = GameState::MENU;
        }
        else if (m_levelMap.isGarageClicked(m_mousePos)) {
            m_state = GameState::GARAGE;
        }
        else if (auto level = m_levelMap.handleClick(m_mousePos)) {
            m_levelIndex = *level;
            startMatch(GameMode::CAMPAIGN);
        }
        break;

    case GameState::CHEST:
        if (auto index = m_chestScreen.handleClick(m_mousePos)) {
            // Нове дуло одразу ставимо на танк гравця
            WeaponCard card = m_progress.takeCard(*index);
            m_loadout1.weapon = card.weapon;
            m_loadout1.version = card.version;
            m_state = GameState::LEVEL_MAP;
        }
        break;

    case GameState::GARAGE:
        if (m_garageScreen.isBackClicked(m_mousePos)) {
            m_state = GameState::LEVEL_MAP;
        }
        else {
            m_garageScreen.handleClick(m_mousePos, m_loadout1);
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
    if (m_isPaused) {
        // Поки пауза, працюють лише кнопки її меню
        auto action = m_pauseMenu.handleClick(m_mousePos);
        if (action == PauseAction::CONTINUE) setPaused(false);
        if (action == PauseAction::RESTART) startMatch(m_mode);
        if (action == PauseAction::EXIT) {
            if (m_mode == GameMode::ONLINE) leaveOnline();
            else exitBattle();
        }
        return;
    }

    if (canPause() && m_pauseMenu.isPauseClicked(m_mousePos)) {
        setPaused(true);
    }
    else if (isMatchOver()) {
        if (auto button = m_resultPanel.handleClick(m_mousePos)) pressResultButton(*button);
    }
    else if (m_winner != 0 && m_nextButton.contains(m_mousePos)) {
        pressNextButton();
    }
    else {
        m_mouseControl.pressShoot();    // клацнули не по кнопці, отже це постріл
    }
}

// Клавіша Enter або нижня кнопка після раунду
void Game::pressNextButton() {
    if (isMatchOver()) {
        pressResultButton(ResultButton::MAIN);
    }
    else if (isOnlineGuest()) {
        m_link.send(createPacket(MessageType::NEXT_ROUND));     // раунд починає господар
    }
    else {
        startRound();
    }
}

// Після перемоги на рівні головна кнопка веде на мапу, а в решті випадків запускає матч ще раз.
// Друга кнопка - навпаки
void Game::pressResultButton(ResultButton button) {
    bool isMain = button == ResultButton::MAIN;
    if (m_mode == GameMode::ONLINE) {
        if (isMain) openLobby();
        else leaveOnline();
        return;
    }
    if (isMain == isLevelWon()) {
        exitBattle();
    }
    else {
        startMatch(m_mode);
    }
}

void Game::handleKey(sf::Keyboard::Key key) {
    if (m_state == GameState::GARAGE && key == sf::Keyboard::Key::Escape) {
        m_state = GameState::LEVEL_MAP;
    }
    if (m_state == GameState::ONLINE_MENU && key == sf::Keyboard::Key::Enter && m_onlineMenu.isTyping()) {
        joinOnline();
    }
    if (m_state != GameState::PLAYING) return;

    if (key == sf::Keyboard::Key::Escape || key == sf::Keyboard::Key::P) {
        if (canPause()) setPaused(!m_isPaused);
        return;
    }
    if (m_isPaused) return;

    if (key == sf::Keyboard::Key::Enter && m_winner != 0) {
        pressNextButton();
        return;
    }

    if (m_intro.isActive()) {
        // Enter пропускає заставку, решта клавіш поки не діє
        if (key == sf::Keyboard::Key::Enter && m_mode != GameMode::ONLINE) {
            m_intro.skip();
            placeTanksForIntro();
        }
        return;
    }

    if (key == m_controls1.laserToggle) {
        if (isOnlineGuest()) m_togglesLaser = true;     // приціл перемкне господар
        else m_player1.toggleLaser();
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
        m_player2.setLoadout(level.botLoadout, level.botTraits);
        m_map = createMap(level.map);
        m_pauseMenu.setExitLabel("MAP");
    }
    else {
        m_player2.setLoadout(m_loadout2);
        m_map = createMap(m_setupMenu.getMap());
        m_pauseMenu.setExitLabel("MENU");
    }
    m_pauseMenu.setOnline(false);

    m_fireGround.reset(m_map);
    m_electricGround.reset(m_map);
    m_wins1 = 0;
    m_wins2 = 0;
    updateScoreText();
    startRound();
}

// Новий раунд: танки цілі й на своїх місцях, рахунок і карта ті самі
void Game::startRound() {
    // Точне місце щокадру задає заставка (placeTanksForIntro)
    m_player1.reset(m_field.getCenter());
    m_player2.reset(m_field.getCenter());

    m_bot.reset(getLevels()[m_levelIndex].botSkill);
    m_fireGround.startRound();
    m_electricGround.startRound(m_map);
    m_fireBoss.reset(isBossFight(Theme::FIRE));
    m_electricBoss.reset(isBossFight(Theme::ELECTRIC));
    m_mouseControl.reset();
    m_winner = 0;
    m_isPaused = false;
    m_state = GameState::PLAYING;

    startIntro();
    placeTanksForIntro();

    if (isOnlineHost()) {
        m_remoteInput.reset();
        sf::Packet packet = createPacket(MessageType::START_ROUND);
        packet << StartRoundMessage{ static_cast<std::uint32_t>(m_wins1), static_cast<std::uint32_t>(m_wins2) };
        m_link.send(packet);
    }
}

// Готує написи на табличці
void Game::startIntro() {
    int round = m_wins1 + m_wins2 + 1;
    bool isFinal = m_wins1 == WINS_NEEDED - 1 && m_wins2 == WINS_NEEDED - 1;
    std::string title = isFinal ? "FINAL ROUND" : "ROUND " + std::to_string(round);

    std::string subtitle = "FIRST TO " + std::to_string(WINS_NEEDED) + " WINS";
    if (isBossFight()) {
        subtitle = "BOSS FIGHT";
    }
    else if (m_mode == GameMode::CAMPAIGN) {
        subtitle = "LEVEL " + std::to_string(getLevelNumber(m_levelIndex));
    }

    m_intro.start(title, subtitle, isBossFight());
}

// Танки виїжджають з-за країв поля один одному назустріч, а дула повертаються на суперника
void Game::placeTanksForIntro() {
    const float startOffset = 100.0f;       // де танк починає бій: відстань від краю поля
    const float driveDistance = 170.0f;     // звідки виїжджає: на стільки далі, вже за екраном

    float drive = m_intro.getDrivePart();
    float edgeDistance = startOffset - driveDistance * (1.0f - drive);
    bool isMoving = drive < 1.0f;

    float left = m_field.position.x;
    float right = left + m_field.size.x;
    float centerY = m_field.getCenter().y;

    // Кути: 180 - вгору, 270 - праворуч, 90 - ліворуч
    float turn = 90.0f * m_intro.getTurretPart();
    m_player1.place({ left + edgeDistance, centerY }, sf::degrees(270.0f), sf::degrees(180.0f + turn), isMoving);
    m_player2.place({ right - edgeDistance, centerY }, sf::degrees(90.0f), sf::degrees(180.0f - turn), isMoving);
}

// Після матчу зупиняти вже нічого
bool Game::canPause() const {
    return !isMatchOver();
}

void Game::setPaused(bool isPaused) {
    m_isPaused = isPaused;
    m_mouseControl.reset();
    if (m_mode == GameMode::ONLINE) return;     // меню відкрите, але бій триває

    if (isPaused) {
        m_player1.pauseSounds();
        m_player2.pauseSounds();
    }
    else {
        m_player1.resumeSounds();
        m_player2.resumeSounds();
    }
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
    if (m_mode == GameMode::ONLINE) {
        int me = m_link.isHost() ? 1 : 2;
        return player == me ? "YOU" : "FRIEND";
    }
    if (player == 1) return "PLAYER 1";
    if (m_mode == GameMode::TWO_PLAYERS) return "PLAYER 2";
    return isBossFight() ? "BOSS" : "BOT";
}

bool Game::isBossFight() const {
    return m_mode == GameMode::CAMPAIGN && getLevels()[m_levelIndex].isBoss;
}

bool Game::isBossFight(Theme theme) const {
    return isBossFight() && getChapters()[getChapterIndex(m_levelIndex)].theme == theme;
}

// Чи пройдено рівень щойно закінченим матчем
bool Game::isLevelWon() const {
    return m_mode == GameMode::CAMPAIGN && m_wins1 == WINS_NEEDED;
}

// На мапу, а якщо є невідкрита скриня, то спершу до неї
void Game::openMap() {
    if (m_progress.hasChest()) {
        m_chestScreen.start(m_progress.getChestCards());
        m_state = GameState::CHEST;
    }
    else {
        m_state = GameState::LEVEL_MAP;
    }
}

void Game::exitBattle() {
    m_player1.stopSounds();
    m_player2.stopSounds();
    m_winner = 0;
    m_isPaused = false;
    if (m_mode == GameMode::CAMPAIGN) {
        openMap();
    }
    else {
        m_state = GameState::SETUP;
    }
}

void Game::updateBattle() {
    bool isOnline = m_mode == GameMode::ONLINE;
    if (m_isPaused && !isOnline) return;    // нічого не оновлюємо - усе завмерло

    bool wasIntro = m_intro.isActive();
    m_intro.update();           // і після початку бою: ще мить видно FIGHT!
    if (wasIntro) {
        placeTanksForIntro();
        updateHazards();           // вогонь на карті живе вже під час заставки
        return;
    }
    if (isOnlineGuest()) {
        updateGuestBattle();
        return;
    }

    checkWinner();
    updateNextRound();
    if (isOnline && m_intro.isActive()) return;     // щойно почався новий раунд, стан старого вже не надсилаємо
    if (isMatchOver()) m_resultPanel.update();

    TankInput input1 = readMyInput();
    m_player1.update(input1, m_map.obstacles, m_field, m_player2);

    TankInput input2;
    if (m_mode == GameMode::CAMPAIGN) {
        input2 = m_bot.decide(m_player2, m_player1, m_map, m_field);
    }
    else if (isOnline) {
        InputMessage message = m_remoteInput.take();
        if (message.togglesLaser) m_player2.toggleLaser();
        input2 = message.input;
    }
    else {
        input2 = readKeyboard(m_controls2);
    }
    m_player2.update(input2, m_map.obstacles, m_field, m_player1);

    // Спершу блискавки: якщо пара влучила, її кулі вже не ранять окремо
    handleArcHits(m_player1, m_player2);
    handleArcHits(m_player2, m_player1);
    handleBulletHits(m_player1, m_player2);
    handleBulletHits(m_player2, m_player1);

    updateHazards();
    if (isOnline) sendSnapshot();
}

// Під час заставки і після кінця раунду вогонь горить, а струм б'є, але не ранить
void Game::updateHazards() {
    bool canHurt = m_winner == 0 && !m_intro.isActive();
    m_fireBoss.update(m_player2, m_player1, m_fireGround, canHurt);
    m_fireGround.update(m_player1, m_player2, canHurt);
    m_electricBoss.update(m_player2, m_bot, m_player1, m_map, canHurt);
    m_electricGround.update(m_map, m_player1, m_player2, canHurt);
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

    // Переможець більше не горить, щоб не загинути вже після перемоги
    m_player1.extinguish();
    m_player2.extinguish();

    if (winner == 1) {
        m_wins1++;
    }
    else {
        m_wins2++;
    }
    updateScoreText();

    if (isMatchOver()) {
        showResult();
    }
    else {
        std::string name = getPlayerName(winner);
        m_winText.setString(name + (name == "YOU" ? " WIN" : " WINS") + " THE ROUND");
        centerOrigin(m_winText);
    }

    // Звук перемоги - лише за виграний матч. Програний ботові матч звучить як звичайний раунд
    bool isMatchLost = (m_mode == GameMode::CAMPAIGN && winner == 2)
        || (m_mode == GameMode::ONLINE && getPlayerName(winner) != "YOU");
    if (isMatchOver() && !isMatchLost) {
        m_matchWinSound.play();
    }
    else {
        m_roundEndSound.play();
    }
    m_nextRoundTime = NEXT_ROUND_DELAY;
    updateNextButton();
}

// Готує табличку з підсумком матчу
void Game::showResult() {
    const sf::Color gold(255, 200, 90);
    const sf::Color red(235, 70, 50);
    std::string score = std::to_string(m_wins1) + " : " + std::to_string(m_wins2);

    if (m_mode == GameMode::ONLINE) {
        showOnlineResult();
    }
    else if (m_mode == GameMode::TWO_PLAYERS) {
        m_resultPanel.show(getPlayerName(m_winner) + " WINS", gold, "Rounds " + score, "PLAY AGAIN", "MENU");
    }
    else if (isLevelWon()) {
        std::string reward = giveReward();      // спершу нагорода: вона може додати скриню
        m_resultPanel.show(isBossFight() ? "BOSS DEFEATED" : "VICTORY", gold,
            reward.empty() ? "Rounds " + score : reward,
            m_progress.hasChest() ? "OPEN THE CHEST" : "TO THE MAP", "PLAY AGAIN");
    }
    else {
        m_resultPanel.show("DEFEAT", red, "Rounds " + score, "PLAY AGAIN", "TO THE MAP");
    }
}

// Записує пройдений рівень і повертає напис про нагороду. Порожній, якщо нагороди немає
std::string Game::giveReward() {
    bool isFirstWin = m_levelIndex == m_progress.getCompleted();
    bool isPerfect = m_wins2 == 0;      // суперник не виграв жодного раунду
    int coins = m_progress.finishLevel(m_levelIndex, isPerfect);

    if (isFirstWin) m_levelMap.playUnlock();
    m_levelMap.waitForPlayer();

    if (coins > 0) {
        return "+" + std::to_string(coins) + " COINS" + (isPerfect ? "   PERFECT!" : "");
    }
    return isBossFight() && isFirstWin ? "THE CHEST IS YOURS" : "";
}

// Відлік до наступного раунду. Після кінця матчу нічого не запускаємо: вирішує гравець
void Game::updateNextRound() {
    if (m_winner == 0 || isMatchOver()) return;

    m_nextRoundTime -= FRAME_TIME;
    if (m_nextRoundTime <= 0.0f && !isOnlineGuest()) {
        startRound();
    }
    else {
        updateNextButton();
    }
}

void Game::updateNextButton() {
    // ceil округлює вгору: 2.3 секунди показуємо як 3
    int seconds = std::max(static_cast<int>(std::ceil(m_nextRoundTime)), 0);
    m_nextButton.setLabel("NEXT ROUND (" + std::to_string(seconds) + ")");
}

// Йдемо від кулі до кулі маленькими кроками: чи є на цьому відрізку танк
void Game::handleArcHits(Tank& shooter, Tank& target) {
    // Трохи більший за танк прямокутник, бо кулі мають свій розмір
    sf::FloatRect bounds = target.getBounds();
    const sf::Vector2f margin(6.0f, 6.0f);
    bounds.position -= margin;
    bounds.size += margin * 2.0f;

    for (auto [first, second] : shooter.getArcs()) {
        sf::Vector2f start = first->getPosition();
        sf::Vector2f line = second->getPosition() - start;
        int count = static_cast<int>(line.length() / 4.0f) + 1;

        for (int i = 0; i <= count; ++i) {
            sf::Vector2f point = start + line * (static_cast<float>(i) / static_cast<float>(count));
            if (!bounds.contains(point)) continue;

            // Після перемоги блискавки, що ще летять, уже не ранять
            if (m_winner == 0) {
                target.takeDamage(shooter.getDamage() * 2.0f);
            }
            shooter.createSparks(point, sf::Color(130, 210, 255), 24);
            first->destroy();
            second->destroy();
            break;
        }
    }
}

// Згорілий танк теж зупиняє кулі. Шкоди йому вже немає: про це дбає takeDamage()
void Game::handleBulletHits(Tank& shooter, Tank& target) {
    for (auto& bullet : shooter.getBullets()) {
        if (!bullet.isAlive()) continue;

        if (bullet.getBounds().findIntersection(target.getBounds())) {
            // Після перемоги кулі, що ще летять, уже не ранять
            bool isArmorHit = false;
            if (m_winner == 0) {
                isArmorHit = target.takeBullet(bullet.getDamage(), bullet.getVelocity());
                if (shooter.usesEmp()) target.hitByEmp(bullet.getPairId());
            }
            // Від плит летять білі іскри, від голого корпусу червоні
            shooter.createSparks(bullet.getPosition(), isArmorHit ? sf::Color(255, 240, 190) : sf::Color(255, 50, 50),
                isArmorHit ? 18 : 12);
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
    case GameState::CHEST:
        m_chestScreen.draw(m_window, m_mousePos);
        break;
    case GameState::GARAGE:
        m_garageScreen.draw(m_window, m_mousePos, m_loadout1, m_progress.getCoins());
        break;
    case GameState::SETUP:
        m_setupMenu.draw(m_window, m_mousePos, m_loadout1, m_loadout2);
        break;
    case GameState::ONLINE_MENU:
        m_onlineMenu.draw(m_window, m_mousePos);
        break;
    case GameState::LOBBY:
        m_lobby.draw(m_window, m_mousePos, m_loadout1);
        break;
    case GameState::PLAYING:
        drawBattle();
        if (m_mode == GameMode::ONLINE) drawFieldEdges();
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

    m_onlineButton.updateHover(m_mousePos, sf::Color(80, 80, 80), sf::Color(110, 110, 110));
    m_onlineButton.draw(m_window);
}

void Game::drawBattle() {
    if (m_map.isSteel) drawGround();
    m_fireGround.drawFloor(m_window);
    m_fireBoss.draw(m_window);
    m_electricGround.drawFloor(m_window, m_map);
    for (const auto& block : m_map.obstacles) {
        drawBlock(block);
    }

    m_player1.draw(m_window);
    m_player2.draw(m_window);
    m_fireGround.drawFlames(m_window);
    m_electricGround.drawBolts(m_window, m_map);
    m_electricBoss.draw(m_window);
    drawBushes();       // після танків, щоб кущі їх закривали

    if (canPause()) {
        m_pauseMenu.drawPauseButton(m_window, m_mousePos);
    }
    m_window.draw(m_scoreText);
    if (!m_intro.isActive() && m_winner == 0) {
        m_fireGround.drawTimer(m_window);
        m_electricBoss.drawHint(m_window, m_scoreText.getPosition() + sf::Vector2f(0.0f, 34.0f));
    }
    m_intro.draw(m_window);

    if (isMatchOver()) {
        m_resultPanel.draw(m_window, m_mousePos);
    }
    else if (m_winner != 0) {
        m_window.draw(m_winText);
        m_nextButton.updateHover(m_mousePos, GREEN, GREEN_HOVERED);
        m_nextButton.draw(m_window);
    }

    if (m_isPaused) {
        m_pauseMenu.draw(m_window, m_mousePos);
    }
}

// Підлога зі сталевих плит, трохи темніша, ніж на мапі рівнів, щоб танки було добре видно
void Game::drawGround() {
    sf::Sprite plates(m_resources.steelPlates, sf::IntRect({ 0, 0 }, sf::Vector2i(m_field.size) + sf::Vector2i(1, 1)));
    plates.setPosition(m_field.position);
    switch (m_map.theme) {
    case Theme::FIRE: plates.setColor(sf::Color(200, 160, 148)); break;
    case Theme::ELECTRIC: plates.setColor(sf::Color(150, 185, 215)); break;
    default: plates.setColor(sf::Color(215, 218, 225)); break;
    }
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

        // Свій кущ стає напівпрозорим, щоб гравець бачив себе.
        // Коли двоє грають за одним комп'ютером, екран спільний, тому там кущі ховають обох однаково
        float distance = (getMyTank().getPosition() - bush.center).length();
        if (m_mode != GameMode::TWO_PLAYERS && distance < bush.radius) {
            sprite.setColor(sf::Color(255, 255, 255, 120));
        }
        m_window.draw(sprite);
    }
}
