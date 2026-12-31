#include "level_map.h"
#include "config.h"
#include "fire_ground.h"
#include "steel.h"
#include "tank_picture.h"
#include "ui_sound.h"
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

    const float SLIDE_TIME = 0.9f;          // переїзд між розділами

    const float DESTROY_TIME = 2.4f;        // уся сцена знищення боса
    const float DESTROY_SHAKE = 0.9f;       // з неї спершу він лише труситься і розжарюється
    const float FLASH_TIME = 0.35f;         // спалах вибуху

    const sf::Vector2f ARROW_SIZE(120.0f, 72.0f);

    const sf::Color STEEL(255, 255, 255);   // картинки без відтінку
    const sf::Color DARK_STEEL(115, 118, 125);
    const sf::Color HOT(255, 130, 30);
    const sf::Color DONE(70, 230, 110);
    const sf::Color DANGER(255, 40, 20);

    const sf::Color ELECTRIC(110, 210, 255);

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
    m_backButton(resources.titleFont, "BACK", 16, sf::Vector2f(104.0f, 36.0f)),
    m_shownCoins(progress.getCoins()),
    // Одразу показуємо розділ, на якому гравець зупинився
    m_chapter(getChapterIndex(std::min(progress.getCompleted(), getLevels().size() - 1))),
    m_previousChapter(m_chapter),
    m_levelHovers(getLevels().size()),
    m_shakes(getLevels().size(), 0.0f)
{
}

void LevelMap::setField(const sf::FloatRect& field) {
    m_field = field;
    float right = field.position.x + field.size.x;

    m_backButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));

    float bottom = field.position.y + field.size.y;
    const sf::Vector2f garageSize(180.0f, 78.0f);
    m_garageButton = { { right - garageSize.x - 20.0f, bottom - garageSize.y - 18.0f }, garageSize };
    m_chapterPlate = { { field.position.x + 20.0f, m_garageButton.position.y }, garageSize };
}

// Стрілка до наступного розділу праворуч, до попереднього - ліворуч
sf::FloatRect LevelMap::arrowArea(bool isNext) const {
    float x = isNext ? m_field.position.x + m_field.size.x - ARROW_SIZE.x - 16.0f : m_field.position.x + 16.0f;
    return { { x, m_garageButton.position.y - ARROW_SIZE.y - 18.0f }, ARROW_SIZE };
}

bool LevelMap::isBroken(std::size_t index) const {
    if (!getLevels()[index].isBoss || index >= completed()) return false;

    // Щойно переможений ще цілий, поки не вибухнув
    bool isJustBeaten = index + 1 == completed();
    return !isJustBeaten || m_destroyTime <= DESTROY_TIME - DESTROY_SHAKE;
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
    // Поки щось їде чи вибухає, нічого не натискаємо
    if (m_slideTime > 0.0f || m_destroyTime > 0.0f) return std::nullopt;

    for (bool isNext : { false, true }) {
        if (hasChapter(isNext) && arrowArea(isNext).contains(mousePos)) {
            requestUiSound(UiSound::CLICK);
            slideTo(isNext ? m_chapter + 1 : m_chapter - 1);
            return std::nullopt;
        }
    }

    auto index = levelAt(mousePos);
    if (index && isLocked(*index)) {
        m_shakes[*index] = SHAKE_TIME;
        requestUiSound(UiSound::HOVER);
        return std::nullopt;
    }
    if (index) requestUiSound(UiSound::CLICK);
    return index;
}

bool LevelMap::isGarageClicked(sf::Vector2f mousePos) const {
    if (!m_garageButton.contains(mousePos)) return false;
    requestUiSound(UiSound::CLICK);
    return true;
}

void LevelMap::playUnlock() {
    m_unlockTime = UNLOCK_TIME;
    m_slideTime = 0.0f;

    // Спершу показуємо розділ, де щойно була перемога
    std::size_t beaten = completed() - 1;
    m_chapter = m_previousChapter = getChapterIndex(beaten);
    m_embers.clear();
    if (getLevels()[beaten].isBoss) m_destroyTime = DESTROY_TIME;
}

