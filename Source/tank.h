#ifndef TANK_H
#define TANK_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <utility>
#include <vector>
#include "bullet.h"
#include "loadout.h"
#include "map.h"
#include "oriented_box.h"
#include "resources.h"
#include "tank_state.h"

// Іскра від влучання
struct Spark {
    sf::Vector2f position;
    sf::Vector2f velocity;
    float lifetime = 0.2f;
    float maxLifetime = 0.2f;
    sf::Color color;
};

// Частинка вогню, холоду або диму: для вогнемета, фрізера, вибуху і згорілого танка
struct FlameParticle {
    sf::Vector2f position;
    sf::Vector2f velocity;
    float lifetime = 0.0f;
    float maxLifetime = 0.35f;
    float size = 6.0f;
    sf::Color color;
    bool isSmoke = false;               // дим одразу сірий, а вогонь сіріє наприкінці
    float growth = 0.0f;                // на скільки пікселів за секунду росте клубок диму
    bool isFrost = false;               // холодна мла: колір не змінюється, лише тане
    bool stopsAtWalls = false;          // струмінь вогнемета гасне об стіну, а вибух і дим ні
};

// Розряд, що мить пробігає корпусом танка, враженого EMP, або стволами Charge Shot
struct EmpArc {
    sf::Vector2f start;                 // обидві точки - відносно центру танка
    sf::Vector2f end;
    int framesLeft;
};

// Форма струменя вогнемета чи фрізера
struct JetShape {
    float length;                       // від дула до краю ворожого танка
    float spread;                       // на стільки радіан розходиться в кожен бік
    float freezeDamage;                 // шкода за кадр. Лише для фрізера: у вогнемета вона росте
    float freezePower;                  // наскільки сильно морозить: 1 - повністю, 0.5 - удвічі слабше
    float fuelUse;                      // скільки палива зі 100 згорає за кадр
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
    sf::Keyboard::Key switchMode;       // приціл лазера або режим Dual Jet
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
    float frontArmor = 0.0f;            // яку частку шкоди від кулі в ніс забирають плити. 0 - плит немає
    float nitroUse = 1.0f;              // у скільки разів швидше чи повільніше згорає нітро. 0.5 - вистачає удвічі надовше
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

    // Броня спереду
    float m_armorFlash = 0.0f;          // секунди: плити спалахують від влучання
    int m_armorAge = 0;                 // кадри, від них залежить, як плити жевріють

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
    unsigned int m_lastBulletId = 0;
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
    std::vector<EmpArc> m_barrelArcs;   // розряди на стволах, поки він натягується: x - вбік, y - уздовж ствола
    float m_reloadFactor = 1.0f;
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
    // Слід, який на мить лишає постріл лазера
    sf::Vector2f m_beamStart;
    sf::Vector2f m_beamEnd;
    float m_beamTime = 0.0f;            // скільки секунд сліду ще видно

    bool m_isFlaming = false;
    float m_flamingTime = 0.0f;         // скільки секунд поспіль горить струмінь
    float m_barrelSmokeTime = 0.0f;     // скільки секунд дуло ще димить після стрільби
    float m_flamePower = 0.0f;          // скільки секунд ворог у вогні: чим довше, тим більша шкода
    float m_flameHoldTimer = 0.0f;      // скільки ще секунд дуло тримає розігрів без ворога
    std::vector<FlameParticle> m_flames;

    // Dual Jet
    bool m_isFarJet = false;            // який режим вибрано
    float m_nozzle = 0.0f;              // положення щелеп: 0 - розкриті (ближній), 1 - стиснуті (дальній)

    float m_burnTimer = 0.0f;           // скільки ще секунд цей танк горить сам (від Afterburn)
    bool m_isUnderFlame = false;        // струмінь ще на ньому: ранить він, а не підпал

    // Дія чужого фрізера на цей танк
    float m_freeze = 0.0f;              // наскільки замерз: від 0 до 1. Що більше, то повільніший
    float m_freezeHold = 0.0f;          // скільки ще секунд не почне відтавати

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
    sf::Sound m_iceCrackSound;
    sf::Sound m_jetSwitchSound;
    sf::Sound m_sparkySound;
    sf::Sound m_shotChargeSound;

    // Підготовка в конструкторі
    void setupSounds();
    std::vector<sf::Sound*> getSounds();
    void setupBars();
    void setupLaser();
    void toggleLaser();
    void setWeapon(WeaponType type);
    float getTurretSize() const;
    void setBodyTexture(const sf::Texture& texture);
    void setTurretTexture(const sf::Texture& texture, float originYFactor);

