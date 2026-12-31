#ifndef BOT_H
#define BOT_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <optional>
#include <vector>
#include "map.h"
#include "tank.h"

// Карта відстаней: поле поділене на клітинки, і для кожної відомо,
// скільки треба проїхати до ворога в об'їзд стін
class DistanceMap {
private:
    sf::Vector2f m_origin;              // лівий верхній кут поля
    int m_columns = 0;
    int m_rows = 0;
    std::vector<float> m_distances;     // клітинки рядок за рядком
    bool m_isSmooth = false;            // відстань плавно змінюється між клітинками, а не стрибає

    int cellIndex(sf::Vector2f point) const;
    sf::Vector2f cellCenter(int index) const;

public:
    // tankRadius - ближче до стіни центр танка не проїде.
    // threat - від кого ховатися: шлях веде за стінами, де він не бачить і не дострелить
    void build(sf::Vector2f target, const Obstacles& obstacles, const sf::FloatRect& field, float tankRadius,
        const BattleMap* hotMap = nullptr,      // якщо задано, лаву й решітки краще об'їхати
        std::optional<sf::Vector2f> threat = std::nullopt, bool isSmooth = false);
    float distanceFrom(sf::Vector2f point) const;

    // Куди їхати з цієї точки, щоб наблизитися до ворога
    sf::Vector2f directionFrom(sf::Vector2f point) const;
};

// Наскільки добре грає бот. Без змін - на повну силу
struct BotSkill {
    int dodgeFrames = 60;               // за скільки кадрів до влучання помічає кулю. Менше - гірше ухиляється
    int thinkInterval = 3;              // раз на скільки кадрів вибирає новий рух
    float aimError = 0.0f;              // на скільки градусів може схибити
    int reactionTime = 0;               // з яким запізненням (у кадрах) помічає рух ворога
    int shotPause = 0;                  // найбільша зайва пауза між пострілами, у кадрах
    bool avoidsAim = true;              // чи тікає з лінії вогню ще до пострілу
    // Чи воює ривками: підкрадається за стінами, накопичує нітро і кидається впритул
    bool rushes = false;
    bool chasesShocked = false;         // коли ворог сповільнений, зривається до нього на нітро
    bool usesCover = false;             // перезаряджається за стіною і визирає лише на постріл
    bool seesFlameEdges = false;        // знає, що вогонь б'є віялом і його край дістає з-за рогу
    float flameMargin = 60.0f;          // на стільки далі, ніж дістає ворожий вогнемет, тримається
};

// Бот. Щокадру дивиться на гру і вирішує, які "кнопки" натиснути.
// Швидкість, перезарядка і нітро в нього такі самі, як у людини
class Bot {
private:
    // Один варіант руху: 1 і -1 - протилежні напрямки, 0 - нічого не робити
    struct Move {
        int drive = 0;                  // 1 - вперед, -1 - назад
        int turn = 0;                   // 1 - праворуч, -1 - ліворуч
        bool nitro = false;
    };

    // Положення корпусу під час прорахунку наперед
    struct Body {
        sf::Vector2f position;
        sf::Angle rotation;
    };

    // Ворожа куля, яка летить у наш бік
    struct Threat {
        sf::Vector2f position;
        sf::Vector2f velocity;
        int framesLeft;                 // через скільки кадрів вона вріжеться в стіну
        float damage = 0.0f;
    };

    BotSkill m_skill;

    // Усе, що бот бачить у цьому кадрі
    const Tank* m_me = nullptr;
    const Tank* m_enemy = nullptr;
    const BattleMap* m_map = nullptr;
    sf::FloatRect m_field;
    std::vector<Threat> m_threats;

