#ifndef BOT_H
#define BOT_H

#include <SFML/Graphics.hpp>
#include <cstddef>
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

    int cellIndex(sf::Vector2f point) const;
    sf::Vector2f cellCenter(int index) const;

public:
    // tankRadius - ближче до стіни центр танка не проїде.
    // hidesFromTarget - шлях веде за стінами, де ворог не бачить і не дострелить
    void build(sf::Vector2f target, const Obstacles& obstacles, const sf::FloatRect& field, float tankRadius,
        const BattleMap* hotMap = nullptr,      // якщо задано, лаву й решітки краще об'їхати
        bool hidesFromTarget = false);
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
    Move m_move;
    int m_frame = 0;
    bool m_canSeeEnemy = false;
    int m_lostFrames = 0;               // скільки кадрів бот не бачить ворога
    sf::Vector2f m_enemyPosition;       // де ворог, а якщо він сховався - де бот його шукає
    sf::Vector2f m_enemyVelocity;
    std::vector<sf::Vector2f> m_seenPositions;  // останні позиції ворога, найстаріша перша
    float m_aimError = 0.0f;            // поточна похибка прицілу в градусах
    int m_aimErrorTimer = 0;
    int m_shotPause = 0;                // скільки ще кадрів не стріляє
    std::size_t m_nextBush = 0;         // який кущ перевірити наступним, коли ворог сховався
    int m_strafeDirection = 1;          // їздити перед ворогом вперед чи назад
    int m_strafeTimer = 0;

    // Для ботів, що воюють ривками (BotSkill::rushes)
    bool m_isDashing = false;           // зараз кидається на ворога, а не ховається
    int m_waitFrames = 0;               // скільки кадрів уже чекає слушної миті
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
    float rateSneaking(const Body& body, const Move& move) const;
    sf::Vector2f getAimPosition() const;
    void findThreats();

    // Рух
    Move chooseMove() const;
    float rateMove(const Move& move) const;
    float ratePosition(const Body& body, const Move& move) const;
    void simulateFrame(Body& body, const Move& move) const;

    // Стрільба
    sf::Angle chooseTurretRotation() const;
    void aim(TankInput& input) const;
    bool shouldShoot() const;
    bool bulletWillHit() const;
    bool flameWillHit() const;

    // Геометрія
    sf::FloatRect bodyBox(sf::Vector2f position, sf::Angle rotation) const;
    bool hitsObstacle(const sf::FloatRect& box) const;
    sf::FloatRect getEnemyBox(sf::Vector2f position) const;
    bool isPathClear(sf::Vector2f from, sf::Vector2f to) const;
    float preferredDistance() const;

public:
    // Викликати на початку кожного бою
    void reset(const BotSkill& skill = BotSkill{});

    // me - танк бота, enemy - танк гравця
    TankInput decide(const Tank& me, const Tank& enemy, const BattleMap& map, const sf::FloatRect& field);
};

#endif // BOT_H
