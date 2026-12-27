#include "level_map.h"
#include "config.h"
#include "fire_ground.h"
#include "steel.h"
#include "tank_picture.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace {
    const float LEVEL_RADIUS = 42.0f;
    const float BOSS_RADIUS = 64.0f;

    const float SHAKE_TIME = 0.4f;          // скільки трясеться замок після кліку, у секундах
    const float UNLOCK_TIME = 1.3f;         // скільки триває падіння замка
    const float UNLOCK_SHAKE = 0.5f;        // з них перші пів секунди замок лише трясеться

    const sf::Color STEEL(255, 255, 255);   // картинки без відтінку
    const sf::Color DARK_STEEL(115, 118, 125);
    const sf::Color HOT(255, 130, 30);
    const sf::Color DONE(70, 230, 110);
    const sf::Color DANGER(255, 40, 20);

    const float LAVA_HEIGHT = 58.0f;        // річка металу внизу мапи ливарні

    // Число, що плавно ходить від 0 до 1 і назад. speed - скільки радіан за секунду
    float pulse(float time, float speed) {
        return 0.5f + 0.5f * std::sin(time * speed);
    }

    float randomFloat(float low, float high) {
        return low + (high - low) * static_cast<float>(std::rand() % 1000) / 999.0f;
    }
}

