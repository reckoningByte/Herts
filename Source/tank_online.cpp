// Методи танка для гри через мережу. Окремий файл, бо tank.cpp і так довгий
#include "tank.h"
#include "config.h"
#include <algorithm>

TankState Tank::getState() const {
    TankState state;
    state.position = getPosition();
    state.bodyRotation = m_bodySprite.getRotation().asDegrees();
    state.turretRotation = m_turretSprite.getRotation().asDegrees();
    state.health = m_hp;
    state.isMoving = m_input.up || m_input.down;

    state.nitro = m_nitro;
    state.isNitroOn = m_isNitroOn;
    state.isNitroLocked = m_isNitroLocked;
    state.empTimer = m_empTimer;

    state.shootCooldown = m_shootCooldown;
    state.reloadTime = m_reloadTime;
    state.heat = m_heat;
    state.isOverheated = m_isOverheated;
    state.isHoldingShot = m_isHoldingShot;
    state.shotCharge = m_shotCharge;
    state.isCharging = m_isCharging;
    state.isLaserSightActive = m_isLaserSightActive;

    state.fuel = m_fuel;
    state.isFlaming = m_isFlaming;
    state.flamePower = m_flamePower;
    state.burnTimer = m_burnTimer;
    state.freeze = m_freeze;
    state.isFarJet = m_isFarJet;

    for (const auto& bullet : m_bullets) {
        if (!bullet.isAlive()) continue;
        state.bullets.push_back({ bullet.getId(), bullet.getPosition(), bullet.getAngle(), bullet.getSpeed(),
            bullet.getElectricity() });
    }
    return state;
}

// Порівнює новий стан зі старим: якщо щось щойно почалося, запускає його звук або вибух
void Tank::applyState(const TankState& state, const Tank& enemy) {
    bool wasDead = isDead();
    bool isNewShock = m_empTimer <= 0.0f && state.empTimer > 0.0f;

    m_bodySprite.setPosition(state.position);
    m_turretSprite.setPosition(state.position);
    m_hp = state.health;
    if (isDead() && !wasDead) explode();        // вибух ще й повертає вежу, тому кути ставимо після нього

    m_bodySprite.setRotation(sf::degrees(state.bodyRotation));
    m_turretSprite.setRotation(sf::degrees(state.turretRotation));

    m_nitro = state.nitro;
    m_isNitroOn = state.isNitroOn;
    m_isNitroLocked = state.isNitroLocked;
    m_empTimer = state.empTimer;
    if (isNewShock) {
        m_turnOffSound.play();
        createSparks(getPosition(), sf::Color(130, 210, 255), 30);
    }

    m_shootCooldown = state.shootCooldown;
    m_reloadTime = state.reloadTime;
    m_heat = state.heat;
    if (state.isOverheated && !m_isOverheated) m_flameStopSound.play();     // шипіння
    m_isOverheated = state.isOverheated;

    if (state.isHoldingShot && !m_isHoldingShot) m_shotChargeSound.play();
    if (!state.isHoldingShot && m_isHoldingShot) {
        m_shotChargeSound.stop();
        m_barrelArcs.clear();
    }
    m_isHoldingShot = state.isHoldingShot;
    m_shotCharge = state.shotCharge;

    if (state.isCharging && !m_isCharging) m_laserChargeSound.play();
    m_isCharging = state.isCharging;
    if (state.isLaserSightActive != m_isLaserSightActive) toggleLaser();

    m_fuel = state.fuel;
    m_flamePower = state.flamePower;
    m_burnTimer = state.burnTimer;
    if (state.freeze >= 1.0f && m_freeze < 1.0f) m_iceCrackSound.play();
    m_freeze = state.freeze;
    if (state.isFarJet != m_isFarJet) toggleJet();
    if (state.isFlaming) {
        startFlaming();
    }
    else {
        if (m_isFlaming) m_barrelSmokeTime = std::min(0.5f + m_flamingTime * 0.6f, MAX_BARREL_SMOKE);
        stopFlaming();
    }

    m_input = TankInput{};
    m_input.up = state.isMoving;        // лише для звуку двигуна
    applyBullets(state, enemy);
}

