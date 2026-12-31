#ifndef NET_LINK_H
#define NET_LINK_H

#include <SFML/Network.hpp>
#include <SFML/System/Clock.hpp>
#include <deque>
#include <optional>
#include <string>
#include <vector>

// З'єднання між двома іграми. Нічого не знає про танки: лише доставляє пакети.
// Ніколи не чекає (не блокує), тому гра не завмирає, поки друг під'єднується
class NetLink {
public:
    enum class State {
        CLOSED,
        WAITING,                        // господар чекає на друга
        CONNECTING,                     // друг стукає до господаря
        CONNECTED
    };

private:
    State m_state = State::CLOSED;
    bool m_isHost = false;
    std::string m_error;                // чому з'єднання закрилося. Порожній, якщо закрили самі
    sf::TcpListener m_listener;
    bool m_isListening = false;         // порт відкриваємо один раз: щойно закритий система може якийсь час не віддавати
    sf::TcpSocket m_socket;
    std::deque<sf::Packet> m_outgoing;  // ще не відправлені
    std::deque<sf::Packet> m_incoming;  // отримані, але ще не прочитані грою
    sf::Clock m_connectClock;
    sf::Clock m_receiveClock;           // скільки часу друг мовчить
    sf::Clock m_pingClock;

    void refuseGuests();
    bool isSocketReady();
    void onConnected();
    void fail(const std::string& error);
    void receivePackets();
    void sendPackets();

public:
    static constexpr unsigned short PORT = 26777;

    bool host();                        // false, якщо порт уже зайнятий
    void join(sf::IpAddress address);
    void close();
    void update();                      // викликати щокадру

    // canSkip: якщо мережа не встигає, такий пакет краще викинути, бо за ним прийде свіжіший
    void send(const sf::Packet& packet, bool canSkip = false);
    std::optional<sf::Packet> receive();

    State getState() const { return m_state; }
    bool isConnected() const { return m_state == State::CONNECTED; }
    bool isHost() const { return m_isHost; }
    const std::string& getError() const { return m_error; }

    // Адреси цього комп'ютера: у домашній мережі, у Radmin VPN тощо
    static std::vector<std::string> getMyAddresses();
};

#endif // NET_LINK_H
