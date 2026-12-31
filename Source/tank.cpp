#include "tank.h"
#include "config.h"
#include "steel.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace {
    const sf::Vector2f NITRO_BAR_SIZE{ 200.0f, 18.0f };
    const sf::Vector2f HP_BAR_SIZE{ 40.0f, 6.0f };
    const sf::Vector2f FUEL_BAR_SIZE{ 40.0f, 4.0f };

    // Паузи після пострілу, у кадрах (60 кадрів = 1 секунда)
    const float CLASSIC_COOLDOWN = 40.0f;
    const float DOUBLE_COOLDOWN = 50.0f;        // стартове, EMP і Tesla. У Charge Shot залежить від натягу
    const float LASER_COOLDOWN = 120.0f;
    const float LASER_CHARGE_TIME = 60.0f;
    const float FUEL_COOLDOWN = 90.0f;
    const int REVEAL_TIME = 60;                 // стільки кадрів після пострілу кущ не ховає

    // У скільки разів куля швидша за звичайну
    const float DOUBLE_SPEED_FACTOR = 1.1f;
    const float LASER_SPEED_FACTOR = 2.5f;

    // Burst: кожна куля слабша за звичайну, але черга з трьох разом сильніша
    const int BURST_SIZE = 3;
    const int BURST_INTERVAL = 5;               // кадрів між кулями однієї черги
    const float BURST_DAMAGE = 10.0f;           // однієї кулі
    const float BURST_COOLDOWN = 55.0f;         // від початку черги до наступної, у кадрах
    const float BURST_HEAT = 33.0f;             // за всю чергу

    // Автомат. Перші кулі летять точно, а що довша черга, то більше розкидає
    const float AUTO_DAMAGE = 8.0f;
    const float AUTO_COOLDOWN = 10.0f;          // кадрів між кулями: 6 куль за секунду
    const float AUTO_HEAT = 8.0f;
    const float AUTO_MAX_SPREAD = 4.0f;         // найбільше відхилення кулі в градусах
    const float AUTO_SPREAD_PER_SHOT = 0.1f;    // десять куль поспіль - повний розкид
    const float AUTO_SPREAD_RECOVERY = 0.03f;   // за кадр, коли не стріляє: близько пів секунди

    // Charge Shot: що довше натяг, то швидші й сильніші кулі
    const float SHOT_CHARGE_TIME = 1.0f;        // секунд до повного натягу
    const float MIN_CHARGED_SPEED = 0.8f;       // множник швидкості без натягу
    const float MAX_CHARGED_SPEED = 1.5f;       // і з повним
    const float MAX_CHARGED_DAMAGE = 30.0f;     // шкода кулі з повним натягом, без нього звичайна
    // Не перегрівається, натомість довше перезаряджається (у кадрах): сильніший натяг - довша пауза
    const float MIN_CHARGE_RELOAD = 45.0f;      // близько 0.7 секунди
    const float MAX_CHARGE_RELOAD = 75.0f;      // 1.2 секунди

    // EMP
    const float EMP_TIME = 2.0f;                // скільки секунд діє
    const float EMP_SPEED_FACTOR = 0.5f;        // у скільки разів сповільнює

    // Tesla: кулі розходяться, а між ними блискавка
    const float TESLA_DAMAGE = 6.0f;            // однієї кулі. Блискавка б'є за обидві
    const float ARC_DRIFT = 0.75f;              // на скільки пікселів за кадр куля відходить убік
    const int ARC_DRIFT_FRAMES = 45;

    // Перегрів (Classic і Laser). Постріл додає тепло, а щокадру дуло трохи остигає.
    // Якщо просто тримати кнопку, вистачить на 6-7 пострілів (у лазера на 3)
    const float MAX_HEAT = 100.0f;
    const float CLASSIC_HEAT = 24.0f;
    const float LASER_HEAT = 65.0f;
    const float COOLING = 0.25f;                // звичайне остигання за кадр
    const float OVERHEAT_COOLING = 0.6f;        // після перегріву: близько 3 секунд до нуля
    const int STEAM_INTERVAL = 4;               // раз на скільки кадрів розжарене дуло парує
    const float BARREL_SIDE = 3.5f;             // на стільки кожен із двох стволів відходить від середини
    const float BARREL_LENGTH = 38.0f;          // від осі вежі до кінця ствола

    const float ARMOR_ANGLE_COS = 0.57f;        // косинус 55 градусів: у такому куті від носа діє броня
    const float ARMOR_FLASH_TIME = 0.25f;

    const float BEAM_TIME = 0.2f;               // скільки секунд тане слід від пострілу
    const float BEAM_LENGTH = 260.0f;           // найбільша довжина сліду
    const float LASER_STEP = 5.0f;              // крок перевірки вздовж променя

    // Вогнемет
    //                         довжина  ширина  шкода  мороз  паливо
    const JetShape FLAME_JET{   200.0f,  0.20f, 0.0f,  0.0f, 0.4f };      // вогнемет
    const JetShape FREEZER_JET{ 200.0f,  0.20f, 0.9f,  1.0f, 0.4f };      // звичайний фрізер: 54 за секунду
    // Dual Jet. Ближній широкий і сильний. Дальній дістає набагато далі за вогнемет, зате ранить і морозить удвічі слабше.
    // Ближній спалює паливо швидше: повної смужки вистачає на 3.2 секунди, а дальньому на 4.2
    const JetShape NEAR_JET{    175.0f,  0.34f, 1.15f, 1.0f, 0.52f };
    const JetShape FAR_JET{     332.0f,  0.13f, 0.45f, 0.5f, 0.4f };
    const float JET_SWITCH_TIME = 0.22f;        // стільки секунд рухаються щелепи. У цей час дуло не стріляє
    const float FLAME_SMOKE_START = 0.85f;      // на цій частці життя частинка струменя стає димом
    const float FLAME_RADIUS = 5.0f;            // найменший радіус частинки
    const float FULL_POWER = 1.5f;              // стільки секунд вогню спалюють звичайний танк

    // Шкода за кадр: початкова і скільки додає кожна секунда у вогні
    const float FLAME_DAMAGE = 0.45f;
    const float FLAME_DAMAGE_GROWTH = 0.8f;

    // Скільки секунд розігрів тримається, коли вогонь не дістає ворога.
    // Звичайному вистачає, щоб не втратити його через мить неточності, а Red Hot потім ще й остигає повільно
    const float HOLD_TIME = 0.3f;
    const float RED_HOT_HOLD_TIME = 3.0f;
    const float POWER_COOLING = 0.3f;           // скільки секунд розігріву губиться за секунду

    // Afterburn: ворог горить від MIN до MAX секунд, залежно від того, скільки пробув у вогні
    const float MIN_BURN_TIME = 1.0f;
    const float MAX_BURN_TIME = 3.0f;
    const float FULL_IGNITE_TIME = 0.75f;
    const float BURN_DAMAGE = 5.0f;             // за секунду

    // Фрізер. Ранить рівномірно, від першої миті й до кінця, а ворог дедалі повільніший
    const float FREEZE_TIME = 1.0f;             // скільки секунд під струменем, щоб замерзнути повністю
    const float FREEZE_SLOWDOWN = 0.6f;         // яку частку швидкості забирає повна крига
    const float FREEZE_HOLD_TIME = 0.4f;        // стільки секунд після струменя крига ще не тане
    const float THAW_TIME = 2.0f;               // за скільки секунд повна крига розтає
    const sf::Color FROST_COLOR(165, 220, 255);

    const float NITRO_SPENDING = 0.8f;          // скільки нітро згорає за кадр
    const float NITRO_RECOVERY = 0.2f;          // скільки набирається за кадр, коли танк не прискорюється
    const sf::Color BURNT_COLOR(75, 65, 60);    // відтінок згорілого танка
    const int EXPLOSION_FLAMES = 70;            // скільки частинок вогню у вибуху
    const int SMOKE_INTERVAL = 5;               // раз на скільки кадрів згорілий танк димить

    // Випадкове число від low до high
    float randomFloat(float low, float high) {
        return low + (high - low) * static_cast<float>(std::rand() % 1000) / 999.0f;
    }

    bool isInsideObstacle(sf::Vector2f point, const Obstacles& obstacles) {
        return std::any_of(obstacles.begin(), obstacles.end(), [point](const sf::RectangleShape& block) {
            return block.getGlobalBounds().contains(point);
        });
    }

    // Йде від start до end маленькими кроками і повертає останню точку перед стіною.
    // Якщо стіни на шляху немає, це сам end
    sf::Vector2f stopAtWall(sf::Vector2f start, sf::Vector2f end, const Obstacles& obstacles) {
        const float step = 4.0f;
        int count = static_cast<int>((end - start).length() / step) + 1;

        sf::Vector2f last = start;
        for (int i = 1; i <= count; ++i) {
            sf::Vector2f point = start + (end - start) * (static_cast<float>(i) / static_cast<float>(count));
            if (isInsideObstacle(point, obstacles)) return last;
            last = point;
        }
        return end;
    }

    void setupBar(sf::RectangleShape& background, sf::RectangleShape& fill, sf::Vector2f size,
        sf::Color backgroundColor, sf::Color fillColor, float outline, sf::Color outlineColor)
    {
        background.setSize(size);
        background.setFillColor(backgroundColor);
        background.setOutlineThickness(outline);
        background.setOutlineColor(outlineColor);

        fill.setSize(size);
        fill.setFillColor(fillColor);
    }

    // Колір між from і to: part = 0 дає from, part = 1 дає to
    sf::Color mixColors(sf::Color from, sf::Color to, float part) {
        auto mix = [part](std::uint8_t a, std::uint8_t b) {
            return static_cast<std::uint8_t>(a + (b - a) * part);
        };
        return sf::Color(mix(from.r, to.r), mix(from.g, to.g), mix(from.b, to.b));
    }

    // Ширина заповненої частини смужки: part від 0 до 1
    void setBarFill(sf::RectangleShape& fill, sf::Vector2f fullSize, float part) {
        fill.setSize({ fullSize.x * part, fullSize.y });
    }
}

