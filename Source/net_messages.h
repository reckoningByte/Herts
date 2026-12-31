#ifndef NET_MESSAGES_H
#define NET_MESSAGES_H

#include <SFML/Network.hpp>
#include <cstddef>
#include <cstdint>
#include "loadout.h"
#include "map.h"
#include "tank.h"
#include "tank_state.h"

// Повідомлення, якими обмінюються дві гри. Господар (HOST) рахує бій,
// а друг надсилає йому натиснуті кнопки й отримує стан бою

// Якщо змінити склад повідомлень, збільш це число: гри різних версій не з'єднаються
inline constexpr std::uint32_t NET_VERSION = 4;

enum class MessageType : std::uint8_t {
    HELLO,              // обидва, відразу після з'єднання: версія гри
    PING,               // обидва: я ще тут
    LOBBY,              // обидва: мій танк, карта і чи я готовий
    START_MATCH,        // господар: танки, карта
    START_ROUND,        // господар: рахунок
    SNAPSHOT,           // господар, щокадру: стан бою
    INPUT,              // друг, щокадру: натиснуті кнопки
    NEXT_ROUND          // друг: не чекаймо, починай раунд
};

struct LobbyMessage {
    Loadout loadout;
    std::uint32_t map = 0;              // має значення лише від господаря
    bool isReady = false;
};

struct StartMatchMessage {
    Loadout loadout1;
    Loadout loadout2;
    std::uint32_t map = 0;
};

struct StartRoundMessage {
    std::uint32_t wins1 = 0;
    std::uint32_t wins2 = 0;
};

// Кнопки одного кадру. За номером друг знає, які з них господар уже врахував
struct InputMessage {
    std::uint32_t number = 0;
    TankInput input;
    bool switchesMode = false;
};

struct SnapshotMessage {
    std::uint32_t lastInput = 0;        // номер останніх врахованих кнопок друга
    std::uint8_t winner = 0;            // хто виграв раунд, 0 - ще триває
    TankState tank1;
    TankState tank2;
    float fireTime = 0.0f;              // щоб решітки, лава і струм працювали в обох однаково
    float roundTime = 0.0f;
    float electricTime = 0.0f;
};

// Пакет, що починається з типу повідомлення
sf::Packet createPacket(MessageType type);

sf::Packet& operator<<(sf::Packet& packet, const LobbyMessage& message);
sf::Packet& operator>>(sf::Packet& packet, LobbyMessage& message);
sf::Packet& operator<<(sf::Packet& packet, const StartMatchMessage& message);
sf::Packet& operator>>(sf::Packet& packet, StartMatchMessage& message);
sf::Packet& operator<<(sf::Packet& packet, const StartRoundMessage& message);
sf::Packet& operator>>(sf::Packet& packet, StartRoundMessage& message);
sf::Packet& operator<<(sf::Packet& packet, const InputMessage& message);
sf::Packet& operator>>(sf::Packet& packet, InputMessage& message);
sf::Packet& operator<<(sf::Packet& packet, const SnapshotMessage& message);
sf::Packet& operator>>(sf::Packet& packet, SnapshotMessage& message);

#endif // NET_MESSAGES_H
