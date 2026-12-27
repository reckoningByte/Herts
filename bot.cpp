#include "bot.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

namespace {
    // Спільні для всіх ботів налаштування. Силу кожного задає BotSkill (levels.cpp)
    const int LOOK_AHEAD = 60;              // на скільки кадрів уперед бот прораховує рух
    const int MAP_INTERVAL = 15;            // раз на скільки кадрів перебудовує карту відстаней
    const int SHOT_LOOK_AHEAD = 120;        // на скільки кадрів уперед прораховує свій постріл
    const float NITRO_RESERVE = 45.0f;      // скільки нітро береже для ухилення

    const float SIGHT_IN_BUSH = 130.0f;     // з такої відстані бот бачить танк навіть у кущі
    const int BLIND_FIRE_TIME = 90;         // стільки кадрів стріляє туди, де ворог щойно зник

    const float CELL_SIZE = 20.0f;          // розмір клітинки карти відстаней
    const float BULLET_HALF_SIZE = 8.0f;

    // Ривок
    const float DASH_NITRO = 55.0f;         // з меншим запасом нітро чекає в укритті
    const float DASH_DISTANCE = 230.0f;     // стільки проїде на нітро, поки ворог наводиться
    const int MAX_WAIT = 150;               // найдовше чекає 2.5 секунди, потім кидається однаково
    const int STUCK_CHECK = 60;             // раз на скільки кадрів перевіряє, чи не застряг
    const int ESCAPE_TIME = 35;             // скільки кадрів вибирається
    const float SIDE_CHECK = 20.0f;         // чи видно борти танка, а не лише його центр

    // Напрямок, у який дивиться корпус або вежа з таким поворотом
    sf::Vector2f directionOf(sf::Angle rotation) {
        return { -std::sin(rotation.asRadians()), std::cos(rotation.asRadians()) };
    }

    // Навпаки: який потрібен поворот, щоб дивитися в цьому напрямку
    sf::Angle rotationTo(sf::Vector2f direction) {
        return sf::radians(std::atan2(-direction.x, direction.y));
    }

    // Різниця кутів найкоротшим шляхом, від -180 до 180 градусів
    float differenceDeg(sf::Angle from, sf::Angle to) {
        return (to - from).wrapSigned().asDegrees();
    }

    // Збільшує прямокутник на margin з кожного боку
    sf::FloatRect expand(const sf::FloatRect& rect, float margin) {
        sf::Vector2f offset(margin, margin);
        return { rect.position - offset, rect.size + offset * 2.0f };
    }

    bool overlaps(const sf::FloatRect& a, const sf::FloatRect& b) {
        return a.position.x < b.position.x + b.size.x && b.position.x < a.position.x + a.size.x
            && a.position.y < b.position.y + b.size.y && b.position.y < a.position.y + a.size.y;
    }

    // Чи перетинає відрізок from-to прямокутник.
    // enter і exit - частки відрізка (від 0 до 1), де він заходить у прямокутник і виходить з нього
    bool segmentHitsRect(sf::Vector2f from, sf::Vector2f to, const sf::FloatRect& rect) {
        float enter = 0.0f;
        float exit = 1.0f;

        auto checkAxis = [&](float start, float delta, float low, float high) {
            if (std::abs(delta) < 0.0001f) {
                return start >= low && start <= high;   // відрізок паралельний до цієї осі
            }
            float first = (low - start) / delta;
            float second = (high - start) / delta;
            enter = std::max(enter, std::min(first, second));
            exit = std::min(exit, std::max(first, second));
            return enter <= exit;
        };

        sf::Vector2f delta = to - from;
        sf::Vector2f end = rect.position + rect.size;
        return checkAxis(from.x, delta.x, rect.position.x, end.x)
            && checkAxis(from.y, delta.y, rect.position.y, end.y);
    }
}

// --- КАРТА ВІДСТАНЕЙ ---

int DistanceMap::cellIndex(sf::Vector2f point) const {
    int column = static_cast<int>((point.x - m_origin.x) / CELL_SIZE);
    int row = static_cast<int>((point.y - m_origin.y) / CELL_SIZE);
    column = std::clamp(column, 0, m_columns - 1);
    row = std::clamp(row, 0, m_rows - 1);
    return row * m_columns + column;
}