TankInput readKeyboard(const TankControls& controls) {
    TankInput input;
    input.up = sf::Keyboard::isKeyPressed(controls.up);
    input.down = sf::Keyboard::isKeyPressed(controls.down);
    input.left = sf::Keyboard::isKeyPressed(controls.left);
    input.right = sf::Keyboard::isKeyPressed(controls.right);
    input.turretLeft = sf::Keyboard::isKeyPressed(controls.turretLeft);
    input.turretRight = sf::Keyboard::isKeyPressed(controls.turretRight);
    input.shoot = sf::Keyboard::isKeyPressed(controls.shoot);
    input.nitro = sf::Keyboard::isKeyPressed(controls.nitro);
    return input;
}

// --- СТВОРЕННЯ ---

Tank::Tank(const Resources& resources, int playerNumber)
    : m_resources(resources),
    m_bodySprite(resources.getBody(HullType::MEDIUM, 0)), m_turretSprite(resources.turret),
    m_playerNumber(playerNumber),
    m_engineSound(resources.engine), m_shootSound(resources.shoot),
    m_laserChargeSound(resources.laserCharge),
    m_turnOnSound(resources.laserOn), m_turnOffSound(resources.laserOff),
    m_flameStartSound(resources.flameStart), m_flameLoopSound(resources.flameLoop),
    m_flameStopSound(resources.flameStop), m_iceCrackSound(resources.iceCrack), m_jetSwitchSound(resources.freezerSwitch), m_sparkySound(resources.doubleShoot),
    m_shotChargeSound(resources.shotCharge)
{
    m_bodySprite.setScale({ 0.3f, 0.3f });
    setLoadout(Loadout{});      // стандартний танк: Classic на середньому корпусі

    setupSounds();
    setupBars();
    setupLaser();
}

void Tank::setupSounds() {
    m_engineSound.setLooping(true);
    m_engineSound.setVolume(25.0f);
    m_flameLoopSound.setLooping(true);
}

void Tank::setupBars() {
    setupBar(m_nitroBarBg, m_nitroBarFill, NITRO_BAR_SIZE,
        sf::Color(30, 30, 30, 200), NITRO_COLOR, 2.0f, sf::Color::White);
    setupBar(m_hpBarBg, m_hpBarFill, HP_BAR_SIZE,
        sf::Color::Red, sf::Color::Green, 1.0f, sf::Color::Black);
    setupBar(m_fuelBarBg, m_fuelBarFill, FUEL_BAR_SIZE,
        sf::Color(40, 40, 40), sf::Color(255, 140, 0), 1.0f, sf::Color::Black);
    setupBar(m_heatBarBg, m_heatBarFill, FUEL_BAR_SIZE,
        sf::Color(40, 40, 40), sf::Color(150, 90, 255), 1.0f, sf::Color::Black);
    setupBar(m_chargeBarBg, m_chargeBarFill, FUEL_BAR_SIZE,
        sf::Color(40, 40, 40), sf::Color(80, 200, 255), 1.0f, sf::Color::Black);
}

// Смужка нітро стоїть у куті поля, а HP і паливо рухаються за танком (updateBars)
void Tank::setNitroBarPosition(sf::Vector2f position) {
    m_nitroBarBg.setPosition(position);
    m_nitroBarFill.setPosition(position);
}

void Tank::setupLaser() {
    // Розмір, поворот і колір променя щокадру задає updateLaserSight
    m_laserImpact.setRadius(5.0f);
    m_laserImpact.setOrigin({ 5.0f, 5.0f });
}

void Tank::reset(sf::Vector2f startPosition) {
    m_hp = m_hull.maxHp;
    m_reloadFactor = 1.0f;
    m_nitro = m_hull.maxNitro;
    m_fuel = m_maxFuel;
    m_shootCooldown = 0.0f;
    m_chargeTimer = 0.0f;
    m_heat = 0.0f;
    m_isOverheated = false;
    m_steamTimer = 0;
    m_revealTimer = 0;
    m_fuelCooldownTimer = 0.0f;
    m_flamePower = 0.0f;
    m_flameHoldTimer = 0.0f;
    m_burstLeft = 0;
    m_spread = 0.0f;
    m_isHoldingShot = false;
    m_shotCharge = 0.0f;
    m_barrelArcs.clear();
    m_beamTime = 0.0f;
    m_flamingTime = 0.0f;
    m_barrelSmokeTime = 0.0f;
    m_lastEmpHit = 0;
    m_empTimer = 0.0f;
    m_empArcs.clear();
    m_burnTimer = 0.0f;
    m_isUnderFlame = false;
    m_freeze = 0.0f;
    m_freezeHold = 0.0f;
    m_isFarJet = false;
    m_nozzle = 0.0f;
    m_flameLoopSound.setPitch(1.0f);

    m_bullets.clear();
    m_sparks.clear();
    m_flames.clear();

    m_isCharging = false;
    m_isLaserSightActive = true;
    m_isFlickering = false;
    m_isFlaming = false;
    m_isNitroOn = false;
    m_isNitroLocked = false;
    m_smokeTimer = 0;
    stopSounds();

    m_bodySprite.setPosition(startPosition);
    m_bodySprite.setRotation(sf::degrees(180.0f));
    m_turretSprite.setPosition(startPosition);
    m_turretSprite.setRotation(sf::degrees(180.0f));

    // Білий колір означає "без відтінку": прибираємо кіптяву з минулого раунду
    m_bodySprite.setColor(m_traits.tint);
    m_speedBoost = 1.0f;
    m_turretSprite.setColor(sf::Color::White);
    m_nitroBarFill.setFillColor(NITRO_COLOR);

    m_laserSight.setSize({ 0.0f, 0.0f });       // промінь з минулого раунду вже недійсний
}

void Tank::place(sf::Vector2f position, sf::Angle bodyRotation, sf::Angle turretRotation, bool isMoving) {
    m_bodySprite.setPosition(position);
    m_bodySprite.setRotation(bodyRotation);
    m_turretSprite.setPosition(position);
    m_turretSprite.setRotation(turretRotation);

    updateEngineSound(isMoving);
    updateBars();
    updateNitroBar();
}

void Tank::setLoadout(const Loadout& loadout, const TankTraits& traits) {
    m_lastBulletId = 0;
    m_traits = traits;
    m_hull = getHullStats(loadout.hull);
    m_hull.maxHp *= traits.health;
    m_hull.speed *= traits.speed;
    setBodyTexture(m_resources.getBody(loadout.hull, loadout.skin));
    m_version = loadout.version;
    setWeapon(loadout.weapon);
    m_turretSprite.setScale({ m_hull.turretScale, m_hull.turretScale });
}

void Tank::setBodyTexture(const sf::Texture& texture) {
    m_bodySprite.setTexture(texture, true);
    m_bodySprite.setOrigin(sf::Vector2f(texture.getSize()) / 2.0f);
}

// originYFactor - де вісь обертання вежі: частка висоти текстури від верхнього краю
void Tank::setTurretTexture(const sf::Texture& texture, float originYFactor) {
    m_turretSprite.setTexture(texture, true);
    sf::Vector2f size(texture.getSize());
    m_turretSprite.setOrigin({ size.x / 2.0f, size.y * originYFactor });
}

void Tank::setWeapon(WeaponType type) {
    m_weapon = type;

    // Вісь обертання вежі у вогнемета і фрізера трохи вище, ніж в інших дул
    float originYFactor = usesJet() ? 0.2f : 0.25f;
    // Рухомі частини Dual Jet малює drawTurret, тому тут саме дуло без них
    setTurretTexture(usesDualJet() ? m_resources.dualFreezerBarrel : m_resources.getTurret(type, m_version), originYFactor);

    // Автомат стріляє часто, тому кожен постріл тихіший і вищий
    m_shootSound.setVolume(usesAuto() ? 50.0f : 100.0f);
    m_shootSound.setPitch(usesAuto() ? 1.3f : 1.0f);

    bool isFreezer = type == WeaponType::FREEZER;
    m_flameStartSound.setBuffer(isFreezer ? m_resources.freezerStart : m_resources.flameStart);
    m_flameLoopSound.setBuffer(isFreezer ? m_resources.freezerLoop : m_resources.flameLoop);
    m_flameLoopSound.setLooping(true);
    m_flameStopSound.setBuffer(isFreezer ? m_resources.freezerStop : m_resources.flameStop);
    m_fuelBarFill.setFillColor(isFreezer ? sf::Color(110, 205, 255) : sf::Color(255, 140, 0));

    switch (type) {
    case WeaponType::CLASSIC:
        m_damage = usesBurst() ? BURST_DAMAGE : usesAuto() ? AUTO_DAMAGE : 20.0f;
        break;
    case WeaponType::DOUBLE:
        m_damage = (m_version == TESLA) ? TESLA_DAMAGE : 20.0f;
        break;
    case WeaponType::LASER:
        m_damage = 100.0f;
        break;
    case WeaponType::FLAMETHROWER:
        m_damage = FLAME_DAMAGE;
        break;
    case WeaponType::FREEZER:
        m_damage = FREEZER_JET.freezeDamage;
        break;
    }
}

// У скільки разів вежа більша за звичайну (звичайна має масштаб 0.2)
float Tank::getTurretSize() const {
    return m_hull.turretScale / 0.2f;
}

// Від центру танка: довжина ствола і довжина вогню
float Tank::getFlameReach() const {
    return 45.0f * getTurretSize() + getJet().length + 30.0f;    // 30 - від краю ворога до його центру
}

sf::Vector2f Tank::getBodySize() const {
    return m_bodySprite.getLocalBounds().size.componentWiseMul(m_bodySprite.getScale());
}

void Tank::takeDamage(float damage) {
    if (isDead()) return;       // згорілий танк не може вибухнути вдруге

    m_hp = std::max(m_hp - damage, 0.0f);
    if (isDead()) {
        explode();
    }
}

// Плити прикривають лише ніс: куля в борт чи в корму б'є на повну
bool Tank::takeBullet(float damage, sf::Vector2f direction) {
    float angleRad = m_bodySprite.getRotation().asRadians();
    sf::Vector2f forward{ -std::sin(angleRad), std::cos(angleRad) };

    // Скалярний добуток одиничних векторів - це косинус кута між ними.
    // Мінус, бо куля в ніс летить назустріч танку
    bool isFrontHit = -forward.dot(direction.normalized()) > ARMOR_ANGLE_COS;
    if (!hasArmor() || !isFrontHit || isDead()) {
        takeDamage(damage);
        return false;
    }

    m_armorFlash = ARMOR_FLASH_TIME;
    takeDamage(damage * (1.0f - m_traits.frontArmor));
    return true;
}