    // Рух
    void drive(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy);
    void updateBodyRotation(const Obstacles& obstacles, const Tank& enemy);
    void updateTurretRotation();
    float updateNitro();
    void updateNitroAmount(bool hasMoved);
    void updateNitroBar();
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
    bool usesReload() const { return m_weapon == WeaponType::DOUBLE; }   // подвійне дуло не гріється, а перезаряджається
    void shootClassic();
    void updateBurst();
    bool usesBurst() const { return m_weapon == WeaponType::CLASSIC && m_version == BURST; }
    void shootAuto();
    bool isFlamethrower() const { return m_weapon == WeaponType::FLAMETHROWER; }
    bool keepsHeat() const { return isFlamethrower() && (m_version == RED_HOT || m_version == INFERNO); }
    bool ignitesEnemy() const { return isFlamethrower() && (m_version == AFTERBURN || m_version == INFERNO); }
    void shootDouble();
    void updateChargeShot();
    void updateBarrelArcs();
    void updateArcs(const Obstacles& obstacles);
    void updateBeam(const Bullet& bullet);
    void startLaserCharge();
    void shootLaser();
    void addBullet(sf::Vector2f position, const sf::Texture& texture, float speed, bool isBlinking = false,
        float angleOffset = 0.0f);

    void updateLaserSight(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy);
    void updateLaserColor(bool hitsEnemy);

    // Вогнемет і фрізер стріляють однаково - струменем. Різні лише колір і те, що стається з ворогом
    bool updateJet(const Obstacles& obstacles, Tank& enemy);
    JetShape getJet() const;
    bool usesDualJet() const { return m_weapon == WeaponType::FREEZER && m_version == DUAL_JET; }
    bool isNozzleMoving() const { return m_nozzle != (m_isFarJet ? 1.0f : 0.0f); }
    void toggleJet();
    void updateNozzle();
    void startFlaming();
    void updateFlamePower(bool isBurning);
    void updateFlameColor();
    sf::Vector2f getNozzle(const Obstacles& obstacles) const;
    void emitFlames(sf::Vector2f nozzle, float angleRad);
    bool hitWithJet(const Obstacles& obstacles, Tank& enemy, sf::Vector2f nozzle, float angleRad);
    bool flameReaches(sf::Vector2f nozzle, float angleRad, const OrientedBox& target, const Obstacles& obstacles) const;
    void stopFlaming();
    void updateBarrelSmoke();

    // Ефекти, кулі та смужки
    void updateBullets(const Obstacles& obstacles, const sf::FloatRect& field);
    void updateSparks();
    void updateFlames(const Obstacles& obstacles);
    void updateBurning();
    void addBurningFlame();
    void updateFreeze();
    void addColdMist();
    void updateEmp();
    void updateEmpEffects();
    void updateLaserFlicker();

    // Гра через мережу (tank_online.cpp)
    void applyBullets(const TankState& state, const Tank& enemy);
    void addRemoteBullet(const BulletState& state);

    // Знищення танка
    void explode();
    void updateWreck();
    void updateBars();

    void drawLaserSight(sf::RenderWindow& window) const;
    void drawArc(sf::RenderWindow& window, sf::Vector2f start, sf::Vector2f end, float jitter = 7.0f, float thickness = 1.0f) const;
    sf::Vector2f fromBarrel(sf::Vector2f point) const;      // точка на стволі -> точка на полі
    // isSmoke = true малює лише дим і пару, false - лише вогонь
    void drawFlames(sf::RenderWindow& window, bool isSmoke) const;
    void drawBeamTrail(sf::RenderWindow& window) const;
    void drawBarrelArcs(sf::RenderWindow& window) const;
    void drawTurret(sf::RenderWindow& window) const;
    void drawIce(sf::RenderWindow& window) const;
    void drawArmor(sf::RenderWindow& window) const;
    void drawSparks(sf::RenderWindow& window) const;

public:
    // Однакові для всіх танків. Відкриті, бо бот прораховує свій рух наперед за цими ж числами
    static constexpr float NITRO_FACTOR = 2.0f;             // у скільки разів нітро прискорює танк
    static constexpr float TURRET_ROTATION_SPEED = 3.5f;    // у градусах за кадр
    static constexpr sf::Color NITRO_COLOR{ 0, 200, 255 };
    static constexpr float MAX_BARREL_SMOKE = 1.8f;         // найдовше дуло вогнемета димить стільки секунд

    Tank(const Resources& resources, int playerNumber);

    // Танків у грі рівно два, і випадкова копія (наприклад, забутий & у параметрі)
    // була б помилкою. Забороняємо копіювання
    Tank(const Tank&) = delete;
    Tank& operator=(const Tank&) = delete;

