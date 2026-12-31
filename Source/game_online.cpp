// Методи класу Game для гри з другом через мережу.
//
// Бій рахує лише господар. Друг щокадру шле йому натиснуті кнопки, а назад отримує стан бою
// і малює його. Тому обидва завжди бачать той самий результат: влучила куля чи ні, вирішує один комп'ютер.
// Єдиний виняток - свій танк: друг рухає його відразу, а коли приходить стан, виправляє (applySnapshot)
#include "game.h"
#include <cstdlib>
#include <utility>

namespace {
    const std::size_t MAX_SENT_INPUTS = 120;    // дві секунди без відповіді - далі передбачати немає сенсу
}

// --- З'ЄДНАННЯ ---

// Щокадру, на будь-якому екрані
void Game::updateOnline() {
    bool wasClosed = m_link.getState() == NetLink::State::CLOSED;
    bool wasConnected = m_link.isConnected();
    m_link.update();
    if (wasClosed) return;

    if (!wasConnected && m_link.isConnected()) {
        m_isGreeted = false;
        sf::Packet packet = createPacket(MessageType::HELLO);
        packet << NET_VERSION;
        m_link.send(packet);
    }

    while (auto packet = m_link.receive()) {
        handleMessage(*packet);
    }
    if (m_state == GameState::LOBBY) sendLobby();

    // З'єднання могло закритися і в update(), і під час читання повідомлень
    if (m_link.getState() == NetLink::State::CLOSED && !m_link.getError().empty()) {
        leaveOnline(m_link.getError());
    }
}

// Закриває з'єднання і повертається на екран пошуку друга. message - що сталося
void Game::leaveOnline(const std::string& message) {
    std::string text = message;         // копія: close() очищає те, на що message може посилатися
    m_link.close();
    m_player1.stopSounds();
    m_player2.stopSounds();
    m_isPaused = false;
    m_winner = 0;
    m_mode = GameMode::CAMPAIGN;
    handleResize(m_window.getSize());   // поле знову за формою вікна

    if (m_state != GameState::ONLINE_MENU) {
        revealScreen();
        m_onlineMenu.open();
        m_state = GameState::ONLINE_MENU;
    }
    m_onlineMenu.showChoice(text);
}

// Екран змінився відразу, бо чекати не можна: другові теж треба знати, де ми.
// Тому перехід лише відкриває новий екран. Після бою - воротами
void Game::revealScreen() {
    m_transition.reveal(m_state == GameState::PLAYING ? TransitionStyle::GATES : TransitionStyle::FADE);
}

void Game::handleOnlineMenuClick() {
    auto action = m_onlineMenu.handleClick(m_mousePos);
    if (!action) return;

    switch (*action) {
    case OnlineAction::HOST:
        if (m_link.host()) m_onlineMenu.showWaiting(NetLink::getMyAddresses());
        else m_onlineMenu.showChoice(m_link.getError());
        break;
    case OnlineAction::JOIN:
        joinOnline();
        break;
    case OnlineAction::CANCEL:
        m_link.close();
        m_onlineMenu.showChoice();
        break;
    case OnlineAction::BACK:
        m_link.close();
        openScreen(GameState::MENU);
        break;
    }
}

void Game::joinOnline() {
    auto address = sf::IpAddress::fromString(m_onlineMenu.getAddress());
    if (!address) {
        m_onlineMenu.showChoice("THIS IS NOT AN IP ADDRESS");
        return;
    }
    m_onlineMenu.showConnecting();
    m_link.join(*address);
    if (m_link.getState() == NetLink::State::CLOSED) m_onlineMenu.showChoice(m_link.getError());
}

// --- ВИБІР ТАНКІВ ---

void Game::openLobby() {
    m_player1.stopSounds();
    m_player2.stopSounds();
    m_winner = 0;
    m_isPaused = false;
    m_mode = GameMode::CAMPAIGN;        // поки не бій, поле звичайне, за формою вікна
    handleResize(m_window.getSize());

    m_lobby.open(m_link.isHost());
    m_sentLobby.loadout.skin = m_loadout1.skin + 1;     // відрізняється від справжнього, тому sendLobby() надішле все
    revealScreen();
    m_state = GameState::LOBBY;
}

void Game::handleLobbyClick() {
    if (m_lobby.isLeaveClicked(m_mousePos)) {
        leaveOnline();
    }
    else if (m_lobby.handleClick(m_mousePos, m_loadout1)) {
        startOnlineMatch();
    }
}