sf::Vector2f DistanceMap::cellCenter(int index) const {
    float column = static_cast<float>(index % m_columns);
    float row = static_cast<float>(index / m_columns);
    return m_origin + sf::Vector2f(column + 0.5f, row + 0.5f) * CELL_SIZE;
}

// Алгоритм Дейкстри: починаємо від ворога і розходимося полем на сусідні клітинки,
// щоразу беручи найближчу з ще не оброблених
void DistanceMap::build(sf::Vector2f target, const Obstacles& obstacles, const sf::FloatRect& field, float tankRadius,
    const BattleMap* hotMap, bool hidesFromTarget)
{
    m_origin = field.position;
    m_columns = static_cast<int>(std::ceil(field.size.x / CELL_SIZE));
    m_rows = static_cast<int>(std::ceil(field.size.y / CELL_SIZE));
    std::size_t count = static_cast<std::size_t>(m_columns) * static_cast<std::size_t>(m_rows);

    // Проїзд клітинкою біля стіни дорогий, але не заборонений:
    // інакше бот не знайшов би шляху до ворога, що притиснувся до стіни
    std::vector<float> costs(count, 1.0f);
    for (std::size_t i = 0; i < count; ++i) {
        sf::Vector2f center = cellCenter(static_cast<int>(i));
        if (hotMap && hotMap->isHot(center)) costs[i] = 5.0f;
        if (hidesFromTarget) {
            // Відкрита клітинка втричі дорожча, тому довший шлях за стінами вигідніший
            bool isCovered = std::any_of(obstacles.begin(), obstacles.end(), [&](const sf::RectangleShape& block) {
                return segmentHitsRect(target, center, block.getGlobalBounds());
            });
            if (!isCovered) costs[i] = 3.0f;
        }
        for (const auto& block : obstacles) {
            if (expand(block.getGlobalBounds(), tankRadius).contains(center)) {
                costs[i] = 12.0f;
                break;
            }
        }
    }

    m_distances.assign(count, std::numeric_limits<float>::max());

    // Черга завжди віддає пару з найменшою відстанню
    using Item = std::pair<float, int>;     // відстань, номер клітинки
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> queue;

    int start = cellIndex(target);
    m_distances[start] = 0.0f;
    queue.push({ 0.0f, start });

    while (!queue.empty()) {
        auto [distance, index] = queue.top();
        queue.pop();
        if (distance > m_distances[index]) continue;    // уже знайшли коротший шлях

        int column = index % m_columns;
        int row = index / m_columns;

        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                int nextColumn = column + dx;
                int nextRow = row + dy;
                if (dx == 0 && dy == 0) continue;
                if (nextColumn < 0 || nextColumn >= m_columns || nextRow < 0 || nextRow >= m_rows) continue;

                int next = nextRow * m_columns + nextColumn;
                float step = (dx != 0 && dy != 0) ? CELL_SIZE * 1.414f : CELL_SIZE;
                float nextDistance = distance + step * costs[next];

                if (nextDistance < m_distances[next]) {
                    m_distances[next] = nextDistance;
                    queue.push({ nextDistance, next });
                }
            }
        }
    }
}

float DistanceMap::distanceFrom(sf::Vector2f point) const {
    return m_distances[cellIndex(point)];
}

sf::Vector2f DistanceMap::directionFrom(sf::Vector2f point) const {
    // Дивимося на 3 клітинки в 16 боків і беремо той, де відстань до ворога найменша
    sf::Vector2f best{ 0.0f, 1.0f };
    float bestDistance = std::numeric_limits<float>::max();

    for (int i = 0; i < 16; ++i) {
        sf::Vector2f direction = directionOf(sf::degrees(static_cast<float>(i) * 22.5f));
        float distance = distanceFrom(point + direction * CELL_SIZE * 3.0f);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = direction;
        }
    }
    return best;
}

// --- ГОЛОВНЕ РІШЕННЯ ---