// --- АНІМАЦІЯ ---

void LevelMap::slideTo(std::size_t index) {
    m_previousChapter = m_chapter;
    m_chapter = index;
    m_slideTime = SLIDE_TIME;
}

// Рушаємо і гальмуємо плавно: на початку й у кінці швидкість нульова
float LevelMap::slidePart() const {
    float part = 1.0f - m_slideTime / SLIDE_TIME;
    return part * part * (3.0f - 2.0f * part);
}

void LevelMap::update() {
    m_time += FRAME_TIME;
    m_gearAngle += 14.0f * FRAME_TIME;

    for (float& shake : m_shakes) {
        shake = std::max(shake - FRAME_TIME, 0.0f);
    }

    updateEmbers();
    if (m_isWaiting) return;

    // Одне за одним: вибух боса, переїзд, падіння замка
    if (m_destroyTime > 0.0f) updateDestroy();
    else if (m_slideTime > 0.0f) updateSlide();
    else if (m_unlockTime > 0.0f) updateUnlock();

    // Монети добігають до справжнього числа: спершу швидко, потім по одній
    int missing = m_progress.getCoins() - m_shownCoins;
    if (missing > 0) m_shownCoins += std::max(missing / 15, 1);
    if (missing < 0) m_shownCoins = m_progress.getCoins();
}

void LevelMap::updateSlide() {
    float before = slidePart();
    m_slideTime = std::max(m_slideTime - FRAME_TIME, 0.0f);
    float moved = (slidePart() - before) * slideDirection();

    // Шестерні ніби й тягнуть мапу, а іскри їдуть разом з нею
    m_gearAngle += moved * 260.0f;
    for (auto& ember : m_embers) {
        ember.position.x -= moved * m_field.size.x;
    }
}

void LevelMap::updateDestroy() {
    float before = m_destroyTime;
    m_destroyTime = std::max(m_destroyTime - FRAME_TIME, 0.0f);
    std::size_t boss = completed() - 1;

    // Мить вибуху
    float breakTime = DESTROY_TIME - DESTROY_SHAKE;
    if (before > breakTime && m_destroyTime <= breakTime) {
        addEmbers(levelCenter(boss), 130, 2.6f);
    }

    // Відкрився новий розділ - їдемо туди
    if (m_destroyTime <= 0.0f && completed() < getLevels().size()) {
        slideTo(getChapterIndex(completed()));
    }
}

void LevelMap::updateUnlock() {
    float before = m_unlockTime;
    m_unlockTime = std::max(m_unlockTime - FRAME_TIME, 0.0f);

    // Мить, коли замок зривається
    float breakTime = UNLOCK_TIME - UNLOCK_SHAKE;
    if (before > breakTime && m_unlockTime <= breakTime && isShown(completed())) {
        addEmbers(levelCenter(completed()), 40);
    }
}