// --- ОНОВЛЕННЯ КАДРУ ---

void Tank::update(const TankInput& input, const Obstacles& obstacles, const sf::FloatRect& field, Tank& enemy) {
    m_input = input;
    if (m_revealTimer > 0) m_revealTimer--;
    updateSparks();
    m_armorAge++;
    m_armorFlash = std::max(m_armorFlash - FRAME_TIME, 0.0f);

    if (isDead()) {
        m_engineSound.stop();
        stopFlaming();
        updateWreck();

        // Танк загинув, але його кулі й вогонь мають долетіти, а не зависнути
        updateFlames(obstacles);
        updateBullets(obstacles, field);
        return;
    }

    updateLaserFlicker();
    updateEmp();
    updateFreeze();
    updateNozzle();
    drive(obstacles, field, enemy);
    updateEngineSound(m_input.up || m_input.down);

    if (m_weapon == WeaponType::LASER) {
        updateLaserSight(obstacles, field, enemy);
    }
    updateBars();

    if (usesJet()) {
        bool isBurning = updateJet(obstacles, enemy);
        updateFlamePower(isBurning);
    }
    else {
        updateGun();
    }

    updateFlames(obstacles);
    updateBullets(obstacles, field);
    updateBurning();        // останнім: тут танк може згоріти
}

// --- РУХ ---

// Один кадр їзди: повороти, рух і нітро
void Tank::drive(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy) {
    updateBodyRotation(obstacles, enemy);
    updateTurretRotation();
    float speed = updateNitro();

    sf::Vector2f oldPosition = getPosition();
    updateMovement(obstacles, field, enemy, speed);
    bool hasMoved = (getPosition() - oldPosition).length() > 0.01f;
    updateNitroAmount(hasMoved);
}

bool Tank::hitsObstacle(const Obstacles& obstacles) const {
    for (const auto& block : obstacles) {
        if (touches(getShape(), block.getGlobalBounds())) {
            return true;
        }
    }
    return false;
}

bool Tank::hitsTank(const Tank& other) const {
    return touches(getShape(), other.getShape());
}

void Tank::updateBodyRotation(const Obstacles& obstacles, const Tank& enemy) {
    sf::Angle oldRotation = m_bodySprite.getRotation();
    bool wasHittingTank = hitsTank(enemy);

    if (m_input.left) {
        m_bodySprite.rotate(sf::degrees(-m_hull.rotationSpeed));
    }
    if (m_input.right) {
        m_bodySprite.rotate(sf::degrees(m_hull.rotationSpeed));
    }

    // Якщо після повороту корпус зачепив стіну або інший танк, повертаємо старий кут
    bool startedHittingTank = hitsTank(enemy) && !wasHittingTank;
    if (hitsObstacle(obstacles) || startedHittingTank) {
        m_bodySprite.setRotation(oldRotation);
    }
}

void Tank::updateTurretRotation() {
    float turn = m_input.turretTurn;
    if (m_input.turretLeft) turn -= TURRET_ROTATION_SPEED;
    if (m_input.turretRight) turn += TURRET_ROTATION_SPEED;

    // Колесо разом із клавішею не крутить дуло швидше, ніж сама клавіша
    turn = std::clamp(turn, -TURRET_ROTATION_SPEED, TURRET_ROTATION_SPEED);
    m_turretSprite.rotate(sf::degrees(turn));
}

// Вирішує, чи ввімкнене нітро, і повертає швидкість танка в цьому кадрі
float Tank::updateNitro() {
    // Клавішу відпустили: нітро знову можна вмикати
    if (!m_input.nitro) {
        m_isNitroLocked = false;
    }

    // Вперед і назад водночас гасять одне одного, тому танк стоїть
    bool isDriving = m_input.up != m_input.down;
    m_isNitroOn = m_input.nitro && m_empTimer <= 0.0f && isDriving && !m_isNitroLocked && m_nitro > 0.0f;

    return m_isNitroOn ? getSpeed() * NITRO_FACTOR : getSpeed();
}

void Tank::setPower(float speedFactor, float reloadFactor) {
    m_speedBoost = speedFactor;
    m_reloadFactor = reloadFactor;
}

void Tank::heal(float amount) {
    if (!isDead()) m_hp = std::min(m_hp + amount, m_hull.maxHp);
}

float Tank::getSpeed() const {
    float speed = m_hull.speed * m_speedBoost * (1.0f - FREEZE_SLOWDOWN * m_freeze);
    return m_empTimer > 0.0f ? speed * EMP_SPEED_FACTOR : speed;
}

float Tank::getNitroRange() const {
    float frames = m_nitro / (NITRO_SPENDING * m_traits.nitroUse);
    return frames * getSpeed() * NITRO_FACTOR;
}

// Викликати після руху: нітро витрачається, лише якщо танк справді зрушив з місця.
// Коли він стоїть або вперся в стіну, нітро відновлюється
void Tank::updateNitroAmount(bool hasMoved) {
    if (m_isNitroOn && hasMoved) {
        m_nitro = std::max(m_nitro - NITRO_SPENDING * m_traits.nitroUse, 0.0f);

        // Скінчилося: далі лише відновлюється, навіть якщо клавішу ще тримають
        if (m_nitro <= 0.0f) {
            m_isNitroLocked = true;
        }
    }
    else {
        m_nitro = std::min(m_nitro + NITRO_RECOVERY, m_hull.maxNitro);
    }

    updateNitroBar();
}

void Tank::updateNitroBar() {
    setBarFill(m_nitroBarFill, NITRO_BAR_SIZE, m_nitro / m_hull.maxNitro);
}

void Tank::updateMovement(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy, float speed) {
    // Напрямок "вперед" для поточного кута корпусу
    float angleRad = m_bodySprite.getRotation().asRadians();
    sf::Vector2f forward{ -std::sin(angleRad), std::cos(angleRad) };

    sf::Vector2f offset{ 0.0f, 0.0f };
    if (m_input.up) offset += forward * speed;
    if (m_input.down) offset -= forward * speed;

    // Осі перевіряємо окремо, щоб танк ковзав уздовж стіни, а не застрягав
    tryMove({ offset.x, 0.0f }, obstacles, enemy);
    tryMove({ 0.0f, offset.y }, obstacles, enemy);

    keepInsideField(field);
    m_turretSprite.setPosition(m_bodySprite.getPosition());
}

void Tank::updateEngineSound(bool isMoving) {
    bool isPlaying = m_engineSound.getStatus() == sf::Sound::Status::Playing;

    if (isMoving) {
        if (!isPlaying) m_engineSound.play();
        m_engineSound.setPitch(m_isNitroOn ? 1.3f : 1.0f);
    }
    else if (isPlaying) {
        m_engineSound.pause();
    }
}

void Tank::tryMove(sf::Vector2f offset, const Obstacles& obstacles, const Tank& enemy) {
    sf::Vector2f oldPosition = m_bodySprite.getPosition();
    m_bodySprite.setPosition(oldPosition + offset);

    // Інший танк зупиняє нас, лише якщо ми їдемо до нього. Від'їхати можна завжди,
    // тому танки не злипнуться, навіть якщо опиняться один в одному.
    // dot > 0 означає, що напрямок руху і напрямок на ворога збігаються
    bool movesToEnemy = offset.dot(enemy.getPosition() - oldPosition) > 0.0f;
    bool isBlockedByTank = movesToEnemy && hitsTank(enemy);

    if (hitsObstacle(obstacles) || isBlockedByTank) {
        m_bodySprite.setPosition(oldPosition);
    }
}

void Tank::keepInsideField(const sf::FloatRect& field) {
    sf::Vector2f halfSize = getBounds().size / 2.0f;
    sf::Vector2f position = m_bodySprite.getPosition();

    // Правий нижній кут поля
    sf::Vector2f fieldEnd = field.position + field.size;

    position.x = std::clamp(position.x, field.position.x + halfSize.x, fieldEnd.x - halfSize.x);
    position.y = std::clamp(position.y, field.position.y + halfSize.y, fieldEnd.y - halfSize.y);
    m_bodySprite.setPosition(position);
}

// --- ГАРМАТИ: CLASSIC, DOUBLE, LASER ---

void Tank::updateGun() {
    updateHeat();
    if (m_shootCooldown > 0.0f) {
        m_shootCooldown -= m_reloadFactor;
    }

    if (m_isCharging) {
        m_chargeTimer -= 1.0f;
        if (m_chargeTimer <= 0.0f) {
            shootLaser();
        }
    }

    bool canShoot = m_shootCooldown <= 0.0f && !m_isCharging && !m_isOverheated;
    updateBurst();
    if (!m_input.shoot || m_isOverheated) {
        m_spread = std::max(m_spread - AUTO_SPREAD_RECOVERY, 0.0f);
    }

    if (usesChargeShot()) {
        updateChargeShot();
        return;
    }
    if (!canShoot || !m_input.shoot) return;

    if (m_weapon == WeaponType::LASER) {
        startLaserCharge();
    }
    else if (m_weapon == WeaponType::DOUBLE) {
        shootDouble();
    }
    else if (usesAuto()) {
        shootAuto();
    }
    else {
        shootClassic();
    }
}

// --- ПЕРЕГРІВ ---

float Tank::getShotHeat() const {
    if (usesReload()) return 0.0f;
    if (usesBurst()) return BURST_HEAT;
    if (usesAuto()) return AUTO_HEAT;
    if (m_weapon == WeaponType::LASER) return LASER_HEAT;
    return CLASSIC_HEAT;
}

float Tank::getHeatPart() const {
    return m_heat / MAX_HEAT;
}

bool Tank::willOverheat() const {
    return m_heat + getShotHeat() >= MAX_HEAT;
}

// Викликається після кожного пострілу
void Tank::addHeat() {
    m_heat = std::min(m_heat + getShotHeat(), MAX_HEAT);

    if (m_heat >= MAX_HEAT) {
        m_isOverheated = true;
        m_flameStopSound.play();    // шипіння
    }
}

