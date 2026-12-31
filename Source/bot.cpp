#include "bot.h"
#include "config.h"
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
    const float AUTO_RESUME_HEAT = 0.35f;   // автомат знову стріляє, коли дуло охололо до цієї частки
    const int BLIND_FIRE_TIME = 90;         // стільки кадрів стріляє туди, де ворог щойно зник

    const float CELL_SIZE = 20.0f;          // розмір клітинки карти відстаней
    const float BULLET_HALF_SIZE = 8.0f;
    const int FLAME_REACTION = 20;          // через стільки кадрів у струмені розуміє, що його палять
    const int FLAME_MEMORY = 60;            // стільки кадрів після цього остерігається
    const int FLAME_STEP = 15;              // раз на скільки кадрів уперед перевіряє, чи буде у вогні
    const float FLAME_PENALTY = 45.0f;
    const float FLAME_ALARM = 30.0f;        // ще на стільки раніше бос кидає укриття й починає відходити
    const float TIGHT_PART = 0.75f;         // ближче до стіни за цю частку радіуса танк ледве пролазить

    // Струм на електростанції
    const int ELECTRIC_STEP = 4;            // перевіряємо кожен четвертий кадр прорахунку
    const float ELECTRIC_MARGIN = 8.0f;     // запас навколо корпусу
    const float FENCE_CLEARANCE = 50.0f;    // на стільки центр танка має від'їхати від лінії паркана
    const float ELECTRIC_PENALTY = 70.0f;   // за кожну таку перевірку під струмом

    // Ривок
    // Поведінка під обстрілом
    const float STANDING_DISTANCE = 18.0f;  // менший шлях за прорахунок - це стояти на місці
    const float HEAVY_DAMAGE = 45.0f;       // такої кулі бояться понад усе
    const float DASH_CAUTION = 5.0f;        // чим більше, тим сильніше вогнеметник петляє під кулями
    const float REFILL_PART = 0.35f;        // з таким запасом палива вже можна в бій
    const float REVERSE_PENALTY = 30.0f;
    const float PRESSURE_FADE = 0.3f;       // за кадр: втрачені 20 здоров'я забуваються за секунду
    const float PRESSURE_LIMIT = 15.0f;
    const int RETREAT_TIME = 100;           // кадрів тікає за стіну
    const int COVER_WAIT = 90;              // найдовше стільки кадрів чекає в укритті слушної миті
    const float SEARCH_RANGE = 700.0f;      // далі місця не шукає
    const float SEARCH_STEP = 25.0f;
    const float HIDDEN_SIDE = 36.0f;        // половина ширини танка: борти теж мають бути за стіною
    const float SHOT_SIDE = 12.0f;
    const float ARRIVE_RADIUS = 14.0f;      // в укритті ставати треба точніше, ніж на плиту
    const float CHASE_DISTANCE = 150.0f;    // так близько під'їжджає до сповільненого ворога
    const float GOAL_RADIUS = 30.0f;        // так близько до цілі бот уже зупиняється
    const float DASH_NITRO = 40.0f;         // з меншим запасом нітро не виїжджає з укриття
    const float DASH_DISTANCE = 280.0f;     // з такої відстані вже кидається
    const float DASH_FAILED = 60.0f;        // нітро скінчилося, а до вогню ще стільки: ривок захлинувся
    const float DASH_PROGRESS = 0.6f;       // наскільки в ривку важливо наближатися, а не петляти
    const float DETOUR = 1.2f;              // дорога до ворога трохи довша за пряму
    const int PATIENCE = 240;               // якщо за стільки кадрів не наблизився, кидається, навіть коли нітро замало
    const float SNEAK_PROGRESS = 60.0f;     // на стільки за цей час має скоротитися дорога до ворога
    const int MAX_WAIT = 60;                // найдовше чекає близько секунди, потім кидається однаково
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

    // Квадрат, який займає куля
    OrientedBox bulletShape(sf::Vector2f position) {
        return { position, sf::Vector2f(BULLET_HALF_SIZE, BULLET_HALF_SIZE) * 2.0f, sf::Angle::Zero };
    }

    // Те саме для повернутого прямокутника: дивимось на відрізок з його боку, де він рівний
    bool segmentHitsBox(sf::Vector2f from, sf::Vector2f to, const OrientedBox& box) {
        return segmentHitsRect(box.toLocal(from), box.toLocal(to), { -box.size / 2.0f, box.size });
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
    const BattleMap* hotMap, std::optional<sf::Vector2f> threat, bool isSmooth)
{
    m_isSmooth = isSmooth;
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
        if (hotMap) {
            // Дорога довша за секунду, тому шлях оминає все, що ввімкнеться найближчим часом
            sf::FloatRect tankBox = expand({ center, { 0.0f, 0.0f } }, tankRadius);
            for (float seconds : { 0.0f, 0.5f, 1.0f, 1.5f }) {
                if (hotMap->willShock(tankBox, seconds)) costs[i] = 9.0f;
            }
        }
        if (threat) {
            // Відкрита клітинка втричі дорожча, тому довший шлях за стінами вигідніший
            bool isCovered = std::any_of(obstacles.begin(), obstacles.end(), [&](const sf::RectangleShape& block) {
                return segmentHitsRect(*threat, center, block.getGlobalBounds());
            });
            if (!isCovered) costs[i] = 3.0f;
        }
        for (const auto& block : obstacles) {
            if (expand(block.getGlobalBounds(), tankRadius).contains(center)) {
                // Де танк ще пролізе боком, там дорога лише трохи гірша. Інакше виходять різкі сходинки
                bool isTight = expand(block.getGlobalBounds(), tankRadius * TIGHT_PART).contains(center);
                costs[i] = std::max(costs[i], isSmooth && !isTight ? 4.0f : 12.0f);
                if (costs[i] >= 12.0f) break;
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
    if (!m_isSmooth) return m_distances[cellIndex(point)];

    // Середнє з чотирьох найближчих клітинок: що ближчий центр, то більша його вага
    sf::Vector2f shifted = (point - m_origin) / CELL_SIZE - sf::Vector2f(0.5f, 0.5f);
    sf::Vector2f part(shifted.x - std::floor(shifted.x), shifted.y - std::floor(shifted.y));
    sf::Vector2f corner = point - part * CELL_SIZE;

    float distance = 0.0f;
    for (float dx : { 0.0f, 1.0f }) {
        for (float dy : { 0.0f, 1.0f }) {
            float weight = (dx > 0.0f ? part.x : 1.0f - part.x) * (dy > 0.0f ? part.y : 1.0f - part.y);
            distance += weight * m_distances[cellIndex(corner + sf::Vector2f(dx, dy) * CELL_SIZE)];
        }
    }
    return distance;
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
    updatePressure();
    updateFlameNotice();
    if (m_skill.rushes && !m_isRefilling) updateDash();
    if (fightsFromCover()) updateCover();

    if (m_frame % MAP_INTERVAL == 0) {
        // Від чиїх очей ховати дорогу: коли підкрадається або коли бос тікає лікуватися
        if (fightsFromCover() || m_retreatFrames > 0) m_cover = findPlace(true);
        if (fightsFromCover()) m_firePoint = findPlace(false);
        auto destination = getDestination();
        bool isHiding = destination || (m_skill.rushes && !m_isDashing);
        m_distanceMap.build(destination.value_or(m_enemyPosition), map.obstacles, field, me.getBodySize().length() / 2.0f + 1.0f,
            me.isFireproof() ? nullptr : &map, isHiding ? std::optional(m_enemyPosition) : std::nullopt, m_skill.rushes);
    }
    if (m_frame % m_skill.thinkInterval == 0) {
        findThreats();
        m_move = chooseMove();
    }
    if (m_skill.rushes || getDestination()) checkIfStuck();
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
    input.shoot = me.usesChargeShot() ? shouldHoldCharge() : shouldShoot();
    // Струмінь вогнемета не переривають: шкода росте, поки він безперервний
    if (input.shoot && m_skill.shotPause > 0 && !me.usesJet() && !me.usesChargeShot()) {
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
        // Далі повз би відкритим полем як мішень, тому відходить і набирає нітро для нового ривка
        if (m_me->getNitro() < 3.0f && !canReachEnemy()) regroup();
        return;
    }
    if (m_isRegrouping) {
        m_retreatFrames = 2;            // укриття стає метою, поки не набереться нітро
        if (m_me->getNitro() < DASH_NITRO && distance > reach) return;
        m_isRegrouping = false;
        m_retreatFrames = 0;
        m_waitFrames = 0;
        m_sneakFrames = 0;
        m_frame = 0;
    }

    m_waitFrames++;
    bool isClose = distance < reach + DASH_DISTANCE;
    bool hasNitro = m_me->getNitro() > DASH_NITRO;
    bool isSafeMoment = !m_enemy->isReadyToShoot();     // ворог щойно вистрілив або перегрівся

    if (distance < reach + 30.0f                        // ворог сам під'їхав
        || (isClose && hasNitro && isSafeMoment)
        || (isClose && hasNitro && m_waitFrames > MAX_WAIT + static_cast<int>(distance / 8.0f))
        || isSneakingStalled()) {
        m_isDashing = true;
        m_sneakFrames = 0;
    }
}

// Чи крадеться марно: час минув, а дорога до ворога майже не скоротилася.
// Поки вона коротшає, поспішати нікуди: ривок здалеку лише спалив би нітро
bool Bot::isSneakingStalled() {
    m_sneakFrames++;
    if (m_sneakFrames <= MAP_INTERVAL) return false;        // мапа відстаней ще могла не оновитися

    float left = m_distanceMap.distanceFrom(m_me->getPosition());
    if (m_sneakFrames == MAP_INTERVAL + 1) m_sneakDistance = left;
    if (m_sneakFrames <= PATIENCE) return false;

    m_sneakFrames = 0;
    return left > m_sneakDistance - SNEAK_PROGRESS;
}

// Чи доїде до ворога і без нітро
bool Bot::canReachEnemy() const {
    float distance = (m_enemyPosition - m_me->getPosition()).length();
    return distance < m_me->getFlameReach() + DASH_FAILED;
}

// Чи вистачить нітро, щоб доїхати туди, де ворога вже дістане вогонь
bool Bot::hasNitroForDash() const {
    float distance = (m_enemyPosition - m_me->getPosition()).length();
    return distance * DETOUR < m_me->getFlameReach() + m_me->getNitroRange();
}

// Чи до стіни їхати менше, ніж до ворога. Якщо ні, відступ під кулями лише згаяв би час
bool Bot::isCoverNearer() const {
    if (!m_cover) return false;
    sf::Vector2f position = m_me->getPosition();
    float toFight = (m_enemyPosition - position).length() - m_me->getFlameReach();
    return (*m_cover - position).length() < toFight;
}

// Відходить за стіну набирати нітро. false - ховатися задалеко, краще тиснути далі
bool Bot::regroup() {
    m_cover = findPlace(true);
    if (!isCoverNearer()) return false;

    m_isDashing = false;
    m_isRegrouping = true;
    m_retreatFrames = 2;
    m_frame = 0;                // шлях до укриття треба порахувати відразу
    return true;
}

bool Bot::isAfraidOfFlame() const {
    return m_enemy->usesJet() && !m_me->usesJet();
}

// Здалеку воює з-за стіни проти будь-якої зброї. Але коли вогнемет уже близько, стіна не рятує:
// за нею він якраз і під'їде впритул. Тоді краще бачити його й відходити
bool Bot::fightsFromCover() const {
    if (!m_skill.usesCover) return false;
    float distance = (m_enemyPosition - m_me->getPosition()).length();
    return !isAfraidOfFlame() || distance > m_enemy->getFlameReach() + m_skill.flameMargin + FLAME_ALARM;
}

// Б'ється з-за стіни: сховався, перезарядився, дочекався слушної миті, визирнув, вистрілив - і назад
void Bot::updateCover() {
    bool isReady = m_me->isReadyToShoot() && m_shotPause <= 0;
    bool wasPeeking = m_isPeeking;

    if (m_isPeeking) {
        // Сповільненого ворога добиваємо, не ховаючись
        if (!isReady && !m_enemy->isShocked()) m_isPeeking = false;
    }
    else {
        m_waitFrames++;
        bool isSafeMoment = !m_enemy->isReadyToShoot() || m_enemy->isShocked();
        if (isReady && (isSafeMoment || m_waitFrames > COVER_WAIT)) m_isPeeking = true;
    }

    if (m_isPeeking != wasPeeking) {
        m_waitFrames = 0;
        m_frame = 0;            // намір змінився: шлях треба порахувати відразу
    }
}

bool Bot::isHidden(sf::Vector2f position) const {
    sf::Vector2f line = position - m_enemyPosition;
    if (line.length() < 1.0f) return false;
    sf::Vector2f side = line.perpendicular().normalized() * HIDDEN_SIDE;
    return !isPathClear(m_enemyPosition, position)
        && !isPathClear(m_enemyPosition, position + side)
        && !isPathClear(m_enemyPosition, position - side);
}

bool Bot::hasClearShot(sf::Vector2f position) const {
    sf::Vector2f line = m_enemyPosition - position;
    if (line.length() < 1.0f) return true;
    sf::Vector2f side = line.perpendicular().normalized() * SHOT_SIDE;
    return line.length() < preferredDistance() * 1.6f
        && isPathClear(position + side, m_enemyPosition + side)
        && isPathClear(position - side, m_enemyPosition - side);
}

// Найближче місце, де ворог не дістане (isCover) або звідки можна вистрілити.
// Не надто далеко від ворога і не впритул до нього
std::optional<sf::Vector2f> Bot::findPlace(bool isCover) const {
    sf::Vector2f position = m_me->getPosition();
    float radius = m_me->getBodySize().length() / 2.0f;

    std::optional<sf::Vector2f> best;
    float bestCost = SEARCH_RANGE;
    for (float y = m_field.position.y + radius; y <= m_field.position.y + m_field.size.y - radius; y += SEARCH_STEP) {
        for (float x = m_field.position.x + radius; x <= m_field.position.x + m_field.size.x - radius; x += SEARCH_STEP) {
            sf::Vector2f point(x, y);
            float cost = (point - position).length()
                + std::abs((point - m_enemyPosition).length() - preferredDistance()) * 0.4f;
            if (cost >= bestCost) continue;

            bool isFree = std::none_of(m_map->obstacles.begin(), m_map->obstacles.end(), [&](const sf::RectangleShape& block) {
                return expand(block.getGlobalBounds(), radius).contains(point);
            });
            if (isFree && (isCover ? isHidden(point) : hasClearShot(point))) {
                best = point;
                bestCost = cost;
            }
        }
    }
    return best;
}

// Куди їхати, не зважаючи на бій: наказ боса, укриття або місце для пострілу. nullopt - воюємо звідси
std::optional<sf::Vector2f> Bot::getDestination() const {
    if (m_goal) return m_goal;
    if (m_retreatFrames > 0 && m_cover) return m_cover;
    if (!fightsFromCover()) return std::nullopt;
    if (!m_isPeeking) return m_cover;
    if (hasClearShot(m_me->getPosition())) return std::nullopt;
    return m_firePoint;
}

// Кожен варіант руху бот прораховує як один тривалий рух, тому в тісному куті
// жоден може не підійти. Тоді просто здає назад або вперед із поворотом у випадковий бік
void Bot::checkIfStuck() {
    if (++m_stuckTimer < STUCK_CHECK) return;
    m_stuckTimer = 0;

    sf::Vector2f position = m_me->getPosition();
    bool isStanding = (position - m_checkedPosition).length() < 8.0f;
    bool isEnemyFar = (m_enemyPosition - position).length() > m_me->getFlameReach();
    m_checkedPosition = position;

    bool isDashStuck = m_isDashing && (isEnemyFar || !isExposed(position));
    auto destination = getDestination();
    bool isGoalFar = destination && (*destination - position).length() > GOAL_RADIUS * 1.5f;

    if (isStanding && (isDashStuck || isGoalFar)) {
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

// Танк із плитами тримається до ворога носом, коли той може стріляти
float Bot::rateArmor(const Body& body) const {
    if (!m_me->hasArmor() || !isExposed(body.position)) return 0.0f;

    sf::Vector2f toEnemy = m_enemyPosition - body.position;
    if (toEnemy.length() < 1.0f) return 0.0f;
    return directionOf(body.rotation).dot(toEnemy.normalized()) * 45.0f;
}

// Людські помилки: похибка прицілу і запізніла реакція
void Bot::updateMistakes() {
    if (m_shotPause > 0) m_shotPause--;

    // Автомат стріляє довгими чергами. Без цього він біля межі перегріву видавав би по одній кулі
    if (m_me->willOverheat()) m_isCoolingGun = true;
    else if (m_me->getHeatPart() < AUTO_RESUME_HEAT) m_isCoolingGun = false;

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

        Threat threat{ bullet.getPosition(), bullet.getVelocity(), LOOK_AHEAD, bullet.getDamage() };

        // Кулю, що спершу вріжеться в стіну, далі стіни не боїмося
        for (int frame = 1; frame <= LOOK_AHEAD; ++frame) {
            sf::Vector2f position = threat.position + threat.velocity * static_cast<float>(frame);
            if (hitsObstacle(bulletShape(position))) {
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
                // Розвернути рух назад дорого: поки танк гальмує і рушає знову, він просто мішень
                // Вогнеметник, у якого не стріляють, розвертається вільно
                bool canTurnFreely = m_skill.rushes && m_threats.empty();
                if (drive * m_move.drive < 0 && !canTurnFreely) rating -= REVERSE_PENALTY;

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
        if (m_flameFrames >= FLAME_REACTION && frame % FLAME_STEP == 0
            && m_enemy->canFlameHit(shapeOf(body), m_map->obstacles)) {
            rating -= FLAME_PENALTY;
        }
        if (frame % ELECTRIC_STEP == 0) rating += rateElectricity(bodyBox(body.position, body.rotation), frame);
        if (m_threats.empty() || frame > m_skill.dodgeFrames) continue;

        // Чи влучить у нас якась куля в цьому майбутньому кадрі
        const OrientedBox shape = shapeOf(body);
        for (std::size_t i = 0; i < m_threats.size(); ++i) {
            const Threat& threat = m_threats[i];
            if (hasHit[i] || frame > threat.framesLeft) continue;

            if (shape.contains(threat.position + threat.velocity * static_cast<float>(frame), BULLET_HALF_SIZE + 3.0f)) {
                hasHit[i] = true;
                rating -= hitPenalty(threat);
            }
        }
    }

    return rating + ratePosition(body, move) + rateArmor(body);
}

// Штраф за струм, під який танк потрапить через frame кадрів.
// Бот знає, коли що вмикається, тому або встигає проїхати, або чекає збоку
float Bot::rateElectricity(const sf::FloatRect& box, int frame) const {
    // Босові плита не шкодить: він на ній заряджається (electric_boss.cpp)
    if (m_me->isFireproof()) return 0.0f;

    sf::FloatRect safeBox = expand(box, ELECTRIC_MARGIN);
    float seconds = static_cast<float>(frame) * FRAME_TIME;
    float rating = m_map->willShock(safeBox, seconds) ? -ELECTRIC_PENALTY : 0.0f;
    if (frame < LOOK_AHEAD) return rating;

    // Де опинимося в кінці: чи не вдарить там, поки не від'їдемо
    for (float later : { 0.3f, 0.6f, 0.9f }) {
        if (m_map->willShock(safeBox, seconds + later)) rating -= ELECTRIC_PENALTY;
    }
    // Перетинати лінію паркана можна, а стояти на ній ні, навіть на вимкненій.
    // Що далі від лінії, то менший штраф, тому бот бачить, у який бік виїжджати
    for (const auto& fence : m_map->fences) {
        sf::FloatRect line = fence.getBounds();
        if (!overlaps(safeBox, line)) continue;
        sf::Vector2f offset = box.getCenter() - line.getCenter();
        float distance = line.size.x < line.size.y ? std::abs(offset.x) : std::abs(offset.y);
        rating -= std::max(FENCE_CLEARANCE - distance, 0.0f) * 4.0f;
    }
    return rating;
}

// Штраф за те, що ворожий вогнемет майже дістає. Своєму вогнемету близькість лише на руку
float Bot::flameDanger(sf::Vector2f position) const {
    if (!isAfraidOfFlame()) return 0.0f;
    float distance = (m_enemyPosition - position).length();
    return std::max(m_enemy->getFlameReach() + m_skill.flameMargin - distance, 0.0f) * 4.0f;
}

// Струмінь широкий: навіть коли дуло дивиться в стіну, його край може діставати.
// Бот розуміє це із запізненням і скоро забуває, тому підловити його так іноді можна
void Bot::updateFlameNotice() {
    if (!m_skill.seesFlameEdges || !isAfraidOfFlame()) return;

    bool isInFlame = m_enemy->canFlameHit(m_me->getShape(), m_map->obstacles);
    if (!isInFlame) m_flameFrames = std::max(m_flameFrames - 1, 0);
    else if (++m_flameFrames == FLAME_REACTION) m_flameFrames = FLAME_REACTION + FLAME_MEMORY;
    m_flameFrames = std::min(m_flameFrames, FLAME_REACTION + FLAME_MEMORY);
}

// Наскільки вигідно опинитися в такому положенні
float Bot::ratePosition(const Body& body, const Move& move) const {
    if (auto destination = getDestination()) return rateGoal(body, move, *destination);
    if (m_skill.rushes && !m_isDashing) return rateSneaking(body, move);

    float rating = 0.0f;
    sf::Vector2f enemyPosition = m_enemyPosition;
    sf::Vector2f toEnemy = enemyPosition - body.position;
    float distance = toEnemy.length();
    sf::Vector2f forward = directionOf(body.rotation);

    bool usesFlame = m_me->usesJet();
    bool enemyUsesFlame = m_enemy->usesJet();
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

            // Рахуємо справжній шлях, а не натиснуту кнопку: біля стіни танк може їхати на місці
            float moved = (body.position - m_me->getPosition()).length();
            if (moved < STANDING_DISTANCE) rating -= 45.0f;
            else if (move.drive == m_strafeDirection) rating += 25.0f;
        }
    }
    else {
        // Ворог за стіною або далеко: їдемо до нього в об'їзд
        rating -= m_distanceMap.distanceFrom(body.position) * (m_skill.rushes ? DASH_PROGRESS : 0.3f);

        // Вперед і назад танк їде однаково, тому важлива лише вісь корпусу
        sf::Vector2f direction = m_distanceMap.directionFrom(body.position);
        rating += std::abs(forward.dot(direction)) * 40.0f;
        if (move.drive == 0) rating -= 20.0f;
    }

    // Не стоїмо на лінії вогню. Заряджений лазер убиває з одного влучання, тому він найстрашніший
    if (m_skill.avoidsAim && m_canSeeEnemy && !enemyUsesFlame && (m_enemy->isCharging() || m_enemy->isReadyToShoot())) {
        sf::Vector2f aimEnd = enemyPosition + directionOf(m_enemy->getTurretRotation()) * distance * 1.2f;
        const OrientedBox shape = shapeOf(body).expanded(BULLET_HALF_SIZE);

        if (segmentHitsBox(enemyPosition, aimEnd, shape) && isPathClear(enemyPosition, body.position)) {
            rating -= m_enemy->isCharging() ? 400.0f : 30.0f;
        }
    }

    // Від вогнемета тримаємося далі, ніж він дістає
    rating -= flameDanger(body.position);

    // Нітро без потреби не витрачаємо
    if (move.nitro) {
        bool isPushing = m_skill.rushes || isChasing();
        float reserve = isPushing ? 0.0f : NITRO_RESERVE;
        rating -= m_me->getNitro() > reserve ? (isPushing ? 3.0f : 8.0f) : 60.0f;
    }
    return rating;
}

// Скільки втрачає рух, у якому влучить ця куля. Якби від кожної кулі тікати за всяку ціну,
// то під чергою бот смикався б туди-сюди на місці. Тому, коли є куди їхати, слабкі кулі терпить
float Bot::hitPenalty(const Threat& threat) const {
    if (threat.damage > HEAVY_DAMAGE) return 1000.0f;       // лазер: таке не терплять
    if (m_skill.rushes) return threat.damage * DASH_CAUTION;
    if (getDestination()) return threat.damage * 4.0f;
    return threat.damage * 12.0f;
}

// Помічає, що його розстрілюють на видноті, і тоді не стоїть, а щось робить:
// вогнеметник кидається вперед, якщо вистачить нітро, решта тікає за найближчу стіну
void Bot::updatePressure() {
    float health = m_me->getHealth();
    m_pressure = std::max(m_pressure - PRESSURE_FADE, 0.0f) + std::max(m_lastHealth - health, 0.0f);
    m_lastHealth = health;
    if (m_retreatFrames > 0) m_retreatFrames--;

    if (m_skill.rushes) {
        if (m_me->getFuelPart() < 0.04f) m_isRefilling = true;
        else if (m_me->getFuelPart() > REFILL_PART) m_isRefilling = false;

        if (m_isRefilling) {
            m_isDashing = false;
            m_isRegrouping = false;
            m_waitFrames = 0;
            m_retreatFrames = 2;        // укриття стає метою, поки паливо не набереться
            return;
        }
    }

    if (m_pressure < PRESSURE_LIMIT || !isExposed(m_me->getPosition())) return;
    if (m_skill.rushes) {
        // Якщо нітро не вистачить, вперед не кидається: на відкритому його просто розстріляли б
        if (hasNitroForDash() || (!m_isRegrouping && !m_isDashing && !regroup())) {
            m_isDashing = true;
            m_isRegrouping = false;
        }
    }
    else if (m_skill.avoidsAim && m_retreatFrames == 0) {
        m_retreatFrames = RETREAT_TIME;
        m_isPeeking = false;
        m_pressure = 0.0f;
        m_frame = 0;            // шлях до укриття треба порахувати відразу
    }
}

// Їдемо до цілі найкоротшим шляхом, а доїхавши, стоїмо на місці. Стріляти це не заважає
float Bot::rateGoal(const Body& body, const Move& move, sf::Vector2f goal) const {
    float distance = (goal - body.position).length();
    if (distance < (m_goal ? GOAL_RADIUS : ARRIVE_RADIUS)) {
        return 100.0f - distance + (move.drive == 0 ? 30.0f : 0.0f);
    }

    // Поруч їдемо просто на центр: клітинки мапи завеликі, щоб показати точний напрямок
    bool isNear = distance < 140.0f && isPathClear(body.position, goal);
    float left = isNear ? distance : m_distanceMap.distanceFrom(body.position);
    sf::Vector2f direction = isNear ? (goal - body.position) / distance : m_distanceMap.directionFrom(body.position);

    // Важкий танк за секунду проїжджає мало, тому кожен піксель до цілі важить багато
    float rating = -left * 2.0f + std::abs(directionOf(body.rotation).dot(direction)) * 40.0f;
    if (m_goal) rating -= flameDanger(body.position);       // до плити їдемо в об'їзд вогню
    if (move.drive == 0) rating -= 20.0f;
    if (move.nitro) {
        bool isFleeing = m_retreatFrames > 0 && !m_isRegrouping;       // з-під обстрілу тікаємо на всьому нітро, що є
        rating -= isFleeing || m_me->getNitro() > NITRO_RESERVE ? 8.0f : 60.0f;
    }
    return rating;
}

void Bot::setGoal(std::optional<sf::Vector2f> goal) {
    if (goal != m_goal) m_frame = 0;        // нова ціль: мапу відстаней треба порахувати відразу
    m_goal = goal;
}

// Повторює правила руху з Tank::update, але не чіпає справжній танк
void Bot::simulateFrame(Body& body, const Move& move) const {
    sf::Angle rotation = body.rotation + sf::degrees(m_me->getBodyRotationSpeed() * static_cast<float>(move.turn));
    const OrientedBox enemyShape = getEnemyShape(m_enemyPosition);
    const OrientedBox turned = shapeOf({ body.position, rotation });
    bool startsHittingTank = touches(turned, enemyShape) && !touches(shapeOf(body), enemyShape);

    if (!hitsObstacle(turned) && !startsHittingTank) {
        body.rotation = rotation;
    }

    float speed = m_me->getSpeed() * (move.nitro ? Tank::NITRO_FACTOR : 1.0f);
    sf::Vector2f offset = directionOf(body.rotation) * speed * static_cast<float>(move.drive);

    // Осі окремо, як у Tank::updateMovement. Ворога вважаємо нерухомим
    for (sf::Vector2f part : { sf::Vector2f(offset.x, 0.0f), sf::Vector2f(0.0f, offset.y) }) {
        const OrientedBox shape = shapeOf({ body.position + part, body.rotation });
        bool movesToEnemy = part.dot(m_enemyPosition - body.position) > 0.0f;

        if (!hitsObstacle(shape) && !(movesToEnemy && touches(shape, enemyShape))) {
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

    if (!m_me->usesJet()) {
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

    if (m_me->usesJet()) {
        return !m_isRefilling && flameWillHit();
    }
    // Бот стежить за перегрівом: краще зачекає, ніж залишиться без зброї
    if (m_me->usesAuto() && m_isCoolingGun) return false;
    return m_me->isReadyToShoot() && !m_me->willOverheat() && bulletWillHit();
}

// Charge Shot стріляє, коли кнопку відпускають. Тримаємо її, доки залп не натягнеться і не влучить
bool Bot::shouldHoldCharge() {
    if (m_me->getShotCharge() < m_chargeGoal || !bulletWillHit()) return true;

    m_chargeGoal = 0.3f + 0.7f * static_cast<float>(std::rand() % 100) / 99.0f;     // щоразу інший натяг
    return false;
}

// Прораховує політ кулі кадр за кадром: влучить вона у ворога чи в стіну
bool Bot::bulletWillHit() const {
    sf::Vector2f bullet = m_me->getPosition();
    // Про свою похибку бот не знає, тому рахує так, ніби її немає
    sf::Angle rotation = m_me->getTurretRotation() - sf::degrees(m_aimError);
    sf::Vector2f velocity = directionOf(rotation) * m_me->getShotSpeed();
    OrientedBox enemyShape = getEnemyShape(getAimPosition()).expanded(BULLET_HALF_SIZE - 2.0f);

    for (int frame = 1; frame <= SHOT_LOOK_AHEAD; ++frame) {
        bullet += velocity;
        enemyShape.center += m_enemyVelocity;

        if (!m_field.contains(bullet)) return false;
        if (hitsObstacle(bulletShape(bullet))) return false;
        if (m_map->isInLiveFence(bullet) || m_map->isInLiveFence(bullet - velocity / 2.0f)) return false;
        if (enemyShape.contains(bullet)) return true;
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

// Справжня форма корпусу в цьому положенні (те саме, що Tank::getShape)
OrientedBox Bot::shapeOf(const Body& body) const {
    return { body.position, m_me->getBodySize(), body.rotation };
}

// Рівний прямокутник навколо повернутого корпусу (те саме, що Tank::getBounds, але для будь-якого положення)
sf::FloatRect Bot::bodyBox(sf::Vector2f position, sf::Angle rotation) const {
    sf::Vector2f size = m_me->getBodySize();
    float sine = std::abs(std::sin(rotation.asRadians()));
    float cosine = std::abs(std::cos(rotation.asRadians()));

    sf::Vector2f boxSize(size.x * cosine + size.y * sine, size.x * sine + size.y * cosine);
    return { position - boxSize / 2.0f, boxSize };
}

// Місце, яке займав би ворожий танк у цій точці
OrientedBox Bot::getEnemyShape(sf::Vector2f position) const {
    return { position, m_enemy->getBodySize(), m_enemy->getBodyRotation() };
}

bool Bot::hitsObstacle(const OrientedBox& shape) const {
    for (const auto& block : m_map->obstacles) {
        if (touches(shape, block.getGlobalBounds())) return true;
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
    if (isChasing()) return CHASE_DISTANCE;
    switch (m_me->getWeapon()) {
    case WeaponType::FLAMETHROWER: return m_skill.rushes ? 75.0f : 95.0f;
    case WeaponType::FREEZER: return 120.0f;       // не впритул: від замерзлого ворога зручно й відступити
    case WeaponType::LASER: return 380.0f;
    default: return 280.0f;
    }
}