// Розповідає другові про мій танк, карту й готовність, але лише коли щось змінилося
void Game::sendLobby() {
    LobbyMessage lobby{ m_loadout1, static_cast<std::uint32_t>(m_lobby.getMap()), m_lobby.isReady() };
    const Loadout& sent = m_sentLobby.loadout;
    bool isSameTank = sent.weapon == lobby.loadout.weapon && sent.version == lobby.loadout.version
        && sent.hull == lobby.loadout.hull && sent.skin == lobby.loadout.skin;
    if (isSameTank && m_sentLobby.map == lobby.map && m_sentLobby.isReady == lobby.isReady) return;

    sf::Packet packet = createPacket(MessageType::LOBBY);
    packet << lobby;
    m_link.send(packet);
    m_sentLobby = lobby;
}

// --- ПОВІДОМЛЕННЯ ---

void Game::handleMessage(sf::Packet& packet) {
    std::uint8_t number = 0;
    packet >> number;
    auto type = static_cast<MessageType>(number);

    // Перше повідомлення завжди HELLO. Інакше це не наша гра або інша її версія
    if (!m_isGreeted) {
        std::uint32_t version = 0;
        packet >> version;
        if (!packet || type != MessageType::HELLO || version != NET_VERSION) {
            leaveOnline("YOUR FRIEND HAS ANOTHER VERSION OF THE GAME");
            return;
        }
        m_isGreeted = true;
        openLobby();
        return;
    }

    switch (type) {
    case MessageType::LOBBY: {
        LobbyMessage message;
        if (!(packet >> message)) break;
        m_lobby.setFriend(message.loadout, message.isReady);
        if (!m_link.isHost()) m_lobby.setMap(message.map);
        break;
    }
    case MessageType::START_MATCH: {
        StartMatchMessage message;
        if (packet >> message && !m_link.isHost()) prepareOnlineMatch(message);
        break;
    }
    case MessageType::START_ROUND: {
        StartRoundMessage message;
        if (!(packet >> message) || !isOnlineGuest()) break;
        m_wins1 = static_cast<int>(message.wins1);
        m_wins2 = static_cast<int>(message.wins2);
        updateScoreText();
        m_snapshots.reset();
        m_sentInputs.clear();
        m_togglesLaser = false;
        startRound();
        break;
    }
    case MessageType::SNAPSHOT: {
        SnapshotMessage message;
        // Якщо друг уже повернувся до вибору танків, старий бій йому не потрібен
        if (packet >> message && isOnlineGuest() && m_state == GameState::PLAYING) m_snapshots.add(message);
        break;
    }
    case MessageType::INPUT: {
        InputMessage message;
        if (packet >> message && isOnlineHost() && !m_intro.isActive()) m_remoteInput.add(message);
        break;
    }
    case MessageType::NEXT_ROUND:
        if (isOnlineHost() && m_state == GameState::PLAYING && m_winner != 0 && !isMatchOver()) startRound();
        break;
    default:
        break;      // PING: досить того, що він прийшов
    }
}

// --- БІЙ ---

// Господар натиснув BATTLE!
void Game::startOnlineMatch() {
    // Випадкову карту вибирає господар, інакше в кожного була б своя
    std::size_t map = m_lobby.getMap();
    if (static_cast<MapType>(map) == MapType::RANDOM) {
        map = static_cast<std::size_t>(std::rand()) % static_cast<std::size_t>(MapType::RANDOM);
    }

    StartMatchMessage message{ m_loadout1, m_lobby.getFriendLoadout(), static_cast<std::uint32_t>(map) };
    // Однакові кольори на полі не відрізнити, тому друг дістає інший
    if (message.loadout1.skin == message.loadout2.skin) {
        message.loadout2.skin = message.loadout1.skin == RED_SKIN ? BLUE_SKIN : RED_SKIN;
    }
    sf::Packet packet = createPacket(MessageType::START_MATCH);
    packet << message;
    m_link.send(packet);

    prepareOnlineMatch(message);
    startRound();           // він же надсилає другові START_ROUND
}

// Однаково для обох: танки, карта, рахунок 0:0
void Game::prepareOnlineMatch(const StartMatchMessage& message) {
    m_transition.reveal(TransitionStyle::GATES);
    m_mode = GameMode::ONLINE;
    handleResize(m_window.getSize());   // поле, однакове для обох

    m_player1.setLoadout(message.loadout1);
    m_player2.setLoadout(message.loadout2);
    m_map = createMap(static_cast<MapType>(message.map));
    m_fireGround.reset(m_map);
    m_electricGround.reset(m_map);
    m_pauseMenu.setOnline(true);
    m_pauseMenu.setExitLabel("LEAVE");

    m_lobby.setFriend(m_link.isHost() ? message.loadout2 : message.loadout1, false);    // після матчу хай підтвердить знову
    m_wins1 = 0;
    m_wins2 = 0;
    updateScoreText();
}

