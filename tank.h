#ifndef TANK_H
#define TANK_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>
#include "bullet.h"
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
    bool shoot = false;
    bool nitro = false;
};

// Перетворює натиснуті клавіші на дії танка
TankInput readKeyboard(const TankControls& controls);

enum class WeaponType {
    CLASSIC,
    LASER,
    FLAMETHROWER,
    DOUBLE
};

class Tank {
private:
    const Resources& m_resources;       // спільні для обох танків картинки і звуки

    // Корпус і вежа
    sf::Sprite m_bodySprite;
    sf::Sprite m_turretSprite;

    TankInput m_input;                  // дії в поточному кадрі
    int m_playerNumber;

    // Здоров'я
    float m_hp = 100.0f;
    float m_maxHp = 100.0f;
    sf::RectangleShape m_hpBarBg;
    sf::RectangleShape m_hpBarFill;

    // Нітро
    float m_nitro = 100.0f;
    float m_maxNitro = 100.0f;
    sf::RectangleShape m_nitroBarBg;
    sf::RectangleShape m_nitroBarFill;

    // Зброя і кулі (таймери - у кадрах)
    WeaponType m_weapon = WeaponType::CLASSIC;
    float m_damage = 20.0f;
    float m_bulletSpeed = 10.0f;
    float m_shootCooldown = 0.0f;
    std::vector<Bullet> m_bullets;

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
    float m_flameTargetTimer = 0.0f;    // скільки секунд ворог безперервно горить
    std::vector<FlameParticle> m_flames;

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

    // Підготовка в конструкторі
    void setupSounds();
    void setupBars();
    void setupLaser();
    void setTurretTexture(const sf::Texture& texture, float originYFactor);

    // Рух
    void updateBodyRotation(const Obstacles& obstacles);
    void updateTurretRotation();
    float updateNitro();
    void updateMovement(const Obstacles& obstacles, const sf::FloatRect& field, float speed);
    void updateEngineSound(bool isMoving);
    void tryMove(sf::Vector2f offset, const Obstacles& obstacles);
    void keepInsideField(const sf::FloatRect& field);
    bool hitsObstacle(const Obstacles& obstacles) const;

    // Зброя
    void updateGun();
    void shootClassic();
    void shootDouble();
    void startLaserCharge();
    void shootLaser();
    void addBullet(sf::Vector2f position, const sf::Texture& texture, float speed, bool isBlinking = false);

    void updateLaserSight(const Obstacles& obstacles, const sf::FloatRect& field, const Tank& enemy);
    void updateLaserColor(bool hitsEnemy);

    void updateFlamethrower(Tank& enemy);
    void emitFlames(sf::Vector2f nozzle, float angleRad);
    void burnEnemy(Tank& enemy, sf::Vector2f nozzle);
    void stopFlaming();

    // Ефекти, кулі та смужки
    void updateBullets(const Obstacles& obstacles);
    void updateSparks();
    void updateFlames();
    void updateLaserFlicker();

    // Знищення танка
    void explode();
    void updateWreck();
    void updateBars();

    void drawLaserSight(sf::RenderWindow& window) const;
    void drawFlames(sf::RenderWindow& window) const;
    void drawSparks(sf::RenderWindow& window) const;

public:
    // Рух за один кадр. Відкриті, бо бот прораховує свій рух наперед за цими ж числами
    static constexpr float SPEED = 1.0f;
    static constexpr float NITRO_FACTOR = 2.0f;             // у скільки разів нітро прискорює танк
    static constexpr float BODY_ROTATION_SPEED = 0.8f;      // у градусах
    static constexpr float TURRET_ROTATION_SPEED = 3.5f;    // у градусах

    Tank(const Resources& resources, int playerNumber);

    // Танків у грі рівно два, і випадкова копія (наприклад, забутий & у параметрі)
    // була б помилкою. Забороняємо копіювання
    Tank(const Tank&) = delete;
    Tank& operator=(const Tank&) = delete;

    // field - межі поля бою, за які танк не може виїхати
    void update(const TankInput& input, const Obstacles& obstacles, const sf::FloatRect& field, Tank& enemy);
    void draw(sf::RenderWindow& window) const;
    void reset(sf::Vector2f startPosition);
    void setNitroBarPosition(sf::Vector2f position);

    void setWeapon(WeaponType type);
    void setBodySkin(const sf::Texture& texture);
    void toggleLaser();
    void takeDamage(float damage);
    void createSparks(sf::Vector2f position, sf::Color color, int count = 8);
    void stopSounds();

    bool isDead() const { return m_hp <= 0.0f; }
    float getDamage() const { return m_damage; }
    WeaponType getWeapon() const { return m_weapon; }
    sf::FloatRect getBounds() const { return m_bodySprite.getGlobalBounds(); }
    std::vector<Bullet>& getBullets() { return m_bullets; }
    const std::vector<Bullet>& getBullets() const { return m_bullets; }

    // Дані про стан танка, потрібні боту
    sf::Vector2f getPosition() const { return m_bodySprite.getPosition(); }
    sf::Vector2f getBodySize() const;       // розмір корпусу без урахування повороту
    sf::Angle getBodyRotation() const { return m_bodySprite.getRotation(); }
    sf::Angle getTurretRotation() const { return m_turretSprite.getRotation(); }
    float getNitro() const { return m_nitro; }
    float getShotSpeed() const;             // швидкість кулі вибраної зброї
    bool isCharging() const { return m_isCharging; }
    bool isReadyToShoot() const { return m_shootCooldown <= 1.0f && !m_isCharging; }
};

#endif // TANK_H
