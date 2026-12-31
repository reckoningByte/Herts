#include "net_messages.h"
#include <algorithm>
#include <cmath>

namespace {
    sf::Packet& operator<<(sf::Packet& packet, sf::Vector2f vector) {
        return packet << vector.x << vector.y;
    }

    sf::Packet& operator>>(sf::Packet& packet, sf::Vector2f& vector) {
        return packet >> vector.x >> vector.y;
    }

    sf::Packet& operator<<(sf::Packet& packet, const Loadout& loadout) {
        return packet << static_cast<std::uint8_t>(loadout.weapon) << static_cast<std::uint8_t>(loadout.version)
            << static_cast<std::uint8_t>(loadout.hull) << static_cast<std::uint8_t>(loadout.skin);
    }

    // Числам з мережі не віримо наосліп: з неправильним номером гра впала б
    sf::Packet& operator>>(sf::Packet& packet, Loadout& loadout) {
        std::uint8_t weapon = 0, version = 0, hull = 0, skin = 0;
        packet >> weapon >> version >> hull >> skin;

        loadout.weapon = static_cast<WeaponType>(std::min<int>(weapon, static_cast<int>(ALL_WEAPONS.size()) - 1));
        loadout.version = hasWeaponVersion(loadout.weapon, version) ? version : STANDARD;
        loadout.hull = static_cast<HullType>(std::min<int>(hull, static_cast<int>(HullType::HEAVY)));
        loadout.skin = std::min<std::size_t>(skin, BLUE_SKIN);
        return packet;
    }

    sf::Packet& operator<<(sf::Packet& packet, const BulletState& bullet) {
        return packet << bullet.id << bullet.position << bullet.angle << bullet.speed << bullet.electricity;
    }

    sf::Packet& operator>>(sf::Packet& packet, BulletState& bullet) {
        return packet >> bullet.id >> bullet.position >> bullet.angle >> bullet.speed >> bullet.electricity;
    }

    sf::Packet& operator<<(sf::Packet& packet, const TankState& tank) {
        packet << tank.position << tank.bodyRotation << tank.turretRotation << tank.health << tank.isMoving
            << tank.nitro << tank.isNitroOn << tank.isNitroLocked << tank.empTimer
            << tank.shootCooldown << tank.reloadTime << tank.heat << tank.isOverheated
            << tank.isHoldingShot << tank.shotCharge << tank.isCharging << tank.isLaserSightActive
            << tank.fuel << tank.isFlaming << tank.flamePower << tank.burnTimer << tank.freeze << tank.isFarJet;

        packet << static_cast<std::uint32_t>(tank.bullets.size());
        for (const auto& bullet : tank.bullets) packet << bullet;
        return packet;
    }

    sf::Packet& operator>>(sf::Packet& packet, TankState& tank) {
        packet >> tank.position >> tank.bodyRotation >> tank.turretRotation >> tank.health >> tank.isMoving
            >> tank.nitro >> tank.isNitroOn >> tank.isNitroLocked >> tank.empTimer
            >> tank.shootCooldown >> tank.reloadTime >> tank.heat >> tank.isOverheated
            >> tank.isHoldingShot >> tank.shotCharge >> tank.isCharging >> tank.isLaserSightActive
            >> tank.fuel >> tank.isFlaming >> tank.flamePower >> tank.burnTimer >> tank.freeze >> tank.isFarJet;

        std::uint32_t count = 0;
        packet >> count;
        tank.bullets.clear();
        for (std::uint32_t i = 0; i < count && packet; ++i) {
            BulletState bullet;
            packet >> bullet;
            tank.bullets.push_back(bullet);
        }
        return packet;
    }

    std::uint32_t readMap(sf::Packet& packet) {
        std::uint32_t map = 0;
        packet >> map;
        return std::min(map, static_cast<std::uint32_t>(MapType::RANDOM));
    }
}

sf::Packet createPacket(MessageType type) {
    sf::Packet packet;
    packet << static_cast<std::uint8_t>(type);
    return packet;
}

sf::Packet& operator<<(sf::Packet& packet, const LobbyMessage& message) {
    return packet << message.loadout << message.map << message.isReady;
}

sf::Packet& operator>>(sf::Packet& packet, LobbyMessage& message) {
    packet >> message.loadout;
    message.map = readMap(packet);
    return packet >> message.isReady;
}

sf::Packet& operator<<(sf::Packet& packet, const StartMatchMessage& message) {
    return packet << message.loadout1 << message.loadout2 << message.map;
}

sf::Packet& operator>>(sf::Packet& packet, StartMatchMessage& message) {
    packet >> message.loadout1 >> message.loadout2;
    message.map = readMap(packet);
    return packet;
}

sf::Packet& operator<<(sf::Packet& packet, const StartRoundMessage& message) {
    return packet << message.wins1 << message.wins2;
}

sf::Packet& operator>>(sf::Packet& packet, StartRoundMessage& message) {
    return packet >> message.wins1 >> message.wins2;
}

sf::Packet& operator<<(sf::Packet& packet, const InputMessage& message) {
    const TankInput& input = message.input;
    return packet << message.number << input.up << input.down << input.left << input.right
        << input.turretLeft << input.turretRight << input.turretTurn << input.shoot << input.nitro
        << message.switchesMode;
}

sf::Packet& operator>>(sf::Packet& packet, InputMessage& message) {
    TankInput& input = message.input;
    packet >> message.number >> input.up >> input.down >> input.left >> input.right
        >> input.turretLeft >> input.turretRight >> input.turretTurn >> input.shoot >> input.nitro
        >> message.switchesMode;
    if (!std::isfinite(input.turretTurn)) input.turretTurn = 0.0f;
    return packet;
}

sf::Packet& operator<<(sf::Packet& packet, const SnapshotMessage& message) {
    return packet << message.lastInput << message.winner << message.tank1 << message.tank2
        << message.fireTime << message.roundTime << message.electricTime;
}

sf::Packet& operator>>(sf::Packet& packet, SnapshotMessage& message) {
    return packet >> message.lastInput >> message.winner >> message.tank1 >> message.tank2
        >> message.fireTime >> message.roundTime >> message.electricTime;
}