// Щокадру: дуло остигає, а перегріте ще й парує
void Tank::updateHeat() {
    m_heat = std::max(m_heat - (m_isOverheated ? OVERHEAT_COOLING : COOLING), 0.0f);

    if (m_heat <= 0.0f) {
        m_isOverheated = false;     // охололо повністю: знову можна стріляти
    }
    if (m_isOverheated) {
        emitSteam();
    }
    updateHeatColors();
}

// Смужка: фіолетова, потім яскраво-рожева (помаранчева вже є у вогнемета). Дуло при цьому червоніє
void Tank::updateHeatColors() {
    float part = m_heat / MAX_HEAT;
    sf::Color barColor = mixColors(sf::Color(150, 90, 255), sf::Color(255, 40, 170), part);

    // Після перегріву смужка блимає білим: 8 кадрів так, 8 кадрів так
    if (m_isOverheated && static_cast<int>(m_heat / OVERHEAT_COOLING) / 8 % 2 == 0) {
        barColor = sf::Color(255, 230, 220);
    }
    if (!usesReload()) m_heatBarFill.setFillColor(barColor);    // біла смужка перезарядки - в updateBars

    // До половини шкали дуло звичайне, далі поступово розжарюється
    float glow = m_isOverheated ? part : std::max(part - 0.5f, 0.0f);
    m_turretSprite.setColor(mixColors(sf::Color::White, sf::Color(255, 70, 40), glow));
}

// Клубок пари десь уздовж ствола
void Tank::emitSteam() {
    m_steamTimer--;
    if (m_steamTimer > 0) return;
    m_steamTimer = STEAM_INTERVAL;

    float angleRad = m_turretSprite.getRotation().asRadians();
    sf::Vector2f barrel(-std::sin(angleRad), std::cos(angleRad));
    float distance = randomFloat(0.5f, 1.0f) * BARREL_LENGTH * getTurretSize();

    FlameParticle steam;
    steam.isSmoke = true;
    steam.color = sf::Color(215, 215, 220);
    steam.position = m_turretSprite.getPosition() + barrel * distance;
    steam.velocity = sf::Vector2f(randomFloat(-10.0f, 10.0f), randomFloat(-45.0f, -25.0f));    // вгору
    steam.maxLifetime = randomFloat(0.4f, 0.8f);
    steam.size = randomFloat(2.5f, 5.0f);
    m_flames.push_back(steam);
}

// --- ПОСТРІЛИ ---

float Tank::getShotSpeed() const {
    if (m_weapon == WeaponType::LASER) return m_bulletSpeed * LASER_SPEED_FACTOR;
    if (usesChargeShot()) {
        return m_bulletSpeed * (MIN_CHARGED_SPEED + (MAX_CHARGED_SPEED - MIN_CHARGED_SPEED) * m_shotCharge);
    }
    if (m_weapon == WeaponType::DOUBLE) return m_bulletSpeed * DOUBLE_SPEED_FACTOR;
    return m_bulletSpeed;
}

// Шкода однієї кулі. У Charge Shot росте разом із натягом
float Tank::getShotDamage() const {
    if (!usesChargeShot()) return m_damage;
    return m_damage + (MAX_CHARGED_DAMAGE - m_damage) * m_shotCharge;
}

void Tank::addBullet(sf::Vector2f position, const sf::Texture& texture, float speed, bool isBlinking,
    float angleOffset)
{
    // На картинці вежі ствол дивиться вниз, тому до кута додаємо 180 градусів
    float angleDeg = m_turretSprite.getRotation().asDegrees() + 180.0f + angleOffset;

    Bullet bullet(position, angleDeg, m_playerNumber, texture);
    bullet.setSpeed(speed);
    bullet.setDamage(getShotDamage());
    bullet.setBlinking(isBlinking);
    bullet.setId(++m_lastBulletId);
    m_bullets.push_back(bullet);
    m_revealTimer = REVEAL_TIME;
}

void Tank::shootClassic() {
    addBullet(m_turretSprite.getPosition(), m_resources.bullet, getShotSpeed());
    m_shootSound.setBuffer(m_resources.shoot);
    m_shootSound.play();

    // Наступні кулі черги паузи й тепла не додають: це вже зробила перша
    if (m_burstLeft > 0) return;

    m_shootCooldown = usesBurst() ? BURST_COOLDOWN : CLASSIC_COOLDOWN;
    addHeat();
    if (usesBurst()) {
        m_burstLeft = BURST_SIZE - 1;       // перша куля вже вилетіла
        m_burstTimer = BURST_INTERVAL;
    }
}

void Tank::shootAuto() {
    float angleOffset = randomFloat(-AUTO_MAX_SPREAD, AUTO_MAX_SPREAD) * m_spread;
    addBullet(m_turretSprite.getPosition(), m_resources.bullet, getShotSpeed(), false, angleOffset);
    m_bullets.back().setSizeFactor(0.7f);
    m_spread = std::min(m_spread + AUTO_SPREAD_PER_SHOT, 1.0f);

    m_shootCooldown = AUTO_COOLDOWN;
    addHeat();

    m_shootSound.setBuffer(m_resources.shoot);
    m_shootSound.play();
}

// Випускає решту куль черги. Кнопку тримати не треба, а дуло можна далі повертати
void Tank::updateBurst() {
    if (m_burstLeft == 0) return;

    m_burstTimer--;
    if (m_burstTimer == 0) {
        shootClassic();
        m_burstLeft--;
        m_burstTimer = BURST_INTERVAL;
    }
}

void Tank::shootDouble() {
    // Два стволи: зсуваємо кулі вбік від центру вежі. У більшої вежі стволи далі один від одного
    float side = 6.0f * getTurretSize();
    float angleRad = m_turretSprite.getRotation().asRadians();
    sf::Vector2f sideOffset(std::cos(angleRad) * side, std::sin(angleRad) * side);
    sf::Vector2f center = m_turretSprite.getPosition();

    addBullet(center + sideOffset, m_resources.doubleBullet, getShotSpeed(), true);
    addBullet(center - sideOffset, m_resources.doubleBullet, getShotSpeed(), true);

    // Дві останні кулі у списку - цей залп
    Bullet& first = m_bullets[m_bullets.size() - 2];
    Bullet& second = m_bullets[m_bullets.size() - 1];

    if (m_version == CHARGE_SHOT) {
        first.setElectricity(m_shotCharge);
        second.setElectricity(m_shotCharge);
    }
    else if (m_version == EMP) {
        m_lastPairId++;
        first.setPair(m_lastPairId, { 0.0f, 0.0f }, 0);
        second.setPair(m_lastPairId, { 0.0f, 0.0f }, 0);
        first.setElectricity(1.0f);
        second.setElectricity(1.0f);
    }
    else if (m_version == TESLA) {
        // Кожна куля відходить у свій бік
        sf::Vector2f drift = sf::Vector2f(std::cos(angleRad), std::sin(angleRad)) * ARC_DRIFT;
        m_lastPairId++;
        first.setPair(m_lastPairId, drift, ARC_DRIFT_FRAMES);
        second.setPair(m_lastPairId, -drift, ARC_DRIFT_FRAMES);
    }

    m_reloadTime = DOUBLE_COOLDOWN;
    m_shootCooldown = m_reloadTime;
    addHeat();

    m_sparkySound.play();
}

// Поки кнопку тримають, залп натягується. Вилітає він, коли її відпустили
void Tank::updateChargeShot() {
    if (m_shootCooldown > 0.0f) return;     // спершу повна перезарядка, потім новий натяг

    if (m_input.shoot) {
        if (!m_isHoldingShot) m_shotChargeSound.play();
        m_isHoldingShot = true;
        m_shotCharge = std::min(m_shotCharge + FRAME_TIME / SHOT_CHARGE_TIME, 1.0f);
        updateBarrelArcs();
        return;
    }

    if (m_isHoldingShot) {
        m_shotChargeSound.stop();
        m_sparkySound.setPitch(1.0f + 0.5f * m_shotCharge);     // сильніший натяг - вищий звук
        shootDouble();

        m_reloadTime = MIN_CHARGE_RELOAD + (MAX_CHARGE_RELOAD - MIN_CHARGE_RELOAD) * m_shotCharge;
        m_shootCooldown = m_reloadTime;     // замість звичайної паузи, яку поставив shootDouble
        m_isHoldingShot = false;
        m_shotCharge = 0.0f;
        m_barrelArcs.clear();
    }
}

// Поки залп натягується, стволами бігає струм: спершу зрідка, а на повному натягу частіше
void Tank::updateBarrelArcs() {
    for (auto& arc : m_barrelArcs) {
        arc.framesLeft--;
    }
    std::erase_if(m_barrelArcs, [](const EmpArc& arc) { return arc.framesLeft <= 0; });

    if (randomFloat(0.0f, 1.0f) > 0.05f + 0.15f * m_shotCharge) return;

    const float side = BARREL_SIDE;
    float from = randomFloat(0.35f, 0.8f) * BARREL_LENGTH;
    int frames = 3 + std::rand() % 4;

    if (std::rand() % 2 == 0) {
        // Уздовж одного зі стволів
        float x = std::rand() % 2 == 0 ? side : -side;
        m_barrelArcs.push_back({ { x, from }, { x, std::min(from + randomFloat(12.0f, 22.0f), BARREL_LENGTH) }, frames });
    }
    else {
        // Перескакує з одного ствола на інший
        m_barrelArcs.push_back({ { -side, from }, { side, std::min(from + randomFloat(-6.0f, 6.0f), BARREL_LENGTH) }, frames });
    }

    // Сильний натяг б'є ще й з кінця ствола в повітря
    if (m_shotCharge > 0.7f && std::rand() % 5 == 0) {
        float x = std::rand() % 2 == 0 ? side : -side;
        sf::Vector2f tip(x, BARREL_LENGTH);
        m_barrelArcs.push_back({ tip, tip + sf::Vector2f(randomFloat(-10.0f, 10.0f), randomFloat(6.0f, 14.0f)), frames });
        createSparks(fromBarrel(tip), sf::Color(130, 210, 255), 2);
    }
}

