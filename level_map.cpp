#include "level_map.h"
#include "config.h"
#include "progress.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace {
    const float LEVEL_RADIUS = 36.0f;
    const float BOSS_RADIUS = 54.0f;

    const float LINK_STEP = 15.0f;          // відстань між ланками ланцюга
    const float LINK_SCALE = 0.5f;
    const float SHAKE_TIME = 0.4f;          // скільки трясеться замок після кліку, у секундах
    const float UNLOCK_TIME = 1.3f;         // скільки триває падіння замка
    const float UNLOCK_SHAKE = 0.5f;        // з них перші пів секунди замок лише трясеться

    const sf::Color STEEL(255, 255, 255);   // картинки без відтінку
    const sf::Color DARK_STEEL(115, 118, 125);
    const sf::Color HOT(255, 130, 30);
    const sf::Color DONE(70, 230, 110);
    const sf::Color DANGER(255, 40, 20);

    // Число, що плавно ходить від 0 до 1 і назад. speed - скільки радіан за секунду
    float pulse(float time, float speed) {
        return 0.5f + 0.5f * std::sin(time * speed);
    }

    sf::Color withAlpha(sf::Color color, float alpha) {
        color.a = static_cast<std::uint8_t>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f);
        return color;
    }

    float randomFloat(float low, float high) {
        return low + (high - low) * static_cast<float>(std::rand() % 1000) / 999.0f;
    }
}

LevelMap::LevelMap(const Resources& resources)
    : m_resources(resources),
    m_title(createText(resources.font, "STEEL YARD", 28, { 0.0f, 0.0f }, sf::Color(225, 230, 235))),
    m_backButton(createCenteredButton(resources.font, "BACK", 16, { 100.0f, 34.0f }, { 0.0f, 0.0f }, 2.0f)),
    m_panel(resources, "YOUR TANK", sf::Color(255, 150, 50)),
    m_completed(std::min(loadProgress(), getLevels().size())),
    m_shakes(getLevels().size(), 0.0f)
{
    m_title.setStyle(sf::Text::Bold);
    m_title.setOutlineThickness(2.0f);
    m_title.setOutlineColor(sf::Color::Black);
}

void LevelMap::setField(const sf::FloatRect& field) {
    m_field = field;
    float right = field.position.x + field.size.x;

    m_backButton.setCenter(field.position + sf::Vector2f(80.0f, 40.0f));
    m_title.setPosition(field.position + sf::Vector2f(150.0f, 22.0f));

    // Панель висить на ланцюгах, тому лишаємо над нею місце
    m_panelPosition = { right - LoadoutPanel::WIDTH - 24.0f, field.position.y + 80.0f };
    m_panel.setPosition(m_panelPosition);
}

float LevelMap::levelRadius(std::size_t index) const {
    return getLevels()[index].isBoss ? BOSS_RADIUS : LEVEL_RADIUS;
}

// Переводить частки (0..1) у координати вільного місця ліворуч від панелі
sf::Vector2f LevelMap::levelCenter(std::size_t index) const {
    sf::Vector2f start = m_field.position + sf::Vector2f(64.0f, 135.0f);
    sf::Vector2f end(m_panelPosition.x - 78.0f, m_field.position.y + m_field.size.y - 150.0f);
    return start + (end - start).componentWiseMul(getLevels()[index].place);
}

std::optional<std::size_t> LevelMap::levelAt(sf::Vector2f point) const {
    for (std::size_t i = 0; i < getLevels().size(); ++i) {
        if ((point - levelCenter(i)).length() <= levelRadius(i)) return i;
    }
    return std::nullopt;                // тут немає рівня
}

std::optional<std::size_t> LevelMap::handleClick(sf::Vector2f mousePos, Loadout& loadout) {
    m_panel.handleClick(mousePos, loadout);

    auto index = levelAt(mousePos);
    if (index && isLocked(*index)) {
        m_shakes[*index] = SHAKE_TIME;
        return std::nullopt;
    }
    return index;
}

void LevelMap::completeLevel(std::size_t index) {
    if (index != m_completed) return;   // цей рівень уже проходили раніше

    m_completed++;
    saveProgress(m_completed);
    m_unlockTime = UNLOCK_TIME;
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
        if (before > breakTime && m_unlockTime <= breakTime && m_completed < getLevels().size()) {
            addEmbers(levelCenter(m_completed), 40);
        }
    }

    updateEmbers();
}