LevelMap::LevelMap(const Resources& resources, const Progress& progress)
    : m_resources(resources),
    m_progress(progress),
    m_title(createText(resources.font, "", 28, { 0.0f, 0.0f }, sf::Color(225, 230, 235))),
    m_backButton(createCenteredButton(resources.font, "BACK", 16, { 100.0f, 34.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_shownCoins(progress.getCoins()),
    m_chapter(0),
    m_shakes(getLevels().size(), 0.0f)
{
    m_title.setStyle(sf::Text::Bold);
    m_title.setOutlineThickness(2.0f);
    m_title.setOutlineColor(sf::Color::Black);

    // Одразу показуємо розділ, на якому гравець зупинився
    setChapter(getChapterIndex(std::min(completed(), getLevels().size() - 1)));
}

void LevelMap::setChapter(std::size_t index) {
    m_chapter = index;
    m_title.setString(chapter().title);
    m_embers.clear();
}

void LevelMap::setField(const sf::FloatRect& field) {
    m_field = field;
    float right = field.position.x + field.size.x;

    m_backButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));
    m_title.setPosition(field.position + sf::Vector2f(150.0f, 22.0f));

    float bottom = field.position.y + field.size.y;
    const sf::Vector2f garageSize(180.0f, 78.0f);
    m_garageButton = { { right - garageSize.x - 20.0f, bottom - garageSize.y - 18.0f }, garageSize };
    m_chapterPlate = { { field.position.x + 20.0f, m_garageButton.position.y }, garageSize };
}

// Де стоїть стрілка на табличці розділу: праворуч - наступний, ліворуч - попередній
sf::FloatRect LevelMap::chapterArrow(bool isNext) const {
    const sf::Vector2f size(40.0f, m_chapterPlate.size.y);
    float x = isNext ? m_chapterPlate.position.x + m_chapterPlate.size.x - size.x : m_chapterPlate.position.x;
    return { { x, m_chapterPlate.position.y }, size };
}

float LevelMap::levelRadius(std::size_t index) const {
    return getLevels()[index].isBoss ? BOSS_RADIUS : LEVEL_RADIUS;
}

// Переводить частки (0..1) у координати на полі. Рівні займають усю його ширину
sf::Vector2f LevelMap::levelCenter(std::size_t index) const {
    sf::Vector2f start = m_field.position + sf::Vector2f(78.0f, 135.0f);
    sf::Vector2f end = m_field.position + m_field.size - sf::Vector2f(104.0f, 160.0f);
    return start + (end - start).componentWiseMul(getLevels()[index].place);
}

std::optional<std::size_t> LevelMap::levelAt(sf::Vector2f point) const {
    for (std::size_t i = chapter().first; i <= lastLevel(); ++i) {
        if ((point - levelCenter(i)).length() <= levelRadius(i)) return i;
    }
    return std::nullopt;                // тут немає рівня
}

std::optional<std::size_t> LevelMap::handleClick(sf::Vector2f mousePos) {
    if (m_chapter > 0 && chapterArrow(false).contains(mousePos)) {
        setChapter(m_chapter - 1);
        return std::nullopt;
    }
    if (m_chapter + 1 < getChapters().size() && chapterArrow(true).contains(mousePos)) {
        setChapter(m_chapter + 1);
        return std::nullopt;
    }

    auto index = levelAt(mousePos);
    if (index && isLocked(*index)) {
        m_shakes[*index] = SHAKE_TIME;
        return std::nullopt;
    }
    return index;
}

void LevelMap::playUnlock() {
    m_unlockTime = UNLOCK_TIME;
    if (completed() < getLevels().size()) setChapter(getChapterIndex(completed()));
}

// --- АНІМАЦІЯ ---

void LevelMap::update() {
    m_time += FRAME_TIME;

    for (float& shake : m_shakes) {
        shake = std::max(shake - FRAME_TIME, 0.0f);
    }

    if (m_unlockTime > 0.0f) {
        float before = m_unlockTime;
        m_unlockTime = std::max(m_unlockTime - FRAME_TIME, 0.0f);

        // Мить, коли замок зривається
        float breakTime = UNLOCK_TIME - UNLOCK_SHAKE;
        if (before > breakTime && m_unlockTime <= breakTime && isShown(completed())) {
            addEmbers(levelCenter(completed()), 40);
        }
    }

    // Монети добігають до справжнього числа: спершу швидко, потім по одній
    int missing = m_progress.getCoins() - m_shownCoins;
    if (missing > 0) m_shownCoins += std::max(missing / 15, 1);
    if (missing < 0) m_shownCoins = m_progress.getCoins();

    updateEmbers();
}

void LevelMap::updateEmbers() {
    if (chapter().isFire) {
        // Над лавою злітають іскри. Від'ємна швидкість - угору
        if (std::rand() % 5 == 0) {
            float x = randomFloat(m_field.position.x, m_field.position.x + m_field.size.x);
            sf::Vector2f position(x, m_field.position.y + m_field.size.y - LAVA_HEIGHT);
            m_embers.push_back({ position, { randomFloat(-40.0f, 40.0f), randomFloat(-420.0f, -200.0f) }, randomFloat(0.6f, 1.5f) });
        }
    }
    // Час від часу згори сиплються іскри, ніби там щось зварюють
    else if (std::rand() % 100 == 0) {
        float x = randomFloat(m_field.position.x + 40.0f, m_field.position.x + m_field.size.x - 40.0f);
        addEmbers({ x, m_field.position.y + 4.0f }, 14);
    }

    for (auto& ember : m_embers) {
        ember.velocity.y += 400.0f * FRAME_TIME;        // тяжіння
        ember.position += ember.velocity * FRAME_TIME;
        ember.lifetime -= FRAME_TIME;
    }
    std::erase_if(m_embers, [](const Ember& ember) { return ember.lifetime <= 0.0f; });
}

void LevelMap::addEmbers(sf::Vector2f position, int count) {
    for (int i = 0; i < count; ++i) {
        sf::Vector2f velocity(randomFloat(-130.0f, 130.0f), randomFloat(-150.0f, 60.0f));
        m_embers.push_back({ position, velocity, randomFloat(0.4f, 1.1f) });
    }
}

// --- МАЛЮВАННЯ ---

void LevelMap::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) {
    drawBackground(window);

    // Спочатку всі ланцюги, потім жетони поверх них
    for (std::size_t i = chapter().first + 1; i <= lastLevel(); ++i) {
        drawPath(window, i);
    }

    auto hovered = levelAt(mousePos);
    for (std::size_t i = chapter().first; i <= lastLevel(); ++i) {
        drawLevel(window, i, hovered == i);
    }

    for (std::size_t i = chapter().first; i <= lastLevel(); ++i) {
        drawBadge(window, i);
    }

    // Унизу опис рівня під мишею, а якщо миша деінде - наступного рівня
    drawInfo(window, hovered.value_or(std::clamp(completed(), chapter().first, lastLevel())));

    drawChapterPlate(window, mousePos);
    drawGarageButton(window, mousePos, loadout);

    // Поки монети додаються, монета світиться
    float right = m_field.position.x + m_field.size.x;
    drawCoinPlate(window, m_resources, { right - 90.0f, m_field.position.y + 40.0f }, m_shownCoins,
        m_shownCoins != m_progress.getCoins());

    drawEmbers(window);
    window.draw(m_title);
    m_backButton.updateHover(mousePos, sf::Color(70, 74, 80), sf::Color(110, 115, 122));
    m_backButton.draw(window);
}