sf::Vector2f Tank::fromBarrel(sf::Vector2f point) const {
    float angleRad = m_turretSprite.getRotation().asRadians();
    sf::Vector2f side(std::cos(angleRad), std::sin(angleRad));
    sf::Vector2f forward(-std::sin(angleRad), std::cos(angleRad));
    return m_turretSprite.getPosition() + (side * point.x + forward * point.y) * getTurretSize();
}

// --- БЛИСКАВКА (TESLA) ---

// Кулі одного залпу стоять у списку поруч, тому досить порівняти сусідні
std::vector<std::pair<Bullet*, Bullet*>> Tank::getArcs() {
    std::vector<std::pair<Bullet*, Bullet*>> arcs;
    if (m_version != TESLA) return arcs;        // у EMP теж є пари, але без блискавки

    for (std::size_t i = 1; i < m_bullets.size(); ++i) {
        Bullet& first = m_bullets[i - 1];
        Bullet& second = m_bullets[i];
        bool isPair = first.getPairId() != 0 && first.getPairId() == second.getPairId();
        if (isPair && first.isAlive() && second.isAlive()) {
            arcs.push_back({ &first, &second });
        }
    }
    return arcs;
}

// Блискавка рветься назавжди, якщо між кулями опинилася стіна. Самі кулі летять далі
void Tank::updateArcs(const Obstacles& obstacles) {
    for (auto [first, second] : getArcs()) {
        sf::Vector2f start = first->getPosition();
        sf::Vector2f end = second->getPosition();
        sf::Vector2f stop = stopAtWall(start, end, obstacles);
        if (stop == end) continue;

        createSparks(stop, sf::Color(130, 210, 255), 8);
        first->breakPair();
        second->breakPair();
    }
}

void Tank::startLaserCharge() {
    m_isCharging = true;
    m_chargeTimer = LASER_CHARGE_TIME;
    m_laserChargeSound.play();
}

void Tank::shootLaser() {
    m_isCharging = false;
    addBullet(m_turretSprite.getPosition(), m_resources.bullet, getShotSpeed());
    m_bullets.back().makeBolt();
    m_beamStart = m_turretSprite.getPosition();
    m_shootCooldown = LASER_COOLDOWN;
    addHeat();

    m_shootSound.setBuffer(m_resources.laser);
    m_shootSound.play();
}

// --- ЛАЗЕРНИЙ ПРИЦІЛ ---

void Tank::updateLaserSight(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy) {
    sf::Vector2f start = m_bodySprite.getPosition();
    sf::Angle angle = m_turretSprite.getRotation() + sf::degrees(180.0f);
    float angleRad = angle.asRadians();
    sf::Vector2f direction{ std::sin(angleRad), -std::cos(angleRad) };

    float distance = 0.0f;
    bool hit = false;
    bool hitsEnemy = false;
    sf::Vector2f impactPoint = start;

    // Йдемо вздовж променя маленькими кроками, поки не натрапимо на щось
    // (танк завжди в межах поля, тому рано чи пізно промінь дійде хоча б до краю)
    while (!hit) {
        distance += LASER_STEP;
        sf::Vector2f point = start + direction * distance;

        for (const auto& block : obstacles) {
            if (block.getGlobalBounds().contains(point)) {
                hit = true;
                break;
            }
        }

        // Згорілий танк теж перекриває промінь, але вже не ціль
        if (!hit && enemy.getShape().contains(point)) {
            hit = true;
            hitsEnemy = !enemy.isDead();
        }

        if (!field.contains(point)) {
            hit = true;
            hitsEnemy = false;
        }

        if (hit) impactPoint = point;
    }

    m_laserImpact.setPosition(impactPoint);

    // Точка прив'язки внизу прямокутника: промінь росте від танка вперед
    m_laserSight.setPosition(start);
    m_laserSight.setRotation(angle);
    m_laserSight.setSize({ 2.0f, distance });
    m_laserSight.setOrigin({ 1.0f, distance });

    updateLaserColor(hitsEnemy);
}

void Tank::updateLaserColor(bool hitsEnemy) {
    if (m_isCharging) {
        // static: значення зберігається між викликами і спільне для обох танків
        static float pulse = 0.0f;
        pulse += 0.3f;
        std::uint8_t alpha = static_cast<std::uint8_t>(150 + 105 * std::sin(pulse));

        m_laserSight.setFillColor(sf::Color(255, 30, 30, alpha));
        m_laserImpact.setFillColor(sf::Color(255, 100, 0, alpha));
    }
    else if (hitsEnemy) {
        m_laserSight.setFillColor(sf::Color(255, 0, 0, 150));
        m_laserImpact.setFillColor(sf::Color(255, 50, 50, 220));
    }
    else {
        m_laserSight.setFillColor(sf::Color(0, 255, 0, 100));
        m_laserImpact.setFillColor(sf::Color(150, 255, 150, 200));
    }
}

void Tank::toggleLaser() {
    m_isLaserSightActive = !m_isLaserSightActive;
    m_isFlickering = m_isLaserSightActive;

    if (m_isLaserSightActive) {
        m_flickerTimer = 0.15f;
        m_turnOnSound.play();
    }
    else {
        m_turnOffSound.play();
    }
}

void Tank::updateLaserFlicker() {
    if (!m_isFlickering) return;

    m_flickerTimer -= FRAME_TIME;
    if (m_flickerTimer <= 0.0f) {
        m_isFlickering = false;
    }
}

// --- ВОГНЕМЕТ І ФРІЗЕР ---

// Повертає true, якщо в цьому кадрі струмінь дістав ворога
bool Tank::updateJet(const Obstacles& obstacles, Tank& enemy) {
    // Паливо закінчилося: дуло чекає FUEL_COOLDOWN кадрів
    if (m_fuel <= 0.0f && m_fuelCooldownTimer <= 0.0f) {
        m_fuelCooldownTimer = FUEL_COOLDOWN;
    }
    if (m_fuelCooldownTimer > 0.0f) {
        m_fuelCooldownTimer -= 1.0f;
    }

    bool isCoolingDown = m_fuelCooldownTimer > 0.0f;
    bool isShooting = m_input.shoot && m_fuel > 0.0f && !isNozzleMoving();

    if (!isShooting) {
        // Що довше стріляв, то довше дуло димить
        if (m_isFlaming) m_barrelSmokeTime = std::min(0.5f + m_flamingTime * 0.6f, MAX_BARREL_SMOKE);
        stopFlaming();
        updateBarrelSmoke();
        if (!isCoolingDown) {
            m_fuel = std::min(m_fuel + 0.15f, m_maxFuel);
        }
        return false;
    }

    if (isCoolingDown) return false;

    m_fuel = std::max(m_fuel - getJet().fuelUse, 0.0f);

    startFlaming();
    m_flamingTime += FRAME_TIME;
    m_barrelSmokeTime = 0.0f;

    float angleRad = m_turretSprite.getRotation().asRadians() + PI;
    sf::Vector2f nozzle = getNozzle(obstacles);

    m_revealTimer = REVEAL_TIME;
    emitFlames(nozzle, angleRad);
    return hitWithJet(obstacles, enemy, nozzle, angleRad);
}

JetShape Tank::getJet() const {
    if (usesDualJet()) return m_isFarJet ? FAR_JET : NEAR_JET;
    return m_weapon == WeaponType::FREEZER ? FREEZER_JET : FLAME_JET;
}

void Tank::switchMode() {
    if (isDead()) return;
    if (m_weapon == WeaponType::LASER) toggleLaser();
    if (usesDualJet()) toggleJet();
}

void Tank::toggleJet() {
    m_isFarJet = !m_isFarJet;
    m_jetSwitchSound.setPitch(m_isFarJet ? 1.1f : 0.92f);       // на слух зрозуміло, який режим
    m_jetSwitchSound.play();
    m_flameLoopSound.setPitch(m_isFarJet ? 1.35f : 1.0f);       // вузький струмінь свистить вище
}

// Щелепи плавно йдуть до положення вибраного режиму, а в кінці пирхають холодом
void Tank::updateNozzle() {
    if (!isNozzleMoving()) return;
    float step = FRAME_TIME / JET_SWITCH_TIME;
    m_nozzle = m_isFarJet ? std::min(m_nozzle + step, 1.0f) : std::max(m_nozzle - step, 0.0f);
    if (!isNozzleMoving()) createSparks(fromBarrel({ 0.0f, 42.0f }), FROST_COLOR, 12);
}

// Точка на кінці ствола, звідки вилітає вогонь
sf::Vector2f Tank::getNozzle(const Obstacles& obstacles) const {
    float angleRad = m_turretSprite.getRotation().asRadians() + PI;
    sf::Vector2f nozzle = m_bodySprite.getPosition()
        + sf::Vector2f(std::sin(angleRad) * 47.0f, -std::cos(angleRad) * 40.0f) * getTurretSize();

    // Ствол довгий і може висунутися крізь тонку стіну. Тоді вогонь виходить перед нею
    return stopAtWall(m_bodySprite.getPosition(), nozzle, obstacles);
}

// Чи дістане вогонь target, якщо вистрілити просто зараз. Враховує і краї струменя, які оминають стіну
bool Tank::canFlameHit(const OrientedBox& target, const Obstacles& obstacles) const {
    if (!usesJet() || m_fuel <= 0.0f || m_fuelCooldownTimer > 0.0f) return false;
    return flameReaches(getNozzle(obstacles), m_turretSprite.getRotation().asRadians() + PI, target, obstacles);
}

// Тонкий дим із дула після стрільби. Наприкінці клубки рідшають і меншають
void Tank::updateBarrelSmoke() {
    if (m_barrelSmokeTime <= 0.0f) return;
    m_barrelSmokeTime -= FRAME_TIME;

    float strength = std::clamp(m_barrelSmokeTime / 0.8f, 0.0f, 1.0f);
    if (randomFloat(0.0f, 1.0f) > 0.12f + 0.23f * strength) return;

    FlameParticle smoke;
    smoke.isSmoke = true;
    int gray = 120 + std::rand() % 50;
    smoke.color = sf::Color(static_cast<std::uint8_t>(gray), static_cast<std::uint8_t>(gray), static_cast<std::uint8_t>(gray));
    if (m_weapon == WeaponType::FREEZER) smoke.color = FROST_COLOR;
    smoke.position = fromBarrel({ randomFloat(-2.0f, 2.0f), 45.0f });
    smoke.velocity = sf::Vector2f(randomFloat(-7.0f, 9.0f), randomFloat(-38.0f, -22.0f));      // вгору
    smoke.maxLifetime = randomFloat(0.6f, 1.1f);
    smoke.size = randomFloat(1.5f, 2.5f) + strength;
    smoke.growth = randomFloat(3.0f, 6.0f);
    m_flames.push_back(smoke);
}