// Клавіші й миша цього комп'ютера. Через мережу - лише поки вікно гри активне:
// інакше, відповідаючи другові в чаті, гравець заодно керував би танком
TankInput Game::readMyInput() {
    TankInput input;
    bool isListening = m_mode != GameMode::ONLINE || (m_window.hasFocus() && !m_isPaused);
    if (isListening) {
        input = readKeyboard(m_controls1);
        m_mouseControl.addTo(input);
    }
    return input;
}

void Game::sendSnapshot() {
    SnapshotMessage snapshot;
    snapshot.lastInput = m_remoteInput.getLastNumber();
    snapshot.winner = static_cast<std::uint8_t>(m_winner);
    snapshot.tank1 = m_player1.getState();
    snapshot.tank2 = m_player2.getState();
    snapshot.fireTime = m_fireGround.getTime();
    snapshot.roundTime = m_fireGround.getRoundTime();
    snapshot.electricTime = m_electricGround.getTime();

    sf::Packet packet = createPacket(MessageType::SNAPSHOT);
    packet << snapshot;
    m_link.send(packet, true);
}

// Кадр бою на комп'ютері друга
void Game::updateGuestBattle() {
    InputMessage message{ ++m_inputNumber, readMyInput(), m_togglesLaser };
    m_togglesLaser = false;
    sf::Packet packet = createPacket(MessageType::INPUT);
    packet << message;
    m_link.send(packet);
    m_sentInputs.push_back(message);
    if (m_sentInputs.size() > MAX_SENT_INPUTS) m_sentInputs.pop_front();

    // Зазвичай приходить один стан за кадр. Якщо назбиралося більше, наздоганяємо
    bool hasNewState = false;
    do {
        auto snapshot = m_snapshots.take();
        if (!snapshot) break;
        applySnapshot(*snapshot);
        hasNewState = true;
    } while (m_snapshots.isLate());

    // Свіжого стану немає: свій танк однаково їде далі
    if (!hasNewState) m_player2.predict(message.input, m_map.obstacles, m_field, m_player1);

    m_player1.updateEffects(m_map.obstacles, m_field, m_player2, hasNewState);
    m_player2.updateEffects(m_map.obstacles, m_field, m_player1, hasNewState);
    updateHazards();
    updateNextRound();
    if (isMatchOver()) m_resultPanel.update();
}

void Game::applySnapshot(const SnapshotMessage& snapshot) {
    m_player1.applyState(snapshot.tank1, m_player2);
    m_player2.applyState(snapshot.tank2, m_player1);
    m_fireGround.setTime(snapshot.fireTime, snapshot.roundTime);
    m_electricGround.setTime(snapshot.electricTime);

    // Цей стан трохи застарів: поки він ішов сюди, я вже натиснув інші кнопки.
    // Викидаємо ті, що господар врахував, а решту програємо ще раз від правильного місця.
    // Виходить те саме місце, де танк уже стоїть на екрані, тому ривків не видно
    while (!m_sentInputs.empty() && m_sentInputs.front().number <= snapshot.lastInput) {
        m_sentInputs.pop_front();
    }
    for (const auto& sent : m_sentInputs) {
        m_player2.predict(sent.input, m_map.obstacles, m_field, m_player1);
    }

    if (snapshot.winner != 0 && m_winner == 0) {
        Tank& loser = snapshot.winner == 1 ? m_player2 : m_player1;
        loser.stopSounds();
        setWinner(snapshot.winner);
    }
}

void Game::showOnlineResult() {
    bool isWon = getPlayerName(m_winner) == "YOU";
    std::string score = std::to_string(m_wins1) + " : " + std::to_string(m_wins2);
    m_resultPanel.show(isWon ? "VICTORY" : "DEFEAT", isWon ? sf::Color(255, 200, 90) : sf::Color(235, 70, 50),
        "Rounds " + score, "TO THE LOBBY", "LEAVE");
}

// Закриває чорним усе, що видно за межами поля, коли монітор іншої форми, ніж 16:9
void Game::drawFieldEdges() {
    sf::Vector2f start = m_view.getCenter() - m_view.getSize() / 2.0f;
    sf::Vector2f size = m_view.getSize();
    sf::Vector2f gap = m_field.position - start;

    auto drawEdge = [this](sf::Vector2f position, sf::Vector2f edgeSize) {
        sf::RectangleShape edge(edgeSize);
        edge.setPosition(position);
        edge.setFillColor(sf::Color::Black);
        m_window.draw(edge);
    };
    if (gap.x > 0.5f) {
        drawEdge(start, { gap.x, size.y });
        drawEdge({ m_field.position.x + m_field.size.x, start.y }, { gap.x, size.y });
    }
    if (gap.y > 0.5f) {
        drawEdge(start, { size.x, gap.y });
        drawEdge({ start.x, m_field.position.y + m_field.size.y }, { size.x, gap.y });
    }
}