void LevelMap::updateEmbers() {
    // Час від часу згори сиплються іскри, ніби там щось зварюють
    if (std::rand() % 100 == 0) {
        float x = randomFloat(m_field.position.x + 40.0f, m_panelPosition.x - 20.0f);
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
    for (std::size_t i = 1; i < getLevels().size(); ++i) {
        drawPath(window, i);
    }

    auto hovered = levelAt(mousePos);
    for (std::size_t i = 0; i < getLevels().size(); ++i) {
        drawLevel(window, i, hovered == i);
    }

    // Унизу опис рівня під мишею, а якщо миша деінде - наступного рівня
    drawInfo(window, hovered.value_or(std::min(m_completed, getLevels().size() - 1)));

    // Панель вибору танка на двох ланцюгах
    float top = m_field.position.y - 10.0f;
    for (float x : { 40.0f, LoadoutPanel::WIDTH - 40.0f }) {
        sf::Vector2f hook = m_panelPosition + sf::Vector2f(x, 0.0f);
        drawChain(window, { hook.x, top }, hook, 0.0f, STEEL);
    }
    m_panel.draw(window, loadout);

    drawEmbers(window);
    window.draw(m_title);
    m_backButton.updateHover(mousePos, sf::Color(70, 74, 80), sf::Color(110, 115, 122));
    m_backButton.draw(window);
}

void LevelMap::drawSprite(sf::RenderWindow& window, const sf::Texture& texture, sf::Vector2f center, float scale,
    sf::Color color, sf::Angle rotation) const
{
    sf::Sprite sprite(texture);
    sprite.setOrigin(sf::Vector2f(texture.getSize()) / 2.0f);
    sprite.setPosition(center);
    sprite.setScale({ scale, scale });
    sprite.setColor(color);
    sprite.setRotation(rotation);
    window.draw(sprite);
}

// Світіння. BlendAdd додає колір до того, що вже намальовано, тому воно схоже на світло
void LevelMap::drawGlow(sf::RenderWindow& window, sf::Vector2f center, float radius, sf::Color color) const {
    sf::Sprite sprite(m_resources.glow);
    sf::Vector2f size(m_resources.glow.getSize());
    sprite.setOrigin(size / 2.0f);
    sprite.setPosition(center);
    sprite.setScale(sf::Vector2f(1.0f, 1.0f) * (radius * 2.0f / size.x));
    sprite.setColor(color);
    window.draw(sprite, sf::BlendAdd);
}

void LevelMap::drawBackground(sf::RenderWindow& window) const {
    // Одна картинка плит повторюється на весь екран (setRepeated у resources.cpp)
    sf::Sprite plates(m_resources.steelPlates, sf::IntRect({ 0, 0 }, sf::Vector2i(m_field.size) + sf::Vector2i(1, 1)));
    plates.setPosition(m_field.position);
    window.draw(plates);

    // Дві зчеплені шестерні в кутку. Крутяться в різні боки,
    // а друга повернута на пів зубця, щоб зубці заходили в проміжки
    float left = m_field.position.x;
    float bottom = m_field.position.y + m_field.size.y;
    const float halfTooth = 360.0f / 16.0f / 2.0f;
    float angle = m_time * 14.0f;
    const sf::Color shade(88, 91, 98);

    drawSprite(window, m_resources.gear, { left + 60.0f, bottom - 20.0f }, 0.8f, shade, sf::degrees(angle));
    drawSprite(window, m_resources.gear, { left + 272.0f, bottom + 12.0f }, 0.8f, shade, sf::degrees(-angle + halfTooth));
    drawSprite(window, m_resources.gear, { m_panelPosition.x + 130.0f, bottom - 30.0f }, 1.0f, shade, sf::degrees(angle * 0.7f));

    // Обірвані ланцюги зі стелі, що трохи гойдаються
    const float hooks[] = { 0.67f, 0.74f, 0.93f };
    const float lengths[] = { 70.0f, 40.0f, 95.0f };
    for (int i = 0; i < 3; ++i) {
        float width = m_panelPosition.x - left;
        float swing = std::sin(m_time * 1.1f + static_cast<float>(i) * 1.7f) * 0.08f * lengths[i];
        sf::Vector2f hook(left + width * hooks[i], m_field.position.y - 6.0f);
        drawChain(window, hook, hook + sf::Vector2f(swing, lengths[i]), 0.0f, DARK_STEEL);
    }
}

// Ланцюг між двома точками. sag - на скільки пікселів він провисає посередині
void LevelMap::drawChain(sf::RenderWindow& window, sf::Vector2f start, sf::Vector2f end, float sag, sf::Color color) const {
    // Точка ланцюга: part = 0 - початок, 1 - кінець. 4*p*(1-p) дорівнює 1 посередині і 0 на кінцях
    auto pointAt = [&](float part) {
        sf::Vector2f point = start + (end - start) * part;
        point.y += sag * 4.0f * part * (1.0f - part);
        return point;
    };

    int count = std::max(static_cast<int>((end - start).length() / LINK_STEP), 1);
    for (int i = 0; i <= count; ++i) {
        float part = static_cast<float>(i) / static_cast<float>(count);
        sf::Vector2f direction = pointAt(part + 0.01f) - pointAt(part - 0.01f);

        // Ланки чергуються: одна до нас широким боком, наступна вузьким
        const sf::Texture& texture = (i % 2 == 0) ? m_resources.linkFront : m_resources.linkSide;
        drawSprite(window, texture, pointAt(part), LINK_SCALE, color, direction.angle());
    }
}

// Ланцюг від попереднього рівня до рівня index
void LevelMap::drawPath(sf::RenderWindow& window, std::size_t index) const {
    sf::Vector2f start = levelCenter(index - 1);
    sf::Vector2f end = levelCenter(index);
    float sag = 22.0f + 5.0f * std::sin(m_time * 1.3f + static_cast<float>(index));

    bool isOpen = !isLocked(index);
    drawChain(window, start, end, sag, isOpen ? STEEL : DARK_STEEL);
    if (!isOpen) return;

    // По відкритому ланцюгу біжать розпечені вогники
    for (int i = 0; i < 2; ++i) {
        float part = std::fmod(m_time * 0.35f + static_cast<float>(i) * 0.5f, 1.0f);
        sf::Vector2f point = start + (end - start) * part;
        point.y += sag * 4.0f * part * (1.0f - part);
        drawGlow(window, point, 22.0f, withAlpha(HOT, 0.9f));
    }
}

void LevelMap::drawLevel(sf::RenderWindow& window, std::size_t index, bool isHovered) const {
    const Level& level = getLevels()[index];
    sf::Vector2f center = levelCenter(index);
    float radius = levelRadius(index);
    bool locked = isLocked(index);
    bool isNext = index == m_completed;

    if (isHovered && !locked) radius *= 1.08f;

    // Світіння під жетоном: наступний рівень пульсує, бос загрозливо червоний
    if (isNext) {
        float strength = 0.55f + 0.45f * pulse(m_time, 3.5f);
        drawGlow(window, center, radius * 2.3f, withAlpha(level.isBoss ? DANGER : HOT, strength));
    }
    else if (level.isBoss) {
        drawGlow(window, center, radius * 1.9f, withAlpha(DANGER, 0.25f + 0.2f * pulse(m_time, 2.0f)));
    }

    const sf::Texture& texture = level.isBoss ? m_resources.bossPlate : m_resources.levelPlate;
    float scale = radius * 2.0f / static_cast<float>(texture.getSize().x);
    drawSprite(window, texture, center, scale, locked ? DARK_STEEL : STEEL);

    if (level.isBoss) {
        // Очі маски то розгоряються, то пригасають
        for (float side : { -1.0f, 1.0f }) {
            sf::Vector2f eye = center + sf::Vector2f(side * 20.0f, 1.0f) * scale;
            drawGlow(window, eye, radius * 0.32f, withAlpha(DANGER, 0.3f + 0.7f * pulse(m_time, 2.0f)));
        }
    }
    else if (!locked) {
        sf::Color color = isNext ? sf::Color(255, 190, 110) : DONE;
        drawGlow(window, center, radius * 0.8f, withAlpha(isNext ? HOT : DONE, 0.35f));

        sf::Text number = createText(m_resources.font, std::to_string(index + 1), 30, center, color);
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

    if (index == m_completed) {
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

// Сталева табличка внизу: номер, назва карти й суперник
void LevelMap::drawInfo(sf::RenderWindow& window, std::size_t index) const {
    const Level& level = getLevels()[index];
    const sf::Vector2f size(330.0f, 58.0f);

    float centerX = (m_field.position.x + m_panelPosition.x) / 2.0f;
    sf::Vector2f position(centerX - size.x / 2.0f, m_field.position.y + m_field.size.y - size.y - 18.0f);

    sf::RectangleShape plate(size);
    plate.setPosition(position);
    plate.setFillColor(sf::Color(38, 40, 44, 235));
    plate.setOutlineThickness(3.0f);
    plate.setOutlineColor(level.isBoss ? sf::Color(170, 45, 30) : sf::Color(125, 130, 138));
    window.draw(plate);

    std::string title = (level.isBoss ? "BOSS: " : "LEVEL " + std::to_string(index + 1) + ": ") + getMapName(level.map);
    std::string details;
    if (isLocked(index)) {
        details = "Locked. Beat level " + std::to_string(index) + " first";
    }
    else {
        details = "Enemy: " + getWeaponName(level.botLoadout.weapon) + ", " + getHullStats(level.botLoadout.hull).name + " hull";
        if (index < m_completed) details += "  (done)";
    }

    sf::Text titleText = createText(m_resources.font, title, 19, { centerX, position.y + 8.0f });
    titleText.setStyle(sf::Text::Bold);
    centerOriginX(titleText);
    window.draw(titleText);

    sf::Text detailsText = createText(m_resources.font, details, 14, { centerX, position.y + 34.0f }, sf::Color(185, 190, 198));
    centerOriginX(detailsText);
    window.draw(detailsText);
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