// Поки ворог у вогні, шкода росте. Коли вогонь перервався, розігрів ще трохи тримається.
// Потім звичайний вогнемет забуває його відразу, а Red Hot остигає поступово
void Tank::updateFlamePower(bool isBurning) {
    if (isBurning) {
        m_flamePower += FRAME_TIME;
        m_flameHoldTimer = keepsHeat() ? RED_HOT_HOLD_TIME : HOLD_TIME;
    }
    else if (m_flameHoldTimer > 0.0f) {
        m_flameHoldTimer -= FRAME_TIME;
    }
    else if (!keepsHeat()) {
        m_flamePower = 0.0f;
    }
    else {
        m_flamePower = std::max(m_flamePower - POWER_COOLING * FRAME_TIME, 0.0f);
    }
    updateFlameColor();
}

// Red Hot: що гарячіше дуло, то воно червоніше
void Tank::updateFlameColor() {
    if (!keepsHeat()) return;
    float part = std::min(m_flamePower / FULL_POWER, 1.0f);
    m_turretSprite.setColor(mixColors(sf::Color::White, sf::Color(255, 60, 30), part));
}

void Tank::emitFlames(sf::Vector2f nozzle, float angleRad) {
    const int count = 14;               // частинок за кадр
    const JetShape jet = getJet();

    // Швидкість, з якою частинка, поки ще горить, пролетить рівно довжину струменя.
    // Радіус віднімаємо, бо вогонь закінчується краєм частинки, а не її центром

    for (int i = 0; i < count; ++i) {
        float spread = randomFloat(-jet.spread, jet.spread);

        FlameParticle flame;
        float maxSpeed = (jet.length - FLAME_RADIUS) / (flame.maxLifetime * FLAME_SMOKE_START);
        float speed = randomFloat(0.5f, 1.1f) * maxSpeed;      // найшвидші трохи заходять на танк
        flame.stopsAtWalls = true;
        flame.position = nozzle;
        flame.velocity = sf::Vector2f(std::sin(angleRad + spread) * speed, -std::cos(angleRad + spread) * speed);
        flame.size = randomFloat(FLAME_RADIUS, FLAME_RADIUS * 2.0f);
        flame.color = sf::Color(255, static_cast<std::uint8_t>(200 - std::rand() % 80), 20);
        if (m_weapon == WeaponType::FREEZER) {
            // Холодна мла: від блакитної до майже білої, і що далі, то ширша
            flame.isFrost = true;
            flame.color = mixColors(FROST_COLOR, sf::Color::White, randomFloat(0.0f, 0.8f));
            flame.size = randomFloat(FLAME_RADIUS * 0.6f, FLAME_RADIUS * 1.5f);
            flame.growth = jet.spread * 70.0f;      // вузький струмінь і розростається менше
        }
        m_flames.push_back(flame);
    }
}

// Чи торкається струмінь прямокутника target. Пускаємо кілька променів від одного краю
// струменя до іншого. Досить, щоб хоч один дійшов до цілі раніше, ніж до стіни
bool Tank::flameReaches(sf::Vector2f nozzle, float angleRad, const OrientedBox& target, const Obstacles& obstacles) const {
    const JetShape jet = getJet();
    const int raysPerSide = 2;          // два ліворуч, два праворуч і один посередині
    const float step = 4.0f;

    for (int i = -raysPerSide; i <= raysPerSide; ++i) {
        float rayAngle = angleRad + jet.spread * static_cast<float>(i) / static_cast<float>(raysPerSide);
        sf::Vector2f direction(std::sin(rayAngle), -std::cos(rayAngle));

        for (float distance = 0.0f; distance <= jet.length - FLAME_RADIUS; distance += step) {
            sf::Vector2f point = nozzle + direction * distance;
            // Частинка має розмір: торкається вже тоді, коли її центр на FLAME_RADIUS від танка
            if (target.contains(point, FLAME_RADIUS)) return true;
            if (isInsideObstacle(point, obstacles)) break;      // далі цей промінь не йде
        }
    }
    return false;
}

// Діє на ворога, якщо він у струмені: палить або морозить. Повертає true, якщо дістали
bool Tank::hitWithJet(const Obstacles& obstacles, Tank& enemy, sf::Vector2f nozzle, float angleRad) {
    if (enemy.isDead()) return false;

    if (!flameReaches(nozzle, angleRad, enemy.getShape(), obstacles)) return false;

    if (m_weapon == WeaponType::FREEZER) {
        const JetShape jet = getJet();
        enemy.freeze(jet.freezePower);
        enemy.takeDamage(jet.freezeDamage);
        return true;
    }

    enemy.takeDamage(FLAME_DAMAGE + m_flamePower * FLAME_DAMAGE_GROWTH);
    if (ignitesEnemy()) {
        float part = std::min(m_flamePower / FULL_IGNITE_TIME, 1.0f);
        enemy.ignite(MIN_BURN_TIME + (MAX_BURN_TIME - MIN_BURN_TIME) * part);
    }
    return true;
}

void Tank::startFlaming() {
    if (m_isFlaming) return;

    m_isFlaming = true;
    m_flamingTime = 0.0f;
    m_flameStartSound.play();
    m_flameLoopSound.play();
}

void Tank::stopFlaming() {
    if (!m_isFlaming) return;

    m_isFlaming = false;
    m_flameLoopSound.stop();
    m_flameStopSound.play();
}

// --- ТАНК ГОРИТЬ (AFTERBURN) ---

void Tank::ignite(float seconds) {
    m_burnTimer = std::max(m_burnTimer, seconds);
    m_isUnderFlame = true;
}

void Tank::updateBurning() {
    if (m_burnTimer <= 0.0f || isDead()) return;
    addBurningFlame();

    // Відлік і шкода починаються, коли струмінь відпустив
    if (!m_isUnderFlame) {
        m_burnTimer -= FRAME_TIME;
        takeDamage(BURN_DAMAGE * FRAME_TIME);
    }
    m_isUnderFlame = false;     // якщо струмінь ще тут, ignite() знову поставить true
}

// Язик полум'я десь на корпусі
void Tank::addBurningFlame() {
    FlameParticle flame;
    flame.position = m_bodySprite.getPosition() + sf::Vector2f(randomFloat(-16.0f, 16.0f), randomFloat(-16.0f, 16.0f));
    flame.velocity = sf::Vector2f(randomFloat(-10.0f, 10.0f), randomFloat(-60.0f, -30.0f));     // вгору
    flame.maxLifetime = randomFloat(0.25f, 0.5f);
    flame.size = randomFloat(3.0f, 6.0f);
    flame.color = sf::Color(255, 200, 20);
    m_flames.push_back(flame);
}

// --- ТАНК ЗАМЕРЗАЄ (FREEZER) ---

// Слабший струмінь морозить повільніше, і криги від нього наростає менше.
// Якщо танк уже замерз сильніше, слабкий струмінь цього не підтримає: зайве розтане
void Tank::freeze(float power) {
    if (isDead() || m_freeze > power) return;
    bool wasFrozen = m_freeze >= 1.0f;
    m_freeze = std::min(m_freeze + power * FRAME_TIME / FREEZE_TIME, power);
    m_freezeHold = FREEZE_HOLD_TIME;
    if (m_freeze >= 1.0f && !wasFrozen) m_iceCrackSound.play();
}

// Без струменя крига спершу мить тримається, а потім поступово тане
void Tank::updateFreeze() {
    if (m_freeze <= 0.0f) return;
    addColdMist();

    if (m_freezeHold > 0.0f) m_freezeHold -= FRAME_TIME;
    else m_freeze = std::max(m_freeze - FRAME_TIME / THAW_TIME, 0.0f);
}

// Холодна пара над замерзлим танком. Що більше криги, то густіша
void Tank::addColdMist() {
    if (randomFloat(0.0f, 1.0f) > 0.25f * m_freeze) return;

    FlameParticle mist;
    mist.isSmoke = true;
    mist.color = sf::Color(215, 240, 255);
    mist.position = getPosition() + sf::Vector2f(randomFloat(-20.0f, 20.0f), randomFloat(-20.0f, 20.0f));
    mist.velocity = sf::Vector2f(randomFloat(-10.0f, 10.0f), randomFloat(-18.0f, -6.0f));
    mist.maxLifetime = randomFloat(0.5f, 1.0f);
    mist.size = randomFloat(2.0f, 4.0f);
    mist.growth = 6.0f;
    m_flames.push_back(mist);
}

// --- ДІЯ EMP ---

// Діє, лише коли влучили обидві кулі залпу: перша запам'ятовується, друга вмикає
void Tank::hitByEmp(int pairId) {
    if (isDead()) return;
    if (m_lastEmpHit != pairId) {
        m_lastEmpHit = pairId;
        return;
    }

    shock(EMP_TIME);
}

bool Tank::shock(float seconds) {
    // Поки дія триває, нове влучання її не продовжує, інакше з-під EMP було б не вибратися
    if (isDead() || m_empTimer > 0.0f) return false;
    m_empTimer = seconds * m_traits.empTime;
    m_turnOffSound.play();
    createSparks(getPosition(), sf::Color(130, 210, 255), 30);
    return true;
}

void Tank::updateEmp() {
    if (m_empTimer <= 0.0f) return;
    m_empTimer -= FRAME_TIME;
    updateEmpEffects();

    if (m_empTimer <= 0.0f) {
        m_nitroBarFill.setFillColor(NITRO_COLOR);
    }
}