void Bot::reset(const BotSkill& skill) {
    *this = Bot{};      // забуваємо все, що було в минулому бою
    m_skill = skill;
    m_nextBush = static_cast<std::size_t>(std::rand() % 2);    // щоб не шукав завжди в тому самому порядку
}

TankInput Bot::decide(const Tank& me, const Tank& enemy, const BattleMap& map, const sf::FloatRect& field) {
    TankInput input;
    if (me.isDead() || enemy.isDead()) return input;

    m_me = &me;
    m_enemy = &enemy;
    m_map = &map;
    m_field = field;

    lookForEnemy();
    updateStrafe();
    updateMistakes();
    if (m_skill.rushes) updateDash();

    if (m_frame % MAP_INTERVAL == 0) {
        m_distanceMap.build(m_enemyPosition, map.obstacles, field, me.getBodySize().length() / 2.0f + 1.0f,
            me.isFireproof() ? nullptr : &map, m_skill.rushes && !m_isDashing);
    }
    if (m_frame % m_skill.thinkInterval == 0) {
        findThreats();
        m_move = chooseMove();
    }
    if (m_skill.rushes) checkIfStuck();
    if (m_escapeFrames > 0) {
        m_escapeFrames--;
        m_move = m_escapeMove;
    }
    m_frame++;

    input.up = m_move.drive > 0;
    input.down = m_move.drive < 0;
    input.right = m_move.turn > 0;
    input.left = m_move.turn < 0;
    input.nitro = m_move.nitro;

    aim(input);
    input.shoot = shouldShoot();
    // Струмінь вогнемета не переривають: шкода росте, поки він безперервний
    if (input.shoot && m_skill.shotPause > 0 && me.getWeapon() != WeaponType::FLAMETHROWER) {
        m_shotPause = std::rand() % m_skill.shotPause;
    }
    return input;
}

// --- СПОСТЕРЕЖЕННЯ ---

// Кущ ховає ворога, доки той не вистрілить або доки бот не під'їде впритул
bool Bot::isEnemyVisible() const {
    float distance = (m_enemy->getPosition() - m_me->getPosition()).length();
    return !m_map->isInBush(m_enemy->getPosition())
        || m_enemy->hasShotRecently()
        || distance < SIGHT_IN_BUSH;
}

void Bot::lookForEnemy() {
    bool couldSee = m_canSeeEnemy;
    m_canSeeEnemy = isEnemyVisible();

    if (m_canSeeEnemy) {
        sf::Vector2f position = m_enemy->getPosition();
        if (couldSee) {
            // Згладжуємо, щоб приціл не смикався від кожного дрібного руху ворога
            m_enemyVelocity = m_enemyVelocity * 0.7f + (position - m_enemyPosition) * 0.3f;
        }
        m_enemyPosition = position;
        m_lostFrames = 0;
        return;
    }

    // Ворог сховався: пам'ятаємо лише місце, де бачили його востаннє
    m_enemyVelocity = { 0.0f, 0.0f };
    m_lostFrames++;

    // Під'їхали, а його там немає: перевіряємо кущі по черзі
    bool isPlaceChecked = (m_enemyPosition - m_me->getPosition()).length() < SIGHT_IN_BUSH;
    if (isPlaceChecked) {
        m_enemyPosition = m_map->bushes[m_nextBush].center;
        m_nextBush = (m_nextBush + 1) % m_map->bushes.size();
    }
}

// Час від часу міняємо напрямок їзди, щоб у бота було важче влучити
void Bot::updateStrafe() {
    m_strafeTimer--;
    if (m_strafeTimer <= 0) {
        m_strafeDirection = (std::rand() % 2 == 0) ? 1 : -1;
        m_strafeTimer = 50 + std::rand() % 70;
    }
}

// Чи може ворог влучити в танк, що стоїть тут. Перевіряємо центр і обидва борти
bool Bot::isExposed(sf::Vector2f position) const {
    sf::Vector2f line = position - m_enemyPosition;
    if (line.length() < 1.0f) return true;
    sf::Vector2f side = line.perpendicular().normalized() * SIDE_CHECK;

    return isPathClear(m_enemyPosition, position)
        || isPathClear(m_enemyPosition, position + side)
        || isPathClear(m_enemyPosition, position - side);
}