void LevelMap::drawBackground(sf::RenderWindow& window) const {
    // Одна картинка плит повторюється на весь екран (setRepeated у resources.cpp)
    sf::Sprite plates(m_resources.steelPlates, sf::IntRect({ 0, 0 }, sf::Vector2i(m_field.size) + sf::Vector2i(1, 1)));
    plates.setPosition(m_field.position);
    if (chapter().isFire) plates.setColor(sf::Color(205, 160, 145));    // відблиск вогню
    window.draw(plates);

    // Дві зчеплені шестерні в кутку. Крутяться в різні боки,
    // а друга повернута на пів зубця, щоб зубці заходили в проміжки
    float left = m_field.position.x;
    float bottom = m_field.position.y + m_field.size.y;
    const float halfTooth = 360.0f / 16.0f / 2.0f;
    float angle = m_time * 14.0f;
    const sf::Color shade = chapter().isFire ? sf::Color(98, 72, 64) : sf::Color(88, 91, 98);

    drawSprite(window, m_resources.gear, { left + 60.0f, bottom - 20.0f }, 0.8f, shade, sf::degrees(angle));
    drawSprite(window, m_resources.gear, { left + 272.0f, bottom + 12.0f }, 0.8f, shade, sf::degrees(-angle + halfTooth));
    drawSprite(window, m_resources.gear, { left + m_field.size.x - 70.0f, bottom - 60.0f }, 1.0f, shade, sf::degrees(angle * 0.7f));

    if (chapter().isFire) {
        drawLava(window, m_resources, { { left - 10.0f, bottom - LAVA_HEIGHT }, { m_field.size.x + 20.0f, LAVA_HEIGHT + 10.0f } }, m_time);
        drawGlow(window, m_resources, { m_field.getCenter().x, bottom }, m_field.size.x * 0.6f, withAlpha(HOT, 0.35f + 0.08f * pulse(m_time, 1.5f)));
    }

    // Обірвані ланцюги зі стелі, що трохи гойдаються
    const float hooks[] = { 0.42f, 0.49f, 0.76f };
    const float lengths[] = { 70.0f, 40.0f, 95.0f };
    for (int i = 0; i < 3; ++i) {
        float swing = std::sin(m_time * 1.1f + static_cast<float>(i) * 1.7f) * 0.08f * lengths[i];
        sf::Vector2f hook(left + m_field.size.x * hooks[i], m_field.position.y - 6.0f);
        drawChain(window, m_resources, hook, hook + sf::Vector2f(swing, lengths[i]), 0.0f, DARK_STEEL);
    }
}