// Розряди на корпусі й іскри
void Tank::updateEmpEffects() {
    m_nitroBarFill.setFillColor(sf::Color(110, 115, 125));      // сіра: нітро вимкнене

    // Кожен розряд живе кілька кадрів. Нові з'являються у випадкову мить і у випадковому місці
    for (auto& arc : m_empArcs) {
        arc.framesLeft--;
    }
    std::erase_if(m_empArcs, [](const EmpArc& arc) { return arc.framesLeft <= 0; });

    if (std::rand() % 4 == 0) {
        sf::Vector2f half = getBounds().size * 0.4f;
        sf::Vector2f start(randomFloat(-half.x, half.x), randomFloat(-half.y, half.y));

        // Кінець недалеко від початку, у випадковий бік, але не за межами корпусу
        float angle = randomFloat(0.0f, 2.0f * PI);
        sf::Vector2f end = start + sf::Vector2f(std::cos(angle), std::sin(angle)) * randomFloat(14.0f, 30.0f);
        end.x = std::clamp(end.x, -half.x, half.x);
        end.y = std::clamp(end.y, -half.y, half.y);
        m_empArcs.push_back({ start, end, 4 + std::rand() % 8 });
    }

    // Час від часу з корпусу сиплються іскри
    if (std::rand() % 6 == 0) {
        sf::Vector2f offset(randomFloat(-22.0f, 22.0f), randomFloat(-22.0f, 22.0f));
        createSparks(getPosition() + offset, sf::Color(130, 210, 255), 4);
    }
}

// --- ЗНИЩЕННЯ ТАНКА ---

// Викликається один раз, у момент загибелі
void Tank::explode() {
    sf::Vector2f center = m_bodySprite.getPosition();

    // Вогонь розлітається на всі боки. Різна швидкість робить з нього кулю, а не кільце
    for (int i = 0; i < EXPLOSION_FLAMES; ++i) {
        float angle = randomFloat(0.0f, 2.0f * PI);
        float speed = randomFloat(10.0f, 150.0f);

        FlameParticle flame;
        flame.position = center;
        flame.velocity = sf::Vector2f(std::cos(angle), std::sin(angle)) * speed;
        flame.maxLifetime = randomFloat(0.35f, 0.9f);
        flame.size = randomFloat(5.0f, 13.0f);
        flame.color = sf::Color(255, 200, 20);
        m_flames.push_back(flame);
    }
    createSparks(center, sf::Color(255, 200, 80), 40);

    // Лишається чорний корпус, а вежу вибухом повертає вбік
    m_bodySprite.setColor(BURNT_COLOR);
    m_turretSprite.setColor(BURNT_COLOR);
    m_turretSprite.rotate(sf::degrees(randomFloat(-40.0f, 40.0f)));
}

// Щокадру для згорілого танка: час від часу випускає клубок диму
void Tank::updateWreck() {
    m_smokeTimer--;
    if (m_smokeTimer > 0) return;
    m_smokeTimer = SMOKE_INTERVAL;

    FlameParticle smoke;
    smoke.isSmoke = true;
    smoke.color = sf::Color(90, 90, 90);
    smoke.position = m_bodySprite.getPosition() + sf::Vector2f(randomFloat(-8.0f, 8.0f), randomFloat(-8.0f, 8.0f));
    smoke.velocity = sf::Vector2f(randomFloat(-8.0f, 12.0f), randomFloat(-45.0f, -25.0f));     // вгору
    smoke.maxLifetime = randomFloat(0.9f, 1.6f);
    smoke.size = randomFloat(5.0f, 10.0f);
    m_flames.push_back(smoke);
}

// --- ЕФЕКТИ, КУЛІ, СМУЖКИ ---

// Поки постріл лазера летить, слід тягнеться за ним, а потім тане
void Tank::updateBeam(const Bullet& bullet) {
    m_beamEnd = bullet.getPosition();
    m_beamTime = BEAM_TIME;

    // Слід не довший за BEAM_LENGTH, тому він їде за пострілом, а не висить через усю карту
    sf::Vector2f line = m_beamEnd - m_beamStart;
    if (line.length() > BEAM_LENGTH) m_beamStart = m_beamEnd - line.normalized() * BEAM_LENGTH;
}

void Tank::updateBullets(const Obstacles& obstacles, const sf::FloatRect& field) {
    m_beamTime = std::max(m_beamTime - FRAME_TIME, 0.0f);

    for (auto& bullet : m_bullets) {
        bullet.update();

        if (m_weapon == WeaponType::LASER) updateBeam(bullet);

        // Куля, що вилетіла за край карти, вже ні в кого не влучить
        if (!field.contains(bullet.getPosition())) bullet.destroy();

        for (const auto& block : obstacles) {
            if (bullet.getBounds().findIntersection(block.getGlobalBounds())) {
                createSparks(bullet.getPosition(), sf::Color(255, 150, 50), 8);
                bullet.destroy();
                break;
            }
        }
    }

    // Видаляємо всі кулі, які влучили або долетіли до кінця
    std::erase_if(m_bullets, [](const Bullet& bullet) { return !bullet.isAlive(); });
    updateArcs(obstacles);
}

void Tank::createSparks(sf::Vector2f position, sf::Color color, int count) {
    for (int i = 0; i < count; ++i) {
        float angle = (std::rand() % 360) * PI / 180.0f;
        float speed = 2.0f + (std::rand() % 40) / 10.0f;

        Spark spark;
        spark.position = position;
        spark.velocity = sf::Vector2f(std::cos(angle) * speed, std::sin(angle) * speed);
        spark.lifetime = 0.15f + (std::rand() % 10) / 100.0f;
        spark.maxLifetime = spark.lifetime;
        spark.color = color;
        m_sparks.push_back(spark);
    }
}

void Tank::updateSparks() {
    for (auto& spark : m_sparks) {
        spark.position += spark.velocity;
        spark.lifetime -= FRAME_TIME;
    }

    std::erase_if(m_sparks, [](const Spark& spark) { return spark.lifetime <= 0.0f; });
}

void Tank::updateFlames(const Obstacles& obstacles) {
    for (auto& flame : m_flames) {
        flame.position += flame.velocity * FRAME_TIME;
        flame.lifetime += FRAME_TIME;
        flame.size += flame.growth * FRAME_TIME;
        if (flame.stopsAtWalls && isInsideObstacle(flame.position, obstacles)) {
            flame.lifetime = flame.maxLifetime;     // видалиться внизу разом із догорілими
        }

        // Частинка старіє: спочатку вогонь темнішає, потім стає сірим димом
        float progress = flame.lifetime / flame.maxLifetime;
        if (progress >= 1.0f) continue;

        if (flame.isSmoke) {
            // Дим і пара поступово стають прозорими, колір не змінюється
            flame.color.a = static_cast<std::uint8_t>(150.0f * (1.0f - progress));
        }
        else if (flame.isFrost) {
            flame.color.a = static_cast<std::uint8_t>(170.0f * (1.0f - progress));
        }
        else if (progress > (flame.stopsAtWalls ? FLAME_SMOKE_START : 0.6f)) {      // струмінь сіріє аж на кінці
            flame.color = sf::Color(70, 70, 70, static_cast<std::uint8_t>(255 * (1.0f - progress)));
        }
        else {
            flame.color.g = static_cast<std::uint8_t>(200.0f * (1.0f - progress));
        }
    }

    std::erase_if(m_flames, [](const FlameParticle& flame) { return flame.lifetime >= flame.maxLifetime; });
}

void Tank::updateBars() {
    sf::Vector2f position = m_bodySprite.getPosition();

    // Над корпусом: чим він довший, тим вище смужки
    float top = getBodySize().y / 2.0f;

    sf::Vector2f hpPosition = position + sf::Vector2f(-20.0f, -top - 1.5f);
    m_hpBarBg.setPosition(hpPosition);
    m_hpBarFill.setPosition(hpPosition);
    setBarFill(m_hpBarFill, HP_BAR_SIZE, m_hp / m_hull.maxHp);

    sf::Vector2f fuelPosition = position + sf::Vector2f(-20.0f, -top - 8.5f);
    m_fuelBarBg.setPosition(fuelPosition);
    m_fuelBarFill.setPosition(fuelPosition);
    setBarFill(m_fuelBarFill, FUEL_BAR_SIZE, m_fuel / m_maxFuel);

    // Паливо, перегрів і перезарядка ніколи не бувають в одного дула разом, тому місце в них спільне
    m_heatBarBg.setPosition(fuelPosition);
    m_heatBarFill.setPosition(fuelPosition);
    if (usesReload()) {
        // Повна - можна стріляти. Після пострілу порожніє і заповнюється зліва направо
        float ready = m_shootCooldown > 0.0f ? 1.0f - m_shootCooldown / m_reloadTime : 1.0f;
        setBarFill(m_heatBarFill, FUEL_BAR_SIZE, ready);
        m_heatBarFill.setFillColor(sf::Color::White);
    }
    else {
        setBarFill(m_heatBarFill, FUEL_BAR_SIZE, m_heat / MAX_HEAT);
    }

    // Натяг Charge Shot - ще вище. Блакитний, а повний - жовтий
    sf::Vector2f chargePosition = fuelPosition - sf::Vector2f(0.0f, 7.0f);
    m_chargeBarBg.setPosition(chargePosition);
    m_chargeBarFill.setPosition(chargePosition);
    setBarFill(m_chargeBarFill, FUEL_BAR_SIZE, m_shotCharge);
    m_chargeBarFill.setFillColor(m_shotCharge >= 1.0f ? sf::Color(255, 220, 60) : sf::Color(80, 200, 255));
}

// Усі звуки танка одним списком, щоб керувати ними разом
std::vector<sf::Sound*> Tank::getSounds() {
    return { &m_engineSound, &m_shootSound, &m_laserChargeSound, &m_turnOnSound, &m_turnOffSound,
        &m_flameStartSound, &m_flameLoopSound, &m_flameStopSound, &m_iceCrackSound, &m_jetSwitchSound, &m_sparkySound, &m_shotChargeSound };
}

void Tank::stopSounds() {
    for (sf::Sound* sound : getSounds()) {
        sound->stop();
    }
}

void Tank::pauseSounds() {
    for (sf::Sound* sound : getSounds()) {
        if (sound->getStatus() == sf::Sound::Status::Playing) sound->pause();
    }
}

// Продовжує лише ті звуки, що стоять на паузі. Двигун увімкне сам танк, коли поїде
void Tank::resumeSounds() {
    for (sf::Sound* sound : getSounds()) {
        bool isPaused = sound->getStatus() == sf::Sound::Status::Paused;
        if (isPaused && sound != &m_engineSound) sound->play();
    }
}

// --- МАЛЮВАННЯ ---