// Вирішує, коли вискочити з укриття, а коли знову сховатися
void Bot::updateDash() {
    float distance = (m_enemyPosition - m_me->getPosition()).length();
    float reach = m_me->getFlameReach();

    if (m_isDashing) {
        // Нітро скінчилося, а ворог далеко: ривок не вдався
        if (m_me->getNitro() < 3.0f && distance > reach + 60.0f) {
            m_isDashing = false;
            m_waitFrames = 0;
        }
        return;
    }

    m_waitFrames++;
    bool isClose = distance < reach + DASH_DISTANCE;
    bool hasNitro = m_me->getNitro() > DASH_NITRO;
    bool isSafeMoment = !m_enemy->isReadyToShoot();     // ворог щойно вистрілив або перегрівся

    if (distance < reach + 30.0f                        // ворог сам під'їхав
        || (isClose && hasNitro && isSafeMoment)
        || m_waitFrames > MAX_WAIT + static_cast<int>(distance / 3.0f)) {
        m_isDashing = true;
    }
}

// Кожен варіант руху бот прораховує як один тривалий рух, тому в тісному куті
// жоден може не підійти. Тоді просто здає назад або вперед із поворотом у випадковий бік
void Bot::checkIfStuck() {
    if (m_frame % STUCK_CHECK != 0) return;

    sf::Vector2f position = m_me->getPosition();
    bool isStanding = (position - m_checkedPosition).length() < 8.0f;
    bool isEnemyFar = (m_enemyPosition - position).length() > m_me->getFlameReach();
    m_checkedPosition = position;

    if (m_isDashing && isStanding && (isEnemyFar || !isExposed(position))) {
        m_escapeFrames = ESCAPE_TIME;
        m_escapeMove.drive = (std::rand() % 2 == 0) ? 1 : -1;
        m_escapeMove.turn = (std::rand() % 2 == 0) ? 1 : -1;
    }
}

// Підкрадається: їде за стінами, а біля останнього укриття чекає слушної миті
float Bot::rateSneaking(const Body& body, const Move& move) const {
    float rating = -m_distanceMap.distanceFrom(body.position) * 0.3f;

    sf::Vector2f forward = directionOf(body.rotation);
    rating += std::abs(forward.dot(m_distanceMap.directionFrom(body.position))) * 40.0f;

    if (isExposed(body.position)) {
        rating -= 90.0f;
        if (move.drive == 0) rating -= 60.0f;       // на відкритому місці не стоїмо
    }
    // Нітро бережемо для ривка. Виняток - коли нас уже видно і треба швидко сховатися
    if (move.nitro) rating -= isExposed(m_me->getPosition()) ? 5.0f : 80.0f;
    return rating;
}

// Людські помилки: похибка прицілу і запізніла реакція
void Bot::updateMistakes() {
    if (m_shotPause > 0) m_shotPause--;

    m_aimErrorTimer--;
    if (m_aimErrorTimer <= 0) {
        // Випадкове число від -1 до 1
        float random = static_cast<float>(std::rand() % 201 - 100) / 100.0f;
        m_aimError = random * m_skill.aimError;
        m_aimErrorTimer = 30 + std::rand() % 30;
    }

    // Пам'ятаємо стільки позицій, скільки кадрів триває реакція
    m_seenPositions.push_back(m_enemyPosition);
    if (m_seenPositions.size() > static_cast<std::size_t>(m_skill.reactionTime) + 1) {
        m_seenPositions.erase(m_seenPositions.begin());
    }
}

// Де бот бачить ворога, коли цілиться: там, де той був reactionTime кадрів тому
sf::Vector2f Bot::getAimPosition() const {
    return m_seenPositions.front();
}

