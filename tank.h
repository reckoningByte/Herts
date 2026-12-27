#ifndef TANK_H
#define TANK_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <utility>
#include <vector>
#include "bullet.h"
#include "loadout.h"
#include "map.h"
#include "resources.h"

// Іскра від влучання
struct Spark {
    sf::Vector2f position;
    sf::Vector2f velocity;
    float lifetime = 0.2f;
    float maxLifetime = 0.2f;
    sf::Color color;
};

// Частинка вогню або диму: для вогнемета, вибуху і згорілого танка
struct FlameParticle {
    sf::Vector2f position;
    sf::Vector2f velocity;
    float lifetime = 0.0f;
    float maxLifetime = 0.35f;
    float size = 6.0f;
    sf::Color color;
    bool isSmoke = false;               // дим одразу сірий, а вогонь сіріє наприкінці
    bool stopsAtWalls = false;          // струмінь вогнемета гасне об стіну, а вибух і дим ні
};

// Розряд, що мить пробігає корпусом танка, враженого EMP
struct EmpArc {
    sf::Vector2f start;                 // обидві точки - відносно центру танка
    sf::Vector2f end;
    int framesLeft;
};

struct TankControls {
    sf::Keyboard::Key up;
    sf::Keyboard::Key down;
    sf::Keyboard::Key left;
    sf::Keyboard::Key right;
    sf::Keyboard::Key turretLeft;
    sf::Keyboard::Key turretRight;
    sf::Keyboard::Key shoot;
    sf::Keyboard::Key nitro;
    sf::Keyboard::Key laserToggle;
};

// Які дії танк виконує в цьому кадрі. Для людини їх дає клавіатура, для бота - клас Bot
struct TankInput {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool turretLeft = false;
    bool turretRight = false;
    float turretTurn = 0.0f;            // поворот дула колесом миші, у градусах
    bool shoot = false;
    bool nitro = false;
};

// Перетворює натиснуті клавіші на дії танка
TankInput readKeyboard(const TankControls& controls);

// Чим цей танк відрізняється від звичайного: для ботів і босів
struct TankTraits {
    float health = 1.0f;                // у скільки разів більше здоров'я, ніж дає корпус
    float speed = 1.0f;                 // і швидкості
    bool isFireproof = false;           // лава і вогонь на підлозі не ранять
    sf::Color tint = sf::Color::White;  // відтінок корпусу. Білий - без змін
    float empTime = 1.0f;               // яку частку звичайного часу діє на нього EMP
};

class Tank {
private:
    const Resources& m_resources;       // спільні для обох танків картинки і звуки

    // Корпус і вежа
    sf::Sprite m_bodySprite;
    sf::Sprite m_turretSprite;

    TankInput m_input;                  // дії в поточному кадрі
    int m_playerNumber;

    TankTraits m_traits;
    float m_speedBoost = 1.0f;          // тимчасове прискорення, до кінця раунду
    HullStats m_hull = getHullStats(HullType::MEDIUM);     // швидкість, здоров'я і нітро корпусу

    // Здоров'я
    float m_hp = 100.0f;
    sf::RectangleShape m_hpBarBg;
    sf::RectangleShape m_hpBarFill;

    // Нітро
    float m_nitro = 100.0f;
    bool m_isNitroOn = false;           // чи прискорюється танк у цьому кадрі
    bool m_isNitroLocked = false;       // нітро вичерпане: чекаємо, поки гравець відпустить клавішу
    sf::RectangleShape m_nitroBarBg;
    sf::RectangleShape m_nitroBarFill;

    // Зброя і кулі (таймери - у кадрах)
    WeaponType m_weapon = WeaponType::CLASSIC;
    std::size_t m_version = STANDARD;
    float m_damage = 20.0f;             // шкода одного влучання
    float m_bulletSpeed = 10.0f;
    float m_shootCooldown = 0.0f;
    std::vector<Bullet> m_bullets;
    int m_revealTimer = 0;              // скільки ще кадрів постріл видає танк, що сховався в кущі

    // Перегрів дула (Classic, Laser). У вогнемета замість нього паливо, у Double - перезарядка
    float m_heat = 0.0f;                // від 0 до MAX_HEAT (tank.cpp)
    bool m_isOverheated = false;        // перегрілося: не стріляє, поки не охолоне до нуля
    int m_steamTimer = 0;
    sf::RectangleShape m_heatBarBg;
    sf::RectangleShape m_heatBarFill;

    // Burst: черга з трьох куль
    int m_burstLeft = 0;                // скільки куль черги ще не вилетіло
    int m_burstTimer = 0;               // через скільки кадрів наступна

    // Автомат
    float m_spread = 0.0f;              // наскільки розкидає кулі: від 0 (точно) до 1