void Tank::drawArmor(sf::RenderWindow& window) const {
    sf::Angle rotation = m_bodySprite.getRotation();
    sf::Vector2f forward{ -std::sin(rotation.asRadians()), std::cos(rotation.asRadians()) };
    sf::Vector2f size(m_resources.armor.getSize());
    float scale = getBodySize().x * 1.1f / size.x;      // трохи ширші за корпус

    sf::Sprite sprite(m_resources.armor);
    sprite.setOrigin(size / 2.0f);
    sprite.setPosition(getPosition() + forward * (getBodySize().y / 2.0f - 7.0f));
    sprite.setRotation(rotation);
    sprite.setScale({ scale, scale });
    window.draw(sprite);

    // Та сама картинка ще раз, але як світло: плити жевріють, а від кулі спалахують
    float light = 0.25f + 0.15f * std::sin(static_cast<float>(m_armorAge) * 0.06f) + 0.6f * m_armorFlash / ARMOR_FLASH_TIME;
    sprite.setColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(255.0f * light)));
    window.draw(sprite, sf::BlendAdd);
}

// Вежа, а в Dual Jet ще й рухомі частини на кінці дула
void Tank::drawTurret(sf::RenderWindow& window) const {
    if (!usesDualJet()) {
        window.draw(m_turretSprite);
        return;
    }

    // transform вежі: далі можна малювати в пікселях її картинки, а поворот і масштаб він додасть сам
    sf::RenderStates states;
    states.transform = m_turretSprite.getTransform();
    const float part = m_nozzle * m_nozzle * (3.0f - 2.0f * m_nozzle);      // рушають і гальмують плавно

    // Трубка висувається з-під дула
    sf::Sprite tube(m_resources.freezerTube);
    tube.setPosition({ 0.0f, -14.0f * (1.0f - part) });
    tube.setColor(m_turretSprite.getColor());
    window.draw(tube, states);

    window.draw(m_turretSprite);

    for (float side : { -1.0f, 1.0f }) {
        sf::Sprite jaw(m_resources.freezerJaw);
        jaw.setOrigin({ 8.0f, 6.0f });              // вісь, на якій щелепа повертається
        jaw.setPosition({ 42.5f + side * 6.0f, 206.0f });
        jaw.setScale({ side, 1.0f });               // ліва - віддзеркалена права
        jaw.setRotation(sf::degrees(side * (7.0f * part - 24.0f * (1.0f - part))));
        jaw.setColor(m_turretSprite.getColor());
        window.draw(jaw, states);
    }
}

// Крига лежить на корпусі, під вежею. Що сильніше танк замерз, то менше вона прозора
void Tank::drawIce(sf::RenderWindow& window) const {
    if (m_freeze <= 0.0f) return;

    // Картинка більша за корпус: у неї по краях стирчать кристали
    const sf::Vector2f coveredPart(160.0f / 208.0f, 223.0f / 271.0f);
    sf::Vector2f textureSize(m_resources.iceCrust.getSize());
    sf::Vector2f covered = textureSize.componentWiseMul(coveredPart);

    sf::Sprite sprite(m_resources.iceCrust);
    sprite.setOrigin(textureSize / 2.0f);
    sprite.setPosition(getPosition());
    sprite.setRotation(m_bodySprite.getRotation());
    sprite.setScale(getBodySize().componentWiseDiv(covered));
    sprite.setColor(withAlpha(sf::Color::White, m_freeze));
    window.draw(sprite);
}

void Tank::draw(sf::RenderWindow& window) const {
    drawBeamTrail(window);
    for (const auto& bullet : m_bullets) {
        bullet.draw(window);
    }
    for (std::size_t i = 1; i < m_bullets.size(); ++i) {
        int pairId = m_bullets[i].getPairId();
        if (m_version == TESLA && pairId != 0 && pairId == m_bullets[i - 1].getPairId()) {
            drawArc(window, m_bullets[i - 1].getPosition(), m_bullets[i].getPosition());
        }
    }

    if (isDead()) {
        // Спочатку згорілий корпус, потім вогонь і дим над ним
        window.draw(m_bodySprite);
        drawTurret(window);
        drawFlames(window, false);
        drawFlames(window, true);
    }
    else {
        // Струмінь вогнемета чи фрізера під танком, а дим і пара від дула над ним
        if (usesJet()) drawFlames(window, false);

        drawLaserSight(window);
        window.draw(m_bodySprite);
        if (hasArmor()) drawArmor(window);
        drawIce(window);
        drawTurret(window);
        if (m_isHoldingShot) drawBarrelArcs(window);
        if (!usesJet()) drawFlames(window, false);
        drawFlames(window, true);

        window.draw(m_hpBarBg);
        window.draw(m_hpBarFill);

        if (usesJet()) {
            window.draw(m_fuelBarBg);
            window.draw(m_fuelBarFill);
        }
        else if (usesReload() || m_heat > 0.0f) {
            // Перезарядку видно завжди, а перегрів - лише доки дуло не охололо
            window.draw(m_heatBarBg);
            window.draw(m_heatBarFill);
        }

        if (m_empTimer > 0.0f) {
            for (const auto& arc : m_empArcs) {
                drawArc(window, getPosition() + arc.start, getPosition() + arc.end);
            }
        }

        if (m_isHoldingShot) {
            window.draw(m_chargeBarBg);
            window.draw(m_chargeBarFill);
        }
    }

    window.draw(m_nitroBarBg);
    window.draw(m_nitroBarFill);
    drawSparks(window);
}

// Стволи під напругою: світяться кінці, а між ними скачуть розряди
void Tank::drawBarrelArcs(sf::RenderWindow& window) const {
    for (float side : { -BARREL_SIDE, BARREL_SIDE }) {
        drawGlow(window, m_resources, fromBarrel({ side, BARREL_LENGTH }), 6.0f + 7.0f * m_shotCharge,
            withAlpha(sf::Color(90, 180, 255), 0.25f + 0.4f * m_shotCharge));
    }
    for (const auto& arc : m_barrelArcs) {
        drawArc(window, fromBarrel(arc.start), fromBarrel(arc.end), 2.5f, 0.6f);
    }
}

// Ламана лінія між кулями. Злами залежать від місця, тому блискавка тремтить, поки летить,
// і завмирає на паузі
void Tank::drawArc(sf::RenderWindow& window, sf::Vector2f start, sf::Vector2f end, float jitter, float thickness) const {
    sf::Vector2f line = end - start;
    if (line.length() < 1.0f) return;
    sf::Vector2f side = line.perpendicular().normalized();

    int count = std::max(static_cast<int>(line.length() / (8.0f * thickness)), 2);
    sf::Vector2f previous = start;
    for (int i = 1; i <= count; ++i) {
        float part = static_cast<float>(i) / static_cast<float>(count);
        sf::Vector2f point = start + line * part;
        if (i < count) {
            // Кінці лишаються на кулях, решта точок відхиляється вбік
            point += side * (jitter * std::sin(static_cast<float>(i) * 2.3f + (start.x + start.y) * 0.7f));
        }

        // Широке світіння, а поверх нього тонка біла серцевина
        sf::Vector2f segment = point - previous;
        for (float width : { 6.0f * thickness, 2.0f * thickness }) {
            sf::RectangleShape shape({ segment.length() + 1.0f, width });
            shape.setOrigin({ 0.0f, width / 2.0f });
            shape.setPosition(previous);
            shape.setRotation(segment.angle());
            shape.setFillColor(width > 2.0f * thickness ? sf::Color(60, 150, 255, 120) : sf::Color(225, 245, 255));
            window.draw(shape);
        }
        previous = point;
    }
}

// Тонка розжарена лінія там, де щойно пролетів постріл, і спалах у місці влучання
void Tank::drawBeamTrail(sf::RenderWindow& window) const {
    if (m_beamTime <= 0.0f) return;

    float strength = m_beamTime / BEAM_TIME;
    sf::Vector2f line = m_beamEnd - m_beamStart;
    if (line.length() < 1.0f) return;

    // Слід тоншає, поки тане. Спершу червоне світіння, поверх нього світла серцевина
    for (float width : { 4.0f, 1.4f }) {
        float currentWidth = width * strength;
        sf::RectangleShape shape({ line.length(), currentWidth });
        shape.setOrigin({ 0.0f, currentWidth / 2.0f });
        shape.setPosition(m_beamStart);
        shape.setRotation(line.angle());
        shape.setFillColor(withAlpha(width > 2.0f ? sf::Color(255, 40, 30) : sf::Color(255, 190, 170), strength * 0.45f));
        window.draw(shape, sf::BlendAdd);
    }

    // Поки снаряд ще летить, спалаху немає: він з'являється, коли слід почав танути
    if (m_bullets.empty()) {
        drawGlow(window, m_resources, m_beamEnd, 34.0f * strength, withAlpha(sf::Color(255, 90, 60), strength));
    }
}

void Tank::drawLaserSight(sf::RenderWindow& window) const {
    if (m_weapon != WeaponType::LASER || !m_isLaserSightActive) return;
    if (m_laserSight.getSize().y == 0.0f) return;       // під час заставки промінь ще не порахований

    // Після ввімкнення приціл кілька кадрів блимає
    bool isVisible = !m_isFlickering || static_cast<int>(m_flickerTimer * 100) % 2 == 0;
    if (isVisible) {
        window.draw(m_laserSight);
        window.draw(m_laserImpact);
    }
}

void Tank::drawFlames(sf::RenderWindow& window, bool isSmoke) const {
    for (const auto& flame : m_flames) {
        if (flame.isSmoke != isSmoke) continue;

        sf::CircleShape shape(flame.size);
        shape.setOrigin({ flame.size, flame.size });
        shape.setPosition(flame.position);
        shape.setFillColor(flame.color);
        window.draw(shape);
    }
}

void Tank::drawSparks(sf::RenderWindow& window) const {
    for (const auto& spark : m_sparks) {
        // Іскра поступово стає прозорою
        sf::Color color = spark.color;
        color.a = static_cast<std::uint8_t>(spark.lifetime / spark.maxLifetime * 255.0f);

        sf::CircleShape shape(1.5f);
        shape.setPosition(spark.position);
        shape.setFillColor(color);
        window.draw(shape);
    }
}