    // field - межі поля бою, за які танк не може виїхати
    void update(const TankInput& input, const Obstacles& obstacles, const sf::FloatRect& field, Tank& enemy);
    void draw(sf::RenderWindow& window) const;

    // Гра через мережу (tank_online.cpp). Господар надсилає getState(), а в друга танк нічого не вирішує:
    // applyState() ставить його так, як порахував господар, а updateEffects() додає вогонь, іскри і звуки
    TankState getState() const;
    void applyState(const TankState& state, const Tank& enemy);
    void updateEffects(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy, bool hasNewState);
    // Лише їзда, без зброї: друг рухає свій танк відразу, не чекаючи відповіді господаря
    void predict(const TankInput& input, const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy);

    void reset(sf::Vector2f startPosition);

    // Ставить танк напряму, без керування і перевірки стін: для заставки перед раундом
    void place(sf::Vector2f position, sf::Angle bodyRotation, sf::Angle turretRotation, bool isMoving);
    void setNitroBarPosition(sf::Vector2f position);

    // Ставить вибрані дуло, корпус і скін. Здоров'я оновить reset().
    void setLoadout(const Loadout& loadout, const TankTraits& traits = TankTraits{});
    void setSpeedBoost(float factor) { m_speedBoost = factor; }
    // У скільки разів швидше їздить і перезаряджається. Діє до кінця раунду або до нового виклику
    void setPower(float speedFactor, float reloadFactor);
    void heal(float amount);
    void setTint(sf::Color color) { m_bodySprite.setColor(color); }
    void switchMode();                      // вмикає і вимикає приціл лазера або міняє струмінь Dual Jet
    void takeDamage(float damage);
    // Влучила куля, що летіла в напрямку direction. Повертає true, якщо її прийняли плити
    bool takeBullet(float damage, sf::Vector2f direction);
    void hitByEmp(int pairId);              // куля EMP з пари pairId влучила в цей танк
    bool shock(float seconds);              // сповільнює, як EMP. false, якщо ця дія вже триває
    void ignite(float seconds);             // підпалює. Повторно - оновлює час, а не додає
    void extinguish() { m_burnTimer = 0.0f; }
    void freeze(float power);               // ще один кадр під холодним струменем
    void createSparks(sf::Vector2f position, sf::Color color, int count = 8);
    void stopSounds();
    void pauseSounds();
    void resumeSounds();

    bool isDead() const { return m_hp <= 0.0f; }
    bool hasArmor() const { return m_traits.frontArmor > 0.0f; }
    bool isFireproof() const { return m_traits.isFireproof; }
    float getHealthPart() const { return m_hp / m_hull.maxHp; }     // 1 - цілий, 0 - знищений
    float getDamage() const { return m_damage; }
    WeaponType getWeapon() const { return m_weapon; }
    bool usesJet() const { return isFlamethrower() || m_weapon == WeaponType::FREEZER; }
    // Рівний прямокутник навколо танка. Під кутом він більший за сам танк, тому влучання
    // й зіткнення рахуємо за getShape()
    sf::FloatRect getBounds() const { return m_bodySprite.getGlobalBounds(); }
    OrientedBox getShape() const { return { getPosition(), getBodySize(), getBodyRotation() }; }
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
    float getNitroRange() const;            // скільки пікселів проїде на нітро, яке лишилося
    float getHealth() const { return m_hp; }
    bool isShocked() const { return m_empTimer > 0.0f; }      // сповільнений через EMP або плиту
    float getSpeed() const;                 // без нітро, але з дією EMP і криги
    bool usesChargeShot() const { return m_weapon == WeaponType::DOUBLE && m_version == CHARGE_SHOT; }
    float getShotCharge() const { return m_shotCharge; }       // натяг Charge Shot від 0 до 1
    bool usesEmp() const { return m_weapon == WeaponType::DOUBLE && m_version == EMP; }
    float getBodyRotationSpeed() const { return m_hull.rotationSpeed; }
    float getShotSpeed() const;             // швидкість кулі вибраної зброї
    float getFlameReach() const;            // як далеко дістає струмінь
    bool canFlameHit(const OrientedBox& target, const Obstacles& obstacles) const;
    bool isCharging() const { return m_isCharging; }
    bool hasShotRecently() const { return m_revealTimer > 0; }
    bool isReadyToShoot() const { return m_shootCooldown <= 1.0f && !m_isCharging && !m_isOverheated; }
    bool usesAuto() const { return m_weapon == WeaponType::CLASSIC && m_version == AUTO; }
    float getFuelPart() const { return m_fuel / m_maxFuel; }     // паливо струменя від 0 до 1
    float getHeatPart() const;              // розігрів дула від 0 до 1
    bool willOverheat() const;              // чи перегріє дуло наступний постріл
};

#endif // TANK_H