    // Подвійне дуло
    bool m_isHoldingShot = false;       // Charge Shot: кнопку тримають, залп ще не вилетів
    float m_shotCharge = 0.0f;          // наскільки він натягнутий: від 0 до 1
    float m_reloadTime = 0.0f;          // скільки кадрів триває поточна перезарядка
    sf::RectangleShape m_chargeBarBg;
    sf::RectangleShape m_chargeBarFill;
    int m_lastPairId = 0;               // Tesla і EMP: номер останньої пари куль

    // Дія чужого EMP на цей танк
    int m_lastEmpHit = 0;               // номер пари, з якої вже влучила одна куля
    float m_empTimer = 0.0f;            // скільки ще секунд танк повільний і без нітро
    std::vector<EmpArc> m_empArcs;

    // Лазер
    bool m_isCharging = false;
    float m_chargeTimer = 0.0f;
    sf::RectangleShape m_laserSight;
    sf::CircleShape m_laserImpact;
    bool m_isLaserSightActive = true;
    bool m_isFlickering = false;
    float m_flickerTimer = 0.0f;

    // Вогнемет
    float m_fuel = 100.0f;
    float m_maxFuel = 100.0f;
    float m_fuelCooldownTimer = 0.0f;
    sf::RectangleShape m_fuelBarBg;
    sf::RectangleShape m_fuelBarFill;
    bool m_isFlaming = false;
    float m_flamePower = 0.0f;          // скільки секунд ворог у вогні: чим довше, тим більша шкода
    float m_flameHoldTimer = 0.0f;      // скільки ще секунд дуло тримає розігрів без ворога
    std::vector<FlameParticle> m_flames;

    float m_burnTimer = 0.0f;           // скільки ще секунд цей танк горить сам (від Afterburn)
    bool m_isUnderFlame = false;        // струмінь ще на ньому: ранить він, а не підпал

    std::vector<Spark> m_sparks;
    int m_smokeTimer = 0;               // через скільки кадрів згорілий танк випустить дим

    // Звуки. У кожного танка свої, щоб обидва могли звучати одночасно
    sf::Sound m_engineSound;
    sf::Sound m_shootSound;             // постріл Classic або Laser
    sf::Sound m_laserChargeSound;
    sf::Sound m_turnOnSound;
    sf::Sound m_turnOffSound;
    sf::Sound m_flameStartSound;
    sf::Sound m_flameLoopSound;
    sf::Sound m_flameStopSound;
    sf::Sound m_sparkySound;
    sf::Sound m_shotChargeSound;

    // Підготовка в конструкторі
    void setupSounds();
    std::vector<sf::Sound*> getSounds();
    void setupBars();
    void setupLaser();
    void setWeapon(WeaponType type);
    float getTurretSize() const;
    void setBodyTexture(const sf::Texture& texture);
    void setTurretTexture(const sf::Texture& texture, float originYFactor);

    // Рух
    void updateBodyRotation(const Obstacles& obstacles, const Tank& enemy);
    void updateTurretRotation();
    float updateNitro();
    void updateNitroAmount(bool hasMoved);
    void updateMovement(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy, float speed);
    void updateEngineSound(bool isMoving);
    void tryMove(sf::Vector2f offset, const Obstacles& obstacles, const Tank& enemy);
    void keepInsideField(const sf::FloatRect& field);
    bool hitsObstacle(const Obstacles& obstacles) const;
    bool hitsTank(const Tank& other) const;

    // Зброя
    void updateGun();
    void updateHeat();
    void addHeat();
    void updateHeatColors();
    void emitSteam();
    float getShotHeat() const;
    float getShotDamage() const;
    bool usesChargeShot() const { return m_weapon == WeaponType::DOUBLE && m_version == CHARGE_SHOT; }
    bool usesReload() const { return m_weapon == WeaponType::DOUBLE; }   // подвійне дуло не гріється, а перезаряджається
    void shootClassic();
    void updateBurst();
    bool usesBurst() const { return m_weapon == WeaponType::CLASSIC && m_version == BURST; }
    void shootAuto();
    bool keepsHeat() const { return m_version == RED_HOT || m_version == INFERNO; }        // для вогнемета
    bool ignitesEnemy() const { return m_version == AFTERBURN || m_version == INFERNO; }
    bool usesAuto() const { return m_weapon == WeaponType::CLASSIC && m_version == AUTO; }
    void shootDouble();
    void updateChargeShot();
    void updateArcs(const Obstacles& obstacles);
    void startLaserCharge();
    void shootLaser();
    void addBullet(sf::Vector2f position, const sf::Texture& texture, float speed, bool isBlinking = false,
        float angleOffset = 0.0f);

    void updateLaserSight(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy);
    void updateLaserColor(bool hitsEnemy);