void LevelMap::updateEmbers() {
    // З розбитого боса зрідка ще іскрить
    if (m_slideTime <= 0.0f && isBroken(lastLevel()) && std::rand() % 90 == 0) {
        addEmbers(levelCenter(lastLevel()), 6);
    }

    if (m_slideTime > 0.0f) {
        // Дорогою нових іскор не додаємо
    }
    else if (chapter().theme == Theme::FIRE) {
        // Над лавою злітають іскри. Від'ємна швидкість - угору
        if (std::rand() % 5 == 0) {
            float x = randomFloat(m_field.position.x, m_field.position.x + m_field.size.x);
            sf::Vector2f position(x, m_field.position.y + m_field.size.y - LAVA_HEIGHT);
            m_embers.push_back({ position, { randomFloat(-40.0f, 40.0f), randomFloat(-420.0f, -200.0f) }, randomFloat(0.6f, 1.5f) });
        }
    }
    // Час від часу згори сиплються іскри, ніби там щось зварюють. У холодильнику замість них сніг (drawFrost)
    else if (chapter().theme != Theme::ICE && std::rand() % 100 == 0) {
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

void LevelMap::addEmbers(sf::Vector2f position, int count, float power) {
    for (int i = 0; i < count; ++i) {
        sf::Vector2f velocity(randomFloat(-130.0f, 130.0f), randomFloat(-150.0f, 60.0f));
        m_embers.push_back({ position, velocity * power, randomFloat(0.4f, 1.1f) });
    }
}

// --- МАЛЮВАННЯ ---

void LevelMap::updateHovers(sf::Vector2f mousePos) {
    bool isBusy = m_slideTime > 0.0f || m_destroyTime > 0.0f;
    auto hovered = isBusy ? std::nullopt : levelAt(mousePos);
    for (std::size_t i = 0; i < m_levelHovers.size(); ++i) {
        m_levelHovers[i].update(hovered == i && !isLocked(i));
    }
    for (bool isNext : { false, true }) {
        m_arrowHovers[isNext].update(!isBusy && hasChapter(isNext) && arrowArea(isNext).contains(mousePos));
    }
    m_garageHover.update(m_garageButton.contains(mousePos));
}

void LevelMap::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) {
    m_isWaiting = false;                // мапу видно, можна показувати новини
    bool isSliding = m_slideTime > 0.0f;
    auto hovered = isSliding ? std::nullopt : levelAt(mousePos);
    updateHovers(mousePos);

    if (isSliding) {
        // Старий розділ від'їжджає, новий заїжджає одразу за ним
        float width = m_field.size.x * slideDirection();
        float offset = -width * slidePart();
        drawChapter(window, m_previousChapter, offset);
        drawChapter(window, m_chapter, offset + width);
        drawSeam(window, m_field.getCenter().x + offset + width / 2.0f);
    }
    else {
        drawChapter(window, m_chapter, 0.0f);
        for (bool isNext : { false, true }) {
            if (hasChapter(isNext) && m_destroyTime <= 0.0f) drawArrow(window, isNext);
        }
    }

    // Унизу опис рівня під мишею, а якщо миша деінде - наступного рівня
    drawInfo(window, hovered.value_or(std::clamp(completed(), chapter().first, lastLevel())));

    drawChapterPlate(window);
    drawGarageButton(window, loadout);

    // Поки монети додаються, монета світиться
    float right = m_field.position.x + m_field.size.x;
    drawCoinPlate(window, m_resources, { right - 90.0f, m_field.position.y + 40.0f }, m_shownCoins,
        m_shownCoins != m_progress.getCoins());

    drawEmbers(window);
    m_backButton.update(mousePos);
    m_backButton.draw(window);
}

void LevelMap::drawChapter(sf::RenderWindow& window, std::size_t index, float offset) const {
    const Chapter& shown = getChapters()[index];
    std::size_t end = shown.first + shown.count;        // перший рівень уже наступного розділу

    // Зсуваємо не самі малюнки, а камеру: усі координати всередині лишаються звичайними
    const sf::View normalView = window.getView();
    sf::View view = normalView;
    view.move({ -offset, 0.0f });

    // Ножиці обрізають усе, що вилазить за край розділу на сусідній. Рахуються в частках вікна
    const sf::FloatRect port = view.getViewport();
    float left = std::max(offset / m_field.size.x, 0.0f);
    float right = std::min(1.0f + offset / m_field.size.x, 1.0f);
    if (right <= left) return;
    view.setScissor({ { port.position.x + left * port.size.x, port.position.y }, { (right - left) * port.size.x, port.size.y } });
    window.setView(view);

    drawBackground(window, shown.theme);

    // Спочатку всі ланцюги, потім жетони поверх них
    for (std::size_t i = shown.first + 1; i < end; ++i) {
        drawPath(window, i);
    }
    for (std::size_t i = shown.first; i < end; ++i) {
        drawLevel(window, i);
    }
    for (std::size_t i = shown.first; i < end; ++i) {
        drawBadge(window, i);
    }

    sf::Text title = createText(m_resources.titleFont, shown.title, 28, m_field.position + sf::Vector2f(150.0f, 22.0f), sf::Color(225, 230, 235));
    setTextOutline(title, 2.0f);
    window.draw(title);

    window.setView(normalView);
}

// Сталева балка на стику двох розділів. Видно її лише під час переїзду
void LevelMap::drawSeam(sf::RenderWindow& window, float x) const {
    const float width = 34.0f;
    float top = m_field.position.y;
    float height = m_field.size.y;

    sf::RectangleShape beam({ width, height + 8.0f });
    beam.setPosition({ x - width / 2.0f, top - 4.0f });
    beam.setFillColor(sf::Color(92, 96, 104));
    beam.setOutlineThickness(3.0f);
    beam.setOutlineColor(sf::Color(18, 19, 22));
    window.draw(beam);

    // Світла смуга ліворуч і темна праворуч, щоб балка здавалася опуклою
    sf::RectangleShape stripe({ 5.0f, height });
    stripe.setPosition({ x - width / 2.0f, top });
    stripe.setFillColor(sf::Color(165, 170, 178));
    window.draw(stripe);
    stripe.setPosition({ x + width / 2.0f - 5.0f, top });
    stripe.setFillColor(sf::Color(52, 55, 61));
    window.draw(stripe);

    for (float y = top + 25.0f; y < top + height; y += 50.0f) {
        sf::CircleShape rivet(5.0f);
        rivet.setOrigin({ 5.0f, 5.0f });
        rivet.setPosition({ x, y });
        rivet.setFillColor(sf::Color(190, 195, 203));
        rivet.setOutlineThickness(1.5f);
        rivet.setOutlineColor(sf::Color(30, 31, 35));
        window.draw(rivet);
    }
}

void LevelMap::drawBackground(sf::RenderWindow& window, Theme theme) const {
    // Одна картинка плит повторюється на весь екран (setRepeated у resources.cpp)
    sf::Sprite plates(m_resources.steelPlates, sf::IntRect({ 0, 0 }, sf::Vector2i(m_field.size) + sf::Vector2i(1, 1)));
    plates.setPosition(m_field.position);
    if (theme == Theme::FIRE) plates.setColor(sf::Color(205, 160, 145));          // відблиск вогню
    if (theme == Theme::ELECTRIC) plates.setColor(sf::Color(150, 185, 220));      // холодне світло ламп
    if (theme == Theme::ICE) plates.setColor(sf::Color(165, 205, 240));
    window.draw(plates);

    // Дві зчеплені шестерні в кутку. Крутяться в різні боки,
    // а друга повернута на пів зубця, щоб зубці заходили в проміжки
    float left = m_field.position.x;
    float bottom = m_field.position.y + m_field.size.y;
    const float halfTooth = 360.0f / 16.0f / 2.0f;
    const sf::Color shade = theme == Theme::FIRE ? sf::Color(98, 72, 64) : sf::Color(88, 91, 98);

    drawSprite(window, m_resources.gear, { left + 60.0f, bottom - 20.0f }, 0.8f, shade, sf::degrees(m_gearAngle));
    drawSprite(window, m_resources.gear, { left + 272.0f, bottom + 12.0f }, 0.8f, shade, sf::degrees(-m_gearAngle + halfTooth));
    drawSprite(window, m_resources.gear, { left + m_field.size.x - 70.0f, bottom - 60.0f }, 1.0f, shade, sf::degrees(m_gearAngle * 0.7f));

    if (theme == Theme::FIRE) {
        drawLava(window, m_resources, { { left - 10.0f, bottom - LAVA_HEIGHT }, { m_field.size.x + 20.0f, LAVA_HEIGHT + 10.0f } }, m_time);
        drawGlow(window, m_resources, { m_field.getCenter().x, bottom }, m_field.size.x * 0.6f, withAlpha(HOT, 0.35f + 0.08f * pulse(m_time, 1.5f)));
    }

    if (theme == Theme::ELECTRIC) drawCoils(window);
    if (theme == Theme::ICE) drawFrost(window);

    // Обірвані ланцюги зі стелі, що трохи гойдаються
    const float hooks[] = { 0.42f, 0.49f, 0.76f };
    const float lengths[] = { 70.0f, 40.0f, 95.0f };
    for (int i = 0; i < 3; ++i) {
        float swing = std::sin(m_time * 1.1f + static_cast<float>(i) * 1.7f) * 0.08f * lengths[i];
        sf::Vector2f hook(left + m_field.size.x * hooks[i], m_field.position.y - 6.0f);
        drawChain(window, m_resources, hook, hook + sf::Vector2f(swing, lengths[i]), 0.0f, DARK_STEEL);
    }
}

// Ряд котушок унизу мапи електростанції. По черзі між двома сусідніми проскакує розряд
void LevelMap::drawCoils(sf::RenderWindow& window) const {
    const int count = 7;
    float bottom = m_field.position.y + m_field.size.y;
    float step = m_field.size.x / static_cast<float>(count - 1);
    auto top = [&](int i) { return sf::Vector2f(m_field.position.x + step * static_cast<float>(i), bottom - 62.0f); };

    drawGlow(window, m_resources, { m_field.getCenter().x, bottom }, m_field.size.x * 0.55f, withAlpha(ELECTRIC, 0.28f + 0.07f * pulse(m_time, 1.5f)));

    for (int i = 0; i < count; ++i) {
        for (int ring = 0; ring < 6; ++ring) {
            float width = 40.0f - static_cast<float>(ring) * 3.0f;
            sf::RectangleShape turn({ width, 7.0f });
            turn.setOrigin({ width / 2.0f, 0.0f });
            turn.setPosition({ top(i).x, bottom - 9.0f - static_cast<float>(ring) * 9.0f });
            turn.setFillColor(sf::Color(150, 92, 52));
            turn.setOutlineThickness(1.5f);
            turn.setOutlineColor(sf::Color(16, 20, 26));
            window.draw(turn);
        }
        sf::CircleShape ball(11.0f);
        ball.setOrigin({ 11.0f, 11.0f });
        ball.setPosition(top(i));
        ball.setFillColor(sf::Color(150, 168, 186));
        ball.setOutlineThickness(2.0f);
        ball.setOutlineColor(sf::Color(16, 20, 26));
        window.draw(ball);
    }

    // Кожні пів секунди інша пара. Дві третини цього часу тихо
    int moment = static_cast<int>(m_time * 2.0f);
    if (std::fmod(m_time * 2.0f, 1.0f) < 0.35f) {
        int first = (moment * 5 + 2) % (count - 1);
        drawGlow(window, m_resources, (top(first) + top(first + 1)) / 2.0f, step * 0.7f, withAlpha(ELECTRIC, 0.5f));
        drawLightning(window, top(first), top(first + 1), ELECTRIC, 13.0f);
    }
}

// Холодильник: бурульки під стелею, замети внизу і сніг
void LevelMap::drawFrost(sf::RenderWindow& window) const {
    const float left = m_field.position.x;
    const float top = m_field.position.y;
    const float bottom = top + m_field.size.y;
    // Однакове для того самого i число від 0 до 1: розкидає деталі, але не міняє їх щокадру
    auto scatter = [](int i, float factor) {
        float value = std::sin(static_cast<float>(i) * factor) * 43758.5f;
        return value - std::floor(value);
    };

    drawGlow(window, m_resources, { m_field.getCenter().x, bottom }, m_field.size.x * 0.6f, withAlpha(ELECTRIC, 0.3f + 0.06f * pulse(m_time, 1.2f)));

    const int icicles = 46;
    for (int i = 0; i < icicles; ++i) {
        float x = left + m_field.size.x * (static_cast<float>(i) + scatter(i, 12.9f)) / static_cast<float>(icicles);
        float width = 7.0f + 9.0f * scatter(i, 4.1f);
        float length = 14.0f + 46.0f * scatter(i, 7.7f) * scatter(i, 3.3f);
        sf::ConvexShape icicle(3);
        icicle.setPoint(0, { x - width, top });
        icicle.setPoint(1, { x + width, top });
        icicle.setPoint(2, { x, top + length });
        icicle.setFillColor(sf::Color(190, 230, 252, 215));
        window.draw(icicle);

        icicle.setPoint(1, { x, top });         // темніший бік дає об'єм
        icicle.setFillColor(sf::Color(110, 170, 215, 130));
        window.draw(icicle);
    }

    // Замети: широкі пласкі еліпси, що наполовину сховані за нижнім краєм
    for (int i = 0; i < 9; ++i) {
        float radius = 90.0f + 60.0f * scatter(i, 5.7f);
        sf::CircleShape drift(radius, 60);
        drift.setOrigin({ radius, radius });
        drift.setScale({ 1.0f, 0.3f });
        drift.setPosition({ left + m_field.size.x * static_cast<float>(i) / 8.0f, bottom + 6.0f });
        drift.setFillColor(i % 2 == 0 ? sf::Color(205, 226, 243) : sf::Color(226, 240, 251));
        window.draw(drift);
    }

    for (int i = 0; i < 70; ++i) {
        float speed = 22.0f + 34.0f * scatter(i, 9.3f);
        float y = top + std::fmod(m_time * speed + scatter(i, 2.1f) * m_field.size.y, m_field.size.y);
        float x = left + m_field.size.x * scatter(i, 6.5f) + 14.0f * std::sin(m_time * 0.8f + static_cast<float>(i));
        float radius = 1.0f + 1.6f * scatter(i, 8.9f);
        sf::CircleShape flake(radius);
        flake.setPosition({ x, y });
        flake.setFillColor(sf::Color(240, 248, 255, 190));
        window.draw(flake);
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

void LevelMap::drawLevel(sf::RenderWindow& window, std::size_t index) const {
    const Level& level = getLevels()[index];
    sf::Vector2f center = levelCenter(index);
    float radius = levelRadius(index) * (1.0f + 0.12f * m_levelHovers[index].get());
    if (level.isBoss) {
        drawBoss(window, index, radius);
        return;
    }

    bool locked = isLocked(index);
    bool isNext = index == completed();     // саме його зараз треба пройти

    // Світіння під жетоном: наступний рівень пульсує
    if (isNext) {
        drawGlow(window, m_resources, center, radius * 2.3f, withAlpha(HOT, 0.55f + 0.45f * pulse(m_time, 3.5f)));
    }

    const sf::Texture& texture = m_resources.levelPlate;
    float scale = radius * 2.0f / static_cast<float>(texture.getSize().x);
    drawSprite(window, texture, center, scale, locked ? DARK_STEEL : STEEL);

    if (!locked) {
        sf::Color color = isNext ? sf::Color(255, 190, 110) : DONE;
        drawGlow(window, m_resources, center, radius * 0.8f, withAlpha(isNext ? HOT : DONE, 0.35f));

        sf::Text number = createText(m_resources.titleFont, std::to_string(getLevelNumber(index)), 30, center, color);
        centerOrigin(number);
        window.draw(number);
    }

    // Замок: на закритих рівнях і ще мить на щойно відкритому, поки він падає
    if (locked || (isNext && m_unlockTime > 0.0f)) {
        drawLock(window, index);
    }
}

// Живий бос світить очима, а переможений лежить розколотий і димить
void LevelMap::drawBoss(sf::RenderWindow& window, std::size_t index, float radius) const {
    // Картинки боса кожної теми: цілого і розбитого
    const sf::Texture* whole = &m_resources.bossPlate;
    const sf::Texture* broken = &m_resources.brokenBossPlate;
    sf::Color eyeColor = DANGER;
    switch (getChapters()[getChapterIndex(index)].theme) {
    case Theme::FIRE:
        whole = &m_resources.fireBossPlate;
        broken = &m_resources.brokenFireBossPlate;
        break;
    case Theme::ELECTRIC:
        whole = &m_resources.electricBossPlate;
        broken = &m_resources.brokenElectricBossPlate;
        eyeColor = ELECTRIC;
        break;
    default:
        break;
    }

    const bool locked = isLocked(index);
    const bool isNext = index == completed();
    sf::Vector2f center = levelCenter(index);

    // Скільки секунд уже триває знищення. Поза цією сценою - нуль
    bool isDying = index + 1 == completed() && m_destroyTime > 0.0f;
    float passed = isDying ? DESTROY_TIME - m_destroyTime : 0.0f;

    if (isBroken(index)) {
        const sf::Texture& texture = *broken;
        drawGlow(window, m_resources, center, radius * 0.7f, withAlpha(HOT, 0.2f + 0.2f * pulse(m_time, 2.3f)));    // жар у тріщині
        drawSprite(window, texture, center, radius * 2.0f / static_cast<float>(texture.getSize().x));

        // Клуби диму піднімаються по черзі, ростуть і тануть
        const int puffs = 4;
        for (int i = 0; i < puffs; ++i) {
            float life = std::fmod(m_time * 0.3f + static_cast<float>(i) / puffs, 1.0f);
            sf::Vector2f position = center + sf::Vector2f(std::sin(life * 5.0f + static_cast<float>(i)) * 9.0f, -12.0f - life * 75.0f);
            float size = radius * (0.35f + 0.55f * life);
            float alpha = 0.5f * std::min(life * 5.0f, 1.0f) * (1.0f - life);
            drawSprite(window, m_resources.glow, position, size * 2.0f / static_cast<float>(m_resources.glow.getSize().x),
                withAlpha(sf::Color(95, 95, 100), alpha));
        }

        float flash = isDying ? 1.0f - (passed - DESTROY_SHAKE) / FLASH_TIME : 0.0f;
        if (flash > 0.0f) {
            drawGlow(window, m_resources, center, radius * (5.0f - 2.0f * flash), withAlpha(sf::Color(255, 170, 70), flash));
            drawGlow(window, m_resources, center, radius * 2.0f, withAlpha(sf::Color::White, flash));
        }
        return;
    }

    float anger = 0.0f;                 // від 0 до 1: що ближче вибух, то сильніше труситься
    if (isDying) {
        anger = passed / DESTROY_SHAKE;
        center += sf::Vector2f(std::sin(passed * 90.0f), std::cos(passed * 73.0f)) * (5.0f * anger);
    }

    float glowAlpha = isNext ? 0.55f + 0.45f * pulse(m_time, 3.5f) : 0.25f + 0.2f * pulse(m_time, 2.0f);
    drawGlow(window, m_resources, center, radius * (isNext ? 2.3f : 1.9f + anger), withAlpha(eyeColor, glowAlpha + anger));

    const sf::Texture& texture = *whole;
    float scale = radius * 2.0f / static_cast<float>(texture.getSize().x);
    drawSprite(window, texture, center, scale, locked ? DARK_STEEL : STEEL);

    // Очі маски то розгоряються, то пригасають
    for (float side : { -1.0f, 1.0f }) {
        sf::Vector2f eye = center + sf::Vector2f(side * 20.0f, 1.0f) * scale;
        drawGlow(window, m_resources, eye, radius * (0.32f + 0.5f * anger), withAlpha(eyeColor, 0.3f + 0.7f * pulse(m_time, 2.0f) + anger));
    }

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

void LevelMap::drawChapterPlate(sf::RenderWindow& window) const {
    drawPanel(window, m_chapterPlate, ACCENT);

    sf::Vector2f center = m_chapterPlate.getCenter();
    sf::Text caption = createText(m_resources.font, "CHAPTER", 13, center - sf::Vector2f(0.0f, 17.0f), sf::Color(160, 165, 173));
    centerOrigin(caption);
    window.draw(caption);
    sf::Text number = createText(m_resources.titleFont, std::to_string(m_chapter + 1) + " / " + std::to_string(getChapters().size()),
        22, center + sf::Vector2f(0.0f, 10.0f));
    centerOrigin(number);
    window.draw(number);
}

// Сталевий вказівник до сусіднього розділу. Усередині біжать розпечені шеврони
void LevelMap::drawArrow(sf::RenderWindow& window, bool isNext) const {
    const Hover& hover = m_arrowHovers[isNext];
    const bool isHovered = hover.isHovered();
    const float side = isNext ? 1.0f : -1.0f;       // куди дивиться вістря
    sf::Vector2f center = arrowArea(isNext).getCenter();

    // Легенько кличе вперед. Під мишею сильніше
    center.x += side * (isHovered ? 6.0f : 3.0f) * pulse(m_time, isHovered ? 9.0f : 3.0f);
    drawGlow(window, m_resources, center, ARROW_SIZE.x * 0.85f, withAlpha(HOT, 0.2f + 0.55f * hover.get()));

    // Від'ємний масштаб по x віддзеркалює картинку
    sf::Vector2f textureSize(m_resources.mapArrow.getSize());
    float scale = ARROW_SIZE.x / textureSize.x * (1.0f + 0.1f * hover.get());
    sf::Sprite sprite(m_resources.mapArrow);
    sprite.setOrigin(textureSize / 2.0f);
    sprite.setPosition(center);
    sprite.setScale({ scale * side, scale });
    window.draw(sprite);

    const int count = 3;
    for (int i = 0; i < count; ++i) {
        // Хвиля світла йде від хвоста до вістря
        float light = pulse(m_time * (isHovered ? 2.0f : 1.0f) - static_cast<float>(i) * 0.22f, 5.0f);

        sf::ConvexShape half(4);        // половина шеврона, друга - її віддзеркалення
        half.setPoint(0, { -8.0f, -12.0f });
        half.setPoint(1, { -1.0f, -12.0f });
        half.setPoint(2, { 8.0f, 0.0f });
        half.setPoint(3, { 1.0f, 0.0f });
        half.setPosition(center + sf::Vector2f(side * (static_cast<float>(i) * 20.0f - 22.0f), 0.0f));
        half.setFillColor(withAlpha(sf::Color(255, 160, 50), 0.25f + 0.75f * light));
        for (float vertical : { 1.0f, -1.0f }) {
            half.setScale({ side, vertical });
            window.draw(half);
        }
    }
}

// Кнопка до гаража. На ній намальовано танк, з яким гравець піде в бій
void LevelMap::drawGarageButton(sf::RenderWindow& window, const Loadout& loadout) const {
    const float hover = m_garageHover.get();
    sf::Vector2f center = m_garageButton.getCenter();
    drawGlow(window, m_resources, center, 150.0f, withAlpha(HOT, 0.6f * hover));
    drawPanel(window, m_garageButton, mixColors(ACCENT, sf::Color::White, hover));

    // Під мишею танк більшає і повертає дуло, ніби озирається
    drawTankPicture(window, m_resources, loadout, center - sf::Vector2f(52.0f, 0.0f), 0.85f + 0.12f * hover,
        sf::degrees(40.0f * hover));

    sf::Text label = createText(m_resources.titleFont, "GARAGE", 19, center + sf::Vector2f(28.0f, 0.0f),
        mixColors(LIGHT_TEXT, ACCENT, hover));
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

    sf::Text text = createText(m_resources.titleFont, isPerfect ? "PERFECT" : "+" + std::to_string(bonus), 12, center,
        isPerfect ? DONE : sf::Color(255, 215, 110));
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

    drawPanel(window, { position, size }, level.isBoss ? sf::Color(225, 60, 40) : ACCENT);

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
        rewardLabel = isBroken(index) ? "Destroyed!" : "Reward: a chest with a weapon";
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

    sf::Text titleText = createText(m_resources.titleFont, title, 19, { centerX, position.y + 8.0f });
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
