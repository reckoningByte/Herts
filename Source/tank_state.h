#ifndef TANK_STATE_H
#define TANK_STATE_H

#include <SFML/System/Vector2.hpp>
#include <cstdint>
#include <vector>

// Стан бою, який комп'ютер-господар щокадру надсилає другові в грі через мережу

// Одна куля, що летить
struct BulletState {
    std::uint32_t id = 0;               // за номером друг розуміє, що це та сама куля, а не нова
    sf::Vector2f position;
    float angle = 0.0f;                 // у градусах
    float speed = 0.0f;
    float electricity = 0.0f;
};

// Усе про танк, що треба знати, аби його намалювати і рухати далі
struct TankState {
    sf::Vector2f position;
    float bodyRotation = 0.0f;          // кути в градусах
    float turretRotation = 0.0f;
    float health = 0.0f;
    bool isMoving = false;              // для звуку двигуна

    float nitro = 0.0f;
    bool isNitroOn = false;
    bool isNitroLocked = false;
    float empTimer = 0.0f;

    float shootCooldown = 0.0f;
    float reloadTime = 0.0f;
    float heat = 0.0f;
    bool isOverheated = false;
    bool isHoldingShot = false;
    float shotCharge = 0.0f;
    bool isCharging = false;
    bool isLaserSightActive = true;

    float fuel = 0.0f;
    bool isFlaming = false;
    float flamePower = 0.0f;
    float burnTimer = 0.0f;
    float freeze = 0.0f;
    bool isFarJet = false;

    std::vector<BulletState> bullets;
};

#endif // TANK_STATE_H