    bool updateFlamethrower(const Obstacles& obstacles, Tank& enemy);
    void updateFlamePower(bool isBurning);
    void emitFlames(sf::Vector2f nozzle, float angleRad);
    bool burnEnemy(const Obstacles& obstacles, Tank& enemy, sf::Vector2f nozzle, float angleRad);
    bool flameReaches(sf::Vector2f nozzle, float angleRad, sf::FloatRect target, const Obstacles& obstacles) const;
    void stopFlaming();

    // Ефекти, кулі та смужки
    void updateBullets(const Obstacles& obstacles);
    void updateSparks();
    void updateFlames(const Obstacles& obstacles);
    void updateBurning();
    void updateEmp();
    void updateLaserFlicker();

    // Знищення танка
    void explode();
    void updateWreck();
    void updateBars();

    void drawLaserSight(sf::RenderWindow& window) const;
    void drawArc(sf::RenderWindow& window, sf::Vector2f start, sf::Vector2f end) const;
    void drawFlames(sf::RenderWindow& window) const;
    void drawSparks(sf::RenderWindow& window) const;

public:
    // Однакові для всіх танків. Відкриті, бо бот прораховує свій рух наперед за цими ж числами
    static constexpr float NITRO_FACTOR = 2.0f;             // у скільки разів нітро прискорює танк
    static constexpr float TURRET_ROTATION_SPEED = 3.5f;    // у градусах за кадр

    Tank(const Resources& resources, int playerNumber);

    // Танків у грі рівно два, і випадкова копія (наприклад, забутий & у параметрі)
    // була б помилкою. Забороняємо копіювання
    Tank(const Tank&) = delete;
    Tank& operator=(const Tank&) = delete;

    // field - межі поля бою, за які танк не може виїхати
    void update(const TankInput& input, const Obstacles& obstacles, const sf::FloatRect& field, Tank& enemy);
    void draw(sf::RenderWindow& window) const;
    void reset(sf::Vector2f startPosition);

    // Ставить танк напряму, без керування і перевірки стін: для заставки перед раундом
    void place(sf::Vector2f position, sf::Angle bodyRotation, sf::Angle turretRotation, bool isMoving);
    void setNitroBarPosition(sf::Vector2f position);

    // Ставить вибрані дуло, корпус і скін. Здоров'я оновить reset().
    void setLoadout(const Loadout& loadout, const TankTraits& traits = TankTraits{});
    void setSpeedBoost(float factor) { m_speedBoost = factor; }
    void setTint(sf::Color color) { m_bodySprite.setColor(color); }
    void toggleLaser();
    void takeDamage(float damage);
    void hitByEmp(int pairId);              // куля EMP з пари pairId влучила в цей танк
    void ignite(float seconds);             // підпалює. Повторно - оновлює час, а не додає
    void extinguish() { m_burnTimer = 0.0f; }
    void createSparks(sf::Vector2f position, sf::Color color, int count = 8);
    void stopSounds();
    void pauseSounds();
    void resumeSounds();

    bool isDead() const { return m_hp <= 0.0f; }
    bool isFireproof() const { return m_traits.isFireproof; }
    float getHealthPart() const { return m_hp / m_hull.maxHp; }     // 1 - цілий, 0 - знищений
    float getDamage() const { return m_damage; }
    WeaponType getWeapon() const { return m_weapon; }
    sf::FloatRect getBounds() const { return m_bodySprite.getGlobalBounds(); }
    std::vector<Bullet>& getBullets() { return m_bullets; }
    const std::vector<Bullet>& getBullets() const { return m_bullets; }

    // Пари куль, між якими ще є блискавка
    std::vector<std::pair<Bullet*, Bullet*>> getArcs();

    // Дані про стан танка, потрібні боту
    sf::Vector2f getPosition() const { return m_bodySprite.getPosition(); }
    sf::Vector2f getBodySize() const;       // розмір корпусу без урахування повороту
    sf::Angle getBodyRotation() const { return m_bodySprite.getRotation(); }
    sf::Angle getTurretRotation() const { return m_turretSprite.getRotation(); }
    float getNitro() const { return m_nitro; }
    float getSpeed() const;                 // без нітро, але з дією EMP
    bool usesEmp() const { return m_weapon == WeaponType::DOUBLE && m_version == EMP; }
    float getBodyRotationSpeed() const { return m_hull.rotationSpeed; }
    float getShotSpeed() const;             // швидкість кулі вибраної зброї
    float getFlameReach() const;            // як далеко дістає вогнемет
    bool isCharging() const { return m_isCharging; }
    bool hasShotRecently() const { return m_revealTimer > 0; }
    bool isReadyToShoot() const { return m_shootCooldown <= 1.0f && !m_isCharging && !m_isOverheated; }
    bool willOverheat() const;              // чи перегріє дуло наступний постріл
};

#endif // TANK_H