// Ланцюг від попереднього рівня до рівня index
void LevelMap::drawPath(sf::RenderWindow& window, std::size_t index) const {
    sf::Vector2f start = levelCenter(index - 1);
    sf::Vector2f end = levelCenter(index);
    float sag = 22.0f + 5.0f * std::sin(m_time * 1.3f + static_cast<float>(index));

    bool isOpen = !isLocked(index);
    drawChain(window, m_resources, start, end, sag, isOpen ? STEEL : DARK_STEEL);
    if (!isOpen) return;

    // По відкритому ланцюгу біжать розпечені вогники
    for (int i = 0; i < 2; ++i) {
        float part = std::fmod(m_time * 0.35f + static_cast<float>(i) * 0.5f, 1.0f);
        sf::Vector2f point = start + (end - start) * part;
        point.y += sag * 4.0f * part * (1.0f - part);
        drawGlow(window, m_resources, point, 22.0f, withAlpha(HOT, 0.9f));
    }
}

void LevelMap::drawLevel(sf::RenderWindow& window, std::size_t index, bool isHovered) const {
    const Level& level = getLevels()[index];
    sf::Vector2f center = levelCenter(index);
    float radius = levelRadius(index);
    bool locked = isLocked(index);
    bool isNext = index == completed();

    if (isHovered && !locked) radius *= 1.08f;

    // Світіння під жетоном: наступний рівень пульсує, бос загрозливо червоний
    if (isNext) {
        float strength = 0.55f + 0.45f * pulse(m_time, 3.5f);
        drawGlow(window, m_resources, center, radius * 2.3f, withAlpha(level.isBoss ? DANGER : HOT, strength));
    }
    else if (level.isBoss) {
        drawGlow(window, m_resources, center, radius * 1.9f, withAlpha(DANGER, 0.25f + 0.2f * pulse(m_time, 2.0f)));
    }

    const sf::Texture& texture = !level.isBoss ? m_resources.levelPlate
        : chapter().isFire ? m_resources.fireBossPlate : m_resources.bossPlate;
    float scale = radius * 2.0f / static_cast<float>(texture.getSize().x);
    drawSprite(window, texture, center, scale, locked ? DARK_STEEL : STEEL);

    if (level.isBoss) {
        // Очі маски то розгоряються, то пригасають
        for (float side : { -1.0f, 1.0f }) {
            sf::Vector2f eye = center + sf::Vector2f(side * 20.0f, 1.0f) * scale;
            drawGlow(window, m_resources, eye, radius * 0.32f, withAlpha(DANGER, 0.3f + 0.7f * pulse(m_time, 2.0f)));
        }
    }
    else if (!locked) {
        sf::Color color = isNext ? sf::Color(255, 190, 110) : DONE;
        drawGlow(window, m_resources, center, radius * 0.8f, withAlpha(isNext ? HOT : DONE, 0.35f));

        sf::Text number = createText(m_resources.font, std::to_string(getLevelNumber(index)), 30, center, color);
        number.setStyle(sf::Text::Bold);
        centerOrigin(number);
        window.draw(number);
    }

    // Замок: на закритих рівнях і ще мить на щойно відкритому, поки він падає
    if (locked || (isNext && m_unlockTime > 0.0f)) {
        drawLock(window, index);
    }
}

void LevelMap::drawLock(sf::RenderWindow& window, std::size_t index) const {
    const bool isBoss = getLevels()[index].isBoss;
    sf::Vector2f position = levelCenter(index) + sf::Vector2f(0.0f, isBoss ? BOSS_RADIUS * 0.75f : 0.0f);
    sf::Angle rotation = sf::Angle::Zero;
    sf::Color color = STEEL;

    if (m_shakes[index] > 0.0f) {
        rotation = sf::degrees(14.0f * std::sin(m_shakes[index] * 45.0f));
    }

    if (index == completed()) {
        float passed = UNLOCK_TIME - m_unlockTime;
        if (passed < UNLOCK_SHAKE) {
            rotation = sf::degrees(10.0f * std::sin(passed * 60.0f));
        }
        else {
            // Зірвався: падає дедалі швидше, крутиться і зникає
            float fall = passed - UNLOCK_SHAKE;
            position += { fall * 40.0f, fall * fall * 420.0f - fall * 60.0f };
            rotation = sf::degrees(fall * 220.0f);
            color = withAlpha(STEEL, m_unlockTime / (UNLOCK_TIME - UNLOCK_SHAKE));
        }
    }

    drawSprite(window, m_resources.lock, position, 0.48f, color, rotation);
}