void Bot::findThreats() {
    m_threats.clear();

    for (const auto& bullet : m_enemy->getBullets()) {
        if (!bullet.isAlive()) continue;

        Threat threat{ bullet.getPosition(), bullet.getVelocity(), LOOK_AHEAD };

        // Кулю, що спершу вріжеться в стіну, далі стіни не боїмося
        for (int frame = 1; frame <= LOOK_AHEAD; ++frame) {
            sf::Vector2f position = threat.position + threat.velocity * static_cast<float>(frame);
            if (hitsObstacle(expand({ position, { 0.0f, 0.0f } }, BULLET_HALF_SIZE))) {
                threat.framesLeft = frame;
                break;
            }
        }
        m_threats.push_back(threat);
    }
}

// --- РУХ ---

// Перебирає всі варіанти руху, прораховує кожен наперед і повертає найкращий
Bot::Move Bot::chooseMove() const {
    Move best;
    float bestRating = std::numeric_limits<float>::lowest();

    for (int drive : { 1, -1, 0 }) {
        for (int turn : { 0, 1, -1 }) {
            for (bool nitro : { false, true }) {
                if (nitro && (drive == 0 || m_me->getNitro() < 2.0f)) continue;

                Move move{ drive, turn, nitro };
                float rating = rateMove(move);

                // Невелика перевага поточному руху, щоб бот не смикався між двома однаковими варіантами
                if (drive == m_move.drive && turn == m_move.turn) rating += 3.0f;

                if (rating > bestRating) {
                    bestRating = rating;
                    best = move;
                }
            }
        }
    }
    return best;
}

float Bot::rateMove(const Move& move) const {
    Body body{ m_me->getPosition(), m_me->getBodyRotation() };
    std::vector<bool> hasHit(m_threats.size(), false);
    float rating = 0.0f;

    for (int frame = 1; frame <= LOOK_AHEAD; ++frame) {
        simulateFrame(body, move);
        if (!m_me->isFireproof() && m_map->isHot(body.position)) rating -= 3.0f;
        if (m_threats.empty() || frame > m_skill.dodgeFrames) continue;

        // Чи влучить у нас якась куля в цьому майбутньому кадрі
        sf::FloatRect box = expand(bodyBox(body.position, body.rotation), BULLET_HALF_SIZE + 3.0f);
        for (std::size_t i = 0; i < m_threats.size(); ++i) {
            const Threat& threat = m_threats[i];
            if (hasHit[i] || frame > threat.framesLeft) continue;

            if (box.contains(threat.position + threat.velocity * static_cast<float>(frame))) {
                hasHit[i] = true;
                rating -= 1000.0f;
            }
        }
    }

    return rating + ratePosition(body, move);
}

// Наскільки вигідно опинитися в такому положенні
float Bot::ratePosition(const Body& body, const Move& move) const {
    if (m_skill.rushes && !m_isDashing) return rateSneaking(body, move);

    float rating = 0.0f;
    sf::Vector2f enemyPosition = m_enemyPosition;
    sf::Vector2f toEnemy = enemyPosition - body.position;
    float distance = toEnemy.length();
    sf::Vector2f forward = directionOf(body.rotation);

    bool usesFlame = m_me->getWeapon() == WeaponType::FLAMETHROWER;
    bool enemyUsesFlame = m_enemy->getWeapon() == WeaponType::FLAMETHROWER;
    bool canFight = distance < preferredDistance() * 1.6f && isPathClear(body.position, enemyPosition);

    // Ворог давно в кущах: не чекаємо здалеку, а їдемо перевіряти, де він
    if (m_lostFrames > BLIND_FIRE_TIME) canFight = false;

    if (canFight) {
        rating += 80.0f;
        rating -= std::abs(distance - preferredDistance()) * 0.25f;

        if (!usesFlame && distance > 1.0f) {
            // Стаємо боком до ворога: тоді від кулі можна ухилитися, просто поїхавши вперед або назад
            float facing = std::abs(forward.dot(toEnemy / distance));   // 1 - носом до ворога, 0 - боком
            rating += (1.0f - facing) * 50.0f;

            if (move.drive == m_strafeDirection) rating += 25.0f;
            if (move.drive == 0) rating -= 20.0f;
        }
    }
    else {
        // Ворог за стіною або далеко: їдемо до нього в об'їзд
        rating -= m_distanceMap.distanceFrom(body.position) * 0.3f;

        // Вперед і назад танк їде однаково, тому важлива лише вісь корпусу
        sf::Vector2f direction = m_distanceMap.directionFrom(body.position);
        rating += std::abs(forward.dot(direction)) * 40.0f;
        if (move.drive == 0) rating -= 20.0f;
    }

    // Не стоїмо на лінії вогню. Заряджений лазер убиває з одного влучання, тому він найстрашніший
    if (m_skill.avoidsAim && m_canSeeEnemy && !enemyUsesFlame && (m_enemy->isCharging() || m_enemy->isReadyToShoot())) {
        sf::Vector2f aimEnd = enemyPosition + directionOf(m_enemy->getTurretRotation()) * distance * 1.2f;
        sf::FloatRect box = expand(bodyBox(body.position, body.rotation), BULLET_HALF_SIZE);

        if (segmentHitsRect(enemyPosition, aimEnd, box) && isPathClear(enemyPosition, body.position)) {
            rating -= m_enemy->isCharging() ? 400.0f : 30.0f;
        }
    }

    // Від вогнемета тримаємося далі, ніж він дістає
    float safeDistance = m_enemy->getFlameReach() + 60.0f;
    if (enemyUsesFlame && !usesFlame && distance < safeDistance) {
        rating -= (safeDistance - distance) * 4.0f;
    }

    // Нітро без потреби не витрачаємо
    if (move.nitro) {
        float reserve = m_skill.rushes ? 0.0f : NITRO_RESERVE;
        rating -= m_me->getNitro() > reserve ? (m_skill.rushes ? 3.0f : 8.0f) : 60.0f;
    }
    return rating;
}