// Кулю, якої вже немає в списку господаря, забираємо, а на її місці лишаємо іскри
void Tank::applyBullets(const TankState& state, const Tank& enemy) {
    for (auto& bullet : m_bullets) {
        auto isSame = [&bullet](const BulletState& other) { return other.id == bullet.getId(); };
        auto found = std::find_if(state.bullets.begin(), state.bullets.end(), isSame);
        if (found != state.bullets.end()) {
            bullet.setPosition(found->position);
            continue;
        }

        if (bullet.isAlive()) {
            // Від танка летять червоні іскри, від стіни помаранчеві
            sf::Vector2f margin(20.0f, 20.0f);
            sf::FloatRect target(enemy.getBounds().position - margin, enemy.getBounds().size + margin * 2.0f);
            bool isHit = target.contains(bullet.getPosition());
            createSparks(bullet.getPosition(), isHit ? sf::Color(255, 50, 50) : sf::Color(255, 150, 50), isHit ? 12 : 8);
        }
        bullet.destroy();
    }

    for (const auto& bullet : state.bullets) {
        if (bullet.id > m_lastBulletId) addRemoteBullet(bullet);
    }
    std::erase_if(m_bullets, [&state](const Bullet& bullet) {
        return std::none_of(state.bullets.begin(), state.bullets.end(),
            [&bullet](const BulletState& other) { return other.id == bullet.getId(); });
    });
}

// Нова куля: така сама на вигляд і зі звуком, як її випустив господар
void Tank::addRemoteBullet(const BulletState& state) {
    bool isDouble = m_weapon == WeaponType::DOUBLE;
    bool isLaser = m_weapon == WeaponType::LASER;

    Bullet bullet(state.position, state.angle, m_playerNumber, isDouble ? m_resources.doubleBullet : m_resources.bullet);
    bullet.setId(state.id);
    bullet.setSpeed(state.speed);
    bullet.setElectricity(state.electricity);
    bullet.setBlinking(isDouble);
    if (usesAuto()) bullet.setSizeFactor(0.7f);
    if (isLaser) {
        bullet.makeBolt();
        m_beamStart = state.position;
    }
    m_bullets.push_back(bullet);
    m_lastBulletId = state.id;

    if (isDouble) {
        m_sparkySound.setPitch(usesChargeShot() ? 1.0f + 0.5f * state.electricity : 1.0f);
        m_sparkySound.play();
    }
    else {
        m_shootSound.setBuffer(isLaser ? m_resources.laser : m_resources.shoot);
        m_shootSound.play();
    }
}

void Tank::predict(const TankInput& input, const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy) {
    if (isDead()) return;
    m_input = input;
    m_empTimer = std::max(m_empTimer - FRAME_TIME, 0.0f);
    drive(obstacles, field, enemy);
}

// Усе, що лише видно й чути. hasNewState = false, коли свіжого стану ще немає: тоді кулі летять самі
void Tank::updateEffects(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy, bool hasNewState) {
    updateSparks();
    m_beamTime = std::max(m_beamTime - FRAME_TIME, 0.0f);
    for (auto& bullet : m_bullets) {
        sf::Vector2f position = bullet.getPosition();
        bullet.update();
        if (hasNewState) bullet.setPosition(position);      // місце вже правильне, оновлюємо лише миготіння
        if (m_weapon == WeaponType::LASER) updateBeam(bullet);
    }

    if (isDead()) {
        m_engineSound.stop();
        stopFlaming();
        updateWreck();
        updateFlames(obstacles);
        return;
    }

    updateEngineSound(m_input.up || m_input.down);
    updateLaserFlicker();
    updateNozzle();
    if (m_empTimer > 0.0f) {
        updateEmpEffects();
    }
    else {
        m_nitroBarFill.setFillColor(NITRO_COLOR);
    }
    if (m_burnTimer > 0.0f) addBurningFlame();
    if (m_freeze > 0.0f) addColdMist();

    if (m_weapon == WeaponType::LASER) updateLaserSight(obstacles, field, enemy);
    if (usesJet()) {
        updateFlameColor();
        if (m_isFlaming) {
            m_flamingTime += FRAME_TIME;
            m_barrelSmokeTime = 0.0f;
            emitFlames(getNozzle(obstacles), m_turretSprite.getRotation().asRadians() + PI);
        }
        else {
            updateBarrelSmoke();
        }
    }
    else {
        if (m_isOverheated) emitSteam();
        updateHeatColors();
        if (m_isHoldingShot) updateBarrelArcs();
    }

    updateFlames(obstacles);
    updateBars();
    updateNitroBar();
}