// Номер розділу, а по боках стрілки, якщо є куди гортати
void LevelMap::drawChapterPlate(sf::RenderWindow& window, sf::Vector2f mousePos) const {
    sf::RectangleShape plate(m_chapterPlate.size);
    plate.setPosition(m_chapterPlate.position);
    plate.setFillColor(sf::Color(42, 44, 49));
    plate.setOutlineThickness(3.0f);
    plate.setOutlineColor(sf::Color(125, 130, 138));
    window.draw(plate);

    sf::Vector2f center = m_chapterPlate.getCenter();
    sf::Text caption = createText(m_resources.font, "CHAPTER", 13, center - sf::Vector2f(0.0f, 17.0f), sf::Color(160, 165, 173));
    centerOrigin(caption);
    window.draw(caption);
    sf::Text number = createText(m_resources.font, std::to_string(m_chapter + 1) + " / " + std::to_string(getChapters().size()),
        22, center + sf::Vector2f(0.0f, 10.0f));
    number.setStyle(sf::Text::Bold);
    centerOrigin(number);
    window.draw(number);

    for (bool isNext : { false, true }) {
        bool canGo = isNext ? m_chapter + 1 < getChapters().size() : m_chapter > 0;
        if (!canGo) continue;

        // Трикутник вістрям уперед
        sf::FloatRect arrow = chapterArrow(isNext);
        float side = isNext ? 1.0f : -1.0f;
        sf::ConvexShape triangle(3);
        triangle.setPoint(0, { side * 9.0f, 0.0f });
        triangle.setPoint(1, { side * -7.0f, -12.0f });
        triangle.setPoint(2, { side * -7.0f, 12.0f });
        triangle.setPosition(arrow.getCenter());
        triangle.setFillColor(arrow.contains(mousePos) ? HOT : sf::Color(200, 205, 212));
        window.draw(triangle);
    }
}

// Кнопка до гаража. На ній намальовано танк, з яким гравець піде в бій
void LevelMap::drawGarageButton(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) const {
    bool isHovered = isGarageClicked(mousePos);
    sf::Vector2f center = m_garageButton.getCenter();
    if (isHovered) {
        drawGlow(window, m_resources, center, 150.0f, withAlpha(HOT, 0.6f));
    }

    sf::RectangleShape plate(m_garageButton.size);
    plate.setPosition(m_garageButton.position);
    plate.setFillColor(isHovered ? sf::Color(62, 64, 70) : sf::Color(42, 44, 49));
    plate.setOutlineThickness(3.0f);
    plate.setOutlineColor(isHovered ? HOT : sf::Color(125, 130, 138));
    window.draw(plate);

    drawTankPicture(window, m_resources, loadout, center - sf::Vector2f(52.0f, 0.0f), 0.85f);

    sf::Text label = createText(m_resources.font, "GARAGE", 19, center + sf::Vector2f(28.0f, 0.0f));
    label.setStyle(sf::Text::Bold);
    centerOrigin(label);
    window.draw(label);
}

// Позначка під пройденим рівнем: ще можна заробити за гру без поразок чи вже все зібрано.
// У боса її немає: за нього дають скриню
void LevelMap::drawBadge(sf::RenderWindow& window, std::size_t index) const {
    if (index >= completed() || getLevels()[index].isBoss) return;

    sf::Vector2f center = levelCenter(index) + sf::Vector2f(0.0f, LEVEL_RADIUS + 14.0f);
    int bonus = m_progress.getReward(index, true);
    bool isPerfect = m_progress.isPerfect(index);

    sf::Vector2f size(isPerfect ? 66.0f : 58.0f, 20.0f);
    sf::RectangleShape plate(size);
    plate.setOrigin(size / 2.0f);
    plate.setPosition(center);
    plate.setFillColor(sf::Color(30, 32, 36, 235));
    plate.setOutlineThickness(1.5f);
    plate.setOutlineColor(isPerfect ? sf::Color(70, 200, 110) : sf::Color(200, 150, 60));
    window.draw(plate);

    sf::Text text = createText(m_resources.font, isPerfect ? "PERFECT" : "+" + std::to_string(bonus), 12, center,
        isPerfect ? DONE : sf::Color(255, 215, 110));
    text.setStyle(sf::Text::Bold);
    centerOrigin(text);
    if (!isPerfect) {
        text.move({ 9.0f, 0.0f });
        drawSprite(window, m_resources.coin, center - sf::Vector2f(16.0f, 0.0f), 0.25f);
    }
    window.draw(text);
}