// Повторює правила руху з Tank::update, але не чіпає справжній танк
void Bot::simulateFrame(Body& body, const Move& move) const {
    sf::Angle rotation = body.rotation + sf::degrees(m_me->getBodyRotationSpeed() * static_cast<float>(move.turn));
    sf::FloatRect enemyBox = getEnemyBox(m_enemyPosition);
    bool startsHittingTank = overlaps(bodyBox(body.position, rotation), enemyBox)
        && !overlaps(bodyBox(body.position, body.rotation), enemyBox);

    if (!hitsObstacle(bodyBox(body.position, rotation)) && !startsHittingTank) {
        body.rotation = rotation;
    }

    float speed = m_me->getSpeed() * (move.nitro ? Tank::NITRO_FACTOR : 1.0f);
    sf::Vector2f offset = directionOf(body.rotation) * speed * static_cast<float>(move.drive);

    // Осі окремо, як у Tank::updateMovement. Ворога вважаємо нерухомим
    for (sf::Vector2f part : { sf::Vector2f(offset.x, 0.0f), sf::Vector2f(0.0f, offset.y) }) {
        sf::FloatRect box = bodyBox(body.position + part, body.rotation);
        bool movesToEnemy = part.dot(m_enemyPosition - body.position) > 0.0f;

        if (!hitsObstacle(box) && !(movesToEnemy && overlaps(box, enemyBox))) {
            body.position += part;
        }
    }

    sf::Vector2f half = bodyBox(body.position, body.rotation).size / 2.0f;
    sf::Vector2f end = m_field.position + m_field.size;
    body.position.x = std::clamp(body.position.x, m_field.position.x + half.x, end.x - half.x);
    body.position.y = std::clamp(body.position.y, m_field.position.y + half.y, end.y - half.y);
}

// --- СТРІЛЬБА ---

// Куди повернути вежу, щоб куля і ворог опинилися в одному місці одночасно
sf::Angle Bot::chooseTurretRotation() const {
    sf::Vector2f me = m_me->getPosition();
    sf::Vector2f target = getAimPosition();

    if (m_me->getWeapon() != WeaponType::FLAMETHROWER) {
        // Час польоту залежить від точки зустрічі, а вона від часу польоту.
        // Тому уточнюємо відповідь кілька разів
        for (int i = 0; i < 4; ++i) {
            float flightTime = (target - me).length() / m_me->getShotSpeed();
            target = getAimPosition() + m_enemyVelocity * flightTime;
        }
    }
    return rotationTo(target - me) + sf::degrees(m_aimError);
}