    // Що бот пам'ятає між кадрами
    DistanceMap m_distanceMap;
    bool m_isRefilling = false;         // вогнемет порожній: ховається, поки набереться паливо
    float m_lastHealth = 0.0f;          // здоров'я в минулому кадрі
    float m_pressure = 0.0f;            // скільки здоров'я втратив щойно. З часом забувається
    int m_retreatFrames = 0;            // скільки кадрів ще тікає за стіну з-під обстрілу
    bool m_isPeeking = false;           // зараз визирає з-за стіни, щоб вистрілити
    std::optional<sf::Vector2f> m_cover;        // місце за стіною, де ворог не дістане
    std::optional<sf::Vector2f> m_firePoint;    // найближче місце, звідки ворога видно для пострілу
    int m_stuckTimer = 0;               // кадри до наступної перевірки, чи не застряг
    std::optional<sf::Vector2f> m_goal; // точка, до якої треба доїхати, навіть якщо ворог поруч
    Move m_move;
    int m_frame = 0;
    bool m_canSeeEnemy = false;
    int m_lostFrames = 0;               // скільки кадрів бот не бачить ворога
    sf::Vector2f m_enemyPosition;       // де ворог, а якщо він сховався - де бот його шукає
    sf::Vector2f m_enemyVelocity;
    std::vector<sf::Vector2f> m_seenPositions;  // останні позиції ворога, найстаріша перша
    float m_aimError = 0.0f;            // поточна похибка прицілу в градусах
    int m_aimErrorTimer = 0;
    bool m_isCoolingGun = false;        // автомат: черга скінчилася, чекає, поки дуло охолоне
    float m_chargeGoal = 0.6f;          // Charge Shot: до якого натягу тримає кнопку цього разу
    int m_shotPause = 0;                // скільки ще кадрів не стріляє
    std::size_t m_nextBush = 0;         // який кущ перевірити наступним, коли ворог сховався
    int m_strafeDirection = 1;          // їздити перед ворогом вперед чи назад
    int m_strafeTimer = 0;

    // Для ботів, що воюють ривками (BotSkill::rushes)
    bool m_isDashing = false;           // зараз кидається на ворога, а не ховається
    bool m_isRegrouping = false;        // ривок захлинувся: за стіною чекає, поки набереться нітро
    int m_waitFrames = 0;               // скільки кадрів уже чекає слушної миті
    int m_flameFrames = 0;              // скільки кадрів стоїть у струмені: помічає це не відразу
    int m_sneakFrames = 0;              // скільки кадрів минуло від останньої перевірки, чи наближається
    float m_sneakDistance = 0.0f;       // якою тоді була дорога до ворога
    sf::Vector2f m_checkedPosition;     // де був під час останньої перевірки, чи не застряг
    int m_escapeFrames = 0;             // скільки ще кадрів вибирається з кута
    Move m_escapeMove;

    // Спостереження
    void lookForEnemy();
    bool isEnemyVisible() const;
    void updateStrafe();
    void updateMistakes();
    void updateDash();
    void checkIfStuck();
    bool isExposed(sf::Vector2f position) const;
    float rateArmor(const Body& body) const;
    float rateSneaking(const Body& body, const Move& move) const;
    sf::Vector2f getAimPosition() const;
    void findThreats();

    // Рух
    Move chooseMove() const;
    float rateMove(const Move& move) const;
    bool isChasing() const {
        return m_skill.chasesShocked && !isAfraidOfFlame() && m_enemy->isShocked() && m_canSeeEnemy;
    }
    void updatePressure();
    bool regroup();
    bool canReachEnemy() const;
    bool hasNitroForDash() const;
    bool isCoverNearer() const;
    bool isSneakingStalled();
    bool isAfraidOfFlame() const;
    bool fightsFromCover() const;
    float flameDanger(sf::Vector2f position) const;
    void updateFlameNotice();
    float hitPenalty(const Threat& threat) const;
    void updateCover();
    std::optional<sf::Vector2f> findPlace(bool isCover) const;
    bool isHidden(sf::Vector2f position) const;         // увесь танк за стіною
    bool hasClearShot(sf::Vector2f position) const;     // обидві кулі пролетять повз стіни
    std::optional<sf::Vector2f> getDestination() const;
    float rateGoal(const Body& body, const Move& move, sf::Vector2f goal) const;
    float rateElectricity(const sf::FloatRect& box, int frame) const;
    float ratePosition(const Body& body, const Move& move) const;
    void simulateFrame(Body& body, const Move& move) const;

    // Стрільба
    sf::Angle chooseTurretRotation() const;
    void aim(TankInput& input) const;
    bool shouldShoot() const;
    bool shouldHoldCharge();
    bool bulletWillHit() const;
    bool flameWillHit() const;

    // Геометрія
    sf::FloatRect bodyBox(sf::Vector2f position, sf::Angle rotation) const;
    OrientedBox shapeOf(const Body& body) const;
    bool hitsObstacle(const OrientedBox& shape) const;
    OrientedBox getEnemyShape(sf::Vector2f position) const;
    bool isPathClear(sf::Vector2f from, sf::Vector2f to) const;
    float preferredDistance() const;

public:
    // Викликати на початку кожного бою
    // Наказ боса: куди їхати замість бою (nullopt - воювати як завжди)
    void setGoal(std::optional<sf::Vector2f> goal);

    void reset(const BotSkill& skill = BotSkill{});

    // me - танк бота, enemy - танк гравця
    TankInput decide(const Tank& me, const Tank& enemy, const BattleMap& map, const sf::FloatRect& field);
};

#endif // BOT_H