// Сталева табличка внизу: номер, назва карти, суперник і нагорода
void LevelMap::drawInfo(sf::RenderWindow& window, std::size_t index) const {
    const Level& level = getLevels()[index];
    const sf::Vector2f size(330.0f, 78.0f);

    float centerX = m_field.getCenter().x;
    sf::Vector2f position(centerX - size.x / 2.0f, m_field.position.y + m_field.size.y - size.y - 18.0f);

    sf::RectangleShape plate(size);
    plate.setPosition(position);
    plate.setFillColor(sf::Color(38, 40, 44, 235));
    plate.setOutlineThickness(3.0f);
    plate.setOutlineColor(level.isBoss ? sf::Color(170, 45, 30) : sf::Color(125, 130, 138));
    window.draw(plate);

    std::string title = (level.isBoss ? "BOSS: " : "LEVEL " + std::to_string(getLevelNumber(index)) + ": ") + getMapName(level.map);
    std::string details;
    if (isLocked(index)) {
        details = index == chapter().first ? "Locked. Beat the previous boss first"
            : "Locked. Beat level " + std::to_string(getLevelNumber(index) - 1) + " first";
    }
    else {
        details = "Enemy: " + getFullWeaponName(level.botLoadout.weapon, level.botLoadout.version) + ", " + getHullStats(level.botLoadout.hull).name + " hull";
    }

    int reward = m_progress.getReward(index, false);
    int perfectReward = m_progress.getReward(index, true);
    std::string rewardLabel;
    if (level.isBoss) {
        rewardLabel = index < completed() ? "Done" : "Reward: a chest with a weapon";
    }
    else if (index >= completed()) {
        rewardLabel = "Win: " + std::to_string(reward) + " coins, without a lost round: " + std::to_string(perfectReward);
    }
    else if (perfectReward > 0) {
        rewardLabel = "Win again without a lost round: +" + std::to_string(perfectReward) + " coins";
    }
    else {
        rewardLabel = "Perfect! All coins collected";
    }

    sf::Text titleText = createText(m_resources.font, title, 19, { centerX, position.y + 8.0f });
    titleText.setStyle(sf::Text::Bold);
    centerOriginX(titleText);
    window.draw(titleText);

    sf::Text detailsText = createText(m_resources.font, details, 14, { centerX, position.y + 34.0f }, sf::Color(185, 190, 198));
    centerOriginX(detailsText);
    window.draw(detailsText);

    sf::Text rewardText = createText(m_resources.font, rewardLabel, 13, { centerX, position.y + 54.0f }, sf::Color(255, 215, 110));
    centerOriginX(rewardText);
    window.draw(rewardText);
}

void LevelMap::drawEmbers(sf::RenderWindow& window) const {
    for (const auto& ember : m_embers) {
        // Рисочка вздовж руху: чим швидше летить іскра, тим вона довша
        sf::RectangleShape line({ ember.velocity.length() * 0.03f + 2.0f, 2.0f });
        line.setPosition(ember.position);
        line.setRotation(sf::radians(std::atan2(ember.velocity.y, ember.velocity.x)));
        line.setFillColor(withAlpha(sf::Color(255, 200, 90), ember.lifetime * 2.0f));
        window.draw(line, sf::BlendAdd);
    }
}