void Bot::aim(TankInput& input) const {
    float difference = differenceDeg(m_me->getTurretRotation(), chooseTurretRotation());

    // Вежа рухається кроками. Якщо лишилося менше половини кроку, ближче вже не стане
    float tolerance = Tank::TURRET_ROTATION_SPEED / 2.0f;
    input.turretRight = difference > tolerance;
    input.turretLeft = difference < -tolerance;
}

bool Bot::shouldShoot() const {
    if (m_lostFrames > BLIND_FIRE_TIME || m_shotPause > 0) return false;

    if (m_me->getWeapon() == WeaponType::FLAMETHROWER) {
        return flameWillHit();
    }
    // Бот стежить за перегрівом: краще зачекає, ніж залишиться без зброї
    return m_me->isReadyToShoot() && !m_me->willOverheat() && bulletWillHit();
}

// Прораховує політ кулі кадр за кадром: влучить вона у ворога чи в стіну
bool Bot::bulletWillHit() const {
    sf::Vector2f bullet = m_me->getPosition();
    // Про свою похибку бот не знає, тому рахує так, ніби її немає
    sf::Angle rotation = m_me->getTurretRotation() - sf::degrees(m_aimError);
    sf::Vector2f velocity = directionOf(rotation) * m_me->getShotSpeed();
    sf::FloatRect enemyBox = expand(getEnemyBox(getAimPosition()), BULLET_HALF_SIZE - 2.0f);

    for (int frame = 1; frame <= SHOT_LOOK_AHEAD; ++frame) {
        bullet += velocity;
        enemyBox.position += m_enemyVelocity;

        if (!m_field.contains(bullet)) return false;
        if (hitsObstacle(expand({ bullet, { 0.0f, 0.0f } }, BULLET_HALF_SIZE))) return false;
        if (enemyBox.contains(bullet)) return true;
    }
    return false;
}

bool Bot::flameWillHit() const {
    sf::Vector2f toEnemy = m_enemyPosition - m_me->getPosition();
    float difference = differenceDeg(m_me->getTurretRotation(), rotationTo(toEnemy));
    return toEnemy.length() < m_me->getFlameReach() && std::abs(difference) < 20.0f
        && isPathClear(m_me->getPosition(), m_enemyPosition);
}

// --- ГЕОМЕТРІЯ ---

// Прямокутник, який займає повернутий корпус (те саме, що Tank::getBounds, але для будь-якого положення)
sf::FloatRect Bot::bodyBox(sf::Vector2f position, sf::Angle rotation) const {
    sf::Vector2f size = m_me->getBodySize();
    float sine = std::abs(std::sin(rotation.asRadians()));
    float cosine = std::abs(std::cos(rotation.asRadians()));

    sf::Vector2f boxSize(size.x * cosine + size.y * sine, size.x * sine + size.y * cosine);
    return { position - boxSize / 2.0f, boxSize };
}

// Місце, яке займав би ворожий танк у цій точці
sf::FloatRect Bot::getEnemyBox(sf::Vector2f position) const {
    sf::Vector2f size = m_enemy->getBounds().size;
    return { position - size / 2.0f, size };
}

bool Bot::hitsObstacle(const sf::FloatRect& box) const {
    for (const auto& block : m_map->obstacles) {
        if (overlaps(box, block.getGlobalBounds())) return true;
    }
    return false;
}

// Чи долетить куля з from у to, не зачепивши стіну
bool Bot::isPathClear(sf::Vector2f from, sf::Vector2f to) const {
    for (const auto& block : m_map->obstacles) {
        if (segmentHitsRect(from, to, expand(block.getGlobalBounds(), BULLET_HALF_SIZE))) return false;
    }
    return true;
}

// З якої відстані боту найзручніше воювати
float Bot::preferredDistance() const {
    switch (m_me->getWeapon()) {
    case WeaponType::FLAMETHROWER: return m_skill.rushes ? 75.0f : 95.0f;
    case WeaponType::LASER: return 380.0f;
    default: return 280.0f;
    }
}
