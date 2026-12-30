#include "net_link.h"
#include "net_messages.h"
#include <algorithm>

namespace {
    const float CONNECT_TIME = 8.0f;        // стільки секунд намагаємося під'єднатися
    const float SILENCE_TIME = 10.0f;       // друг мовчить стільки секунд - зв'язок втрачено
    const float PING_TIME = 1.0f;
    const std::size_t MAX_OUTGOING = 8;     // більше пакетів у черзі - мережа не встигає
}

bool NetLink::host() {
    close();
    m_error.clear();
    m_isHost = true;

    if (!m_isListening) {
        m_listener.setBlocking(false);
        m_isListening = m_listener.listen(PORT) == sf::Socket::Status::Done;
    }
    if (!m_isListening) {
        m_error = "PORT IS BUSY. IS THE GAME ALREADY OPEN?";
        return false;
    }
    m_state = State::WAITING;
    return true;
}

void NetLink::join(sf::IpAddress address) {
    close();
    m_error.clear();
    m_isHost = false;

    // Без блокування connect() лише починає з'єднання, а чи вдалося, перевіряє update()
    m_socket.setBlocking(false);
    sf::Socket::Status status = m_socket.connect(address, PORT);
    m_state = State::CONNECTING;
    m_connectClock.restart();

    if (status == sf::Socket::Status::Error || status == sf::Socket::Status::Disconnected) {
        fail("CAN'T CONNECT. CHECK THE IP ADDRESS");
    }
}

void NetLink::close() {
    m_socket.disconnect();
    m_outgoing.clear();
    m_incoming.clear();
    m_state = State::CLOSED;
}

void NetLink::fail(const std::string& error) {
    close();
    m_error = error;
}

void NetLink::onConnected() {
    m_socket.setBlocking(false);
    m_state = State::CONNECTED;
    m_receiveClock.restart();
    m_pingClock.restart();
}

// Порт відкритий і тоді, коли ми вже нікого не чекаємо. Хто постукав зараз, той дістане відмову:
// його сокет закриється сам, щойно зникне змінна guest
void NetLink::refuseGuests() {
    if (!m_isListening || m_state == State::WAITING) return;
    sf::TcpSocket guest;
    (void)m_listener.accept(guest);
}

// Чи з'єднання справді вже є: тоді в сокет можна писати.
// Самої адреси друга мало: Windows знає її відразу після connect(), коли друг ще не відповів
bool NetLink::isSocketReady() {
    sf::SocketSelector selector;
    selector.add(m_socket, sf::SocketSelector::Send);
    // Нуль означав би "чекай скільки завгодно", тому беремо найменший час
    return selector.wait(sf::microseconds(1)) && m_socket.getRemoteAddress().has_value();
}

void NetLink::update() {
    refuseGuests();
    if (m_state == State::WAITING) {
        if (m_listener.accept(m_socket) == sf::Socket::Status::Done) {
            onConnected();
        }
    }
    else if (m_state == State::CONNECTING) {
        if (isSocketReady()) {
            onConnected();
        }
        else if (m_connectClock.getElapsedTime().asSeconds() > CONNECT_TIME) {
            fail("NO ANSWER. CHECK THE IP AND THE FIREWALL");
        }
    }

    if (m_state != State::CONNECTED) return;

    if (m_pingClock.getElapsedTime().asSeconds() > PING_TIME) {
        m_pingClock.restart();
        send(createPacket(MessageType::PING), true);
    }
    receivePackets();
    if (m_state == State::CONNECTED) sendPackets();
}

void NetLink::receivePackets() {
    // Поки вікно гри перетягують мишею, воно завмирає. Час завмирання - не вина друга,
    // тому спершу читаємо все, що прийшло, і лише потім дивимося, чи довго він мовчить
    while (true) {
        sf::Packet packet;
        sf::Socket::Status status = m_socket.receive(packet);

        if (status == sf::Socket::Status::Done) {
            m_receiveClock.restart();
            m_incoming.push_back(std::move(packet));
        }
        else if (status == sf::Socket::Status::Disconnected || status == sf::Socket::Status::Error) {
            // Останні повідомлення ще можуть чекати на читання, але без друга вони вже ні до чого
            fail("YOUR FRIEND LEFT THE GAME");
            return;
        }
        else {
            break;                      // NotReady або Partial: решта прийде пізніше
        }
    }

    if (m_receiveClock.getElapsedTime().asSeconds() > SILENCE_TIME) {
        fail("CONNECTION LOST");
    }
}

void NetLink::sendPackets() {
    while (!m_outgoing.empty()) {
        sf::Socket::Status status = m_socket.send(m_outgoing.front());

        if (status == sf::Socket::Status::Done) {
            m_outgoing.pop_front();
        }
        else if (status == sf::Socket::Status::Disconnected || status == sf::Socket::Status::Error) {
            fail("YOUR FRIEND LEFT THE GAME");
            return;
        }
        else {
            break;      // пакет відправлено не весь: наступного разу SFML продовжить з того самого місця
        }
    }
}

void NetLink::send(const sf::Packet& packet, bool canSkip) {
    if (m_state != State::CONNECTED) return;
    if (canSkip && m_outgoing.size() >= MAX_OUTGOING) return;
    m_outgoing.push_back(packet);
}

std::optional<sf::Packet> NetLink::receive() {
    if (m_incoming.empty()) return std::nullopt;

    sf::Packet packet = std::move(m_incoming.front());
    m_incoming.pop_front();
    return packet;
}

std::vector<std::string> NetLink::getMyAddresses() {
    std::vector<std::string> addresses;
    auto add = [&addresses](const sf::IpAddress& address) {
        std::string text = address.toString();
        bool isIpV4 = text.find(':') == std::string::npos;
        bool isLocal = text.rfind("127.", 0) == 0 || text.rfind("169.254.", 0) == 0 || text == "0.0.0.0";
        bool isKnown = std::find(addresses.begin(), addresses.end(), text) != addresses.end();
        if (isIpV4 && !isLocal && !isKnown) addresses.push_back(text);
    };

    // Спеціальне ім'я: Windows відповідає на нього списком усіх адрес цього комп'ютера
    if (auto all = sf::Dns::resolve("..localmachine")) {
        for (const auto& address : *all) add(address);
    }
    if (auto address = sf::IpAddress::getLocalAddress()) add(*address);

    // Radmin VPN роздає адреси, що починаються з 26. Вони першими
    std::stable_partition(addresses.begin(), addresses.end(), [](const std::string& text) {
        return text.rfind("26.", 0) == 0;
    });
    if (addresses.size() > 4) addresses.resize(4);
    return addresses;
}
