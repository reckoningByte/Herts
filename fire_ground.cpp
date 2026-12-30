#include "fire_ground.h"
#include "config.h"
#include "steel.h"
#include "ui.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace {
    // Шкода за секунду
    const float LAVA_DAMAGE = 20.0f;
    const float VENT_DAMAGE = 45.0f;
    const float PATCH_DAMAGE = 14.0f;
    const float AFTER_BURN = 0.6f;          // скільки секунд танк ще горить, коли виїхав з вогню

    // Цикл решітки: спокій, попередження, вогонь
    const float VENT_WARNING = 2.4f;        // з якої секунди розжарюється
    const float VENT_FIRE = 3.3f;           // з якої горить
    const float VENT_CYCLE = 4.4f;          // коли все починається знову

    // Підйом лави
    const float FLOOD_START = 120.0f;       // через скільки секунд бою починається
    const float FLOOD_DURATION = 40.0f;     // за скільки заливає все поле
    const float FLOOD_MESSAGE_TIME = 3.0f;  // скільки видно попередження
    const float HURRY_TIME = 10.0f;         // останні секунди таймер червоний

    const float PATCH_TIME = 2.6f;
    const float PATCH_RADIUS = 24.0f;

    const sf::Color HOT(255, 120, 30);

    float randomFloat(float low, float high) {
        return low + (high - low) * static_cast<float>(std::rand() % 1000) / 999.0f;
    }

    // Сама поверхня металу. Малюнок прив'язаний до поля, а не до прямокутника,
    // тому кілька прямокутників поруч зливаються без шва
    void drawLavaSurface(sf::RenderWindow& window, const Resources& resources, const sf::FloatRect& rect, float time) {
        // Дві однакові картинки пливуть у різні боки. Друга додає світла, тому здається, що метал тече
        sf::Vector2i size(rect.size);
        sf::Vector2i start(rect.position);
        int shift = static_cast<int>(time * 14.0f);
        sf::Sprite lava(resources.lava, sf::IntRect(start + sf::Vector2i(shift, shift / 2), size));
        lava.setPosition(sf::Vector2f(start));
        window.draw(lava);

        lava.setTextureRect(sf::IntRect(start + sf::Vector2i(90 - shift, 40), size));
        auto light = static_cast<std::uint8_t>(80.0f + 30.0f * std::sin(time * 1.8f));
        lava.setColor(sf::Color(light, light, light));
        window.draw(lava, sf::BlendAdd);
    }
}

void drawLava(sf::RenderWindow& window, const Resources& resources, const sf::FloatRect& rect, float time) {
    // Заграва на підлозі навколо: кілька дедалі ширших напівпрозорих прямокутників
    for (float margin : { 26.0f, 17.0f, 9.0f }) {
        sf::Vector2f offset(margin, margin);
        sf::RectangleShape light(rect.size + offset * 2.0f);
        light.setPosition(rect.position - offset);
        light.setFillColor(sf::Color(255, 90, 20, 16));
        window.draw(light, sf::BlendAdd);
    }

    // Сталевий бортик
    sf::RectangleShape border(rect.size);
    border.setPosition(rect.position);
    border.setFillColor(sf::Color::Black);
    border.setOutlineThickness(5.0f);
    border.setOutlineColor(sf::Color(64, 58, 58));
    window.draw(border);

    drawLavaSurface(window, resources, rect, time);
}

FireGround::FireGround(const Resources& resources)
    : m_resources(resources),
    m_ventSound(resources.flameStart),
    m_floodSound(resources.flameStart)
{
    m_ventSound.setVolume(35.0f);
    m_floodSound.setPitch(0.6f);        // нижчий і довший за решітки
}

void FireGround::reset(const BattleMap& map) {
    m_lava = map.lava;
    m_vents = map.vents;
    m_canFlood = map.theme == Theme::FIRE;
    m_particles.clear();
    m_time = 0.0f;
    startRound();
}

void FireGround::startRound() {
    m_patches.clear();
    m_roundTime = 0.0f;
}

void FireGround::setTime(float time, float roundTime) {
    bool wasFlooding = isFlooding();
    m_time = time;
    m_roundTime = roundTime;
    if (isFlooding() && !wasFlooding) m_floodSound.play();
}

bool FireGround::isFlooding() const {
    return m_canFlood && m_roundTime >= FLOOD_START;
}

// Поле стискається до центру рівномірно: ширина і висота доходять до нуля одночасно
sf::FloatRect FireGround::safeArea() const {
    if (!isFlooding()) return m_field;

    float left = std::max(1.0f - (m_roundTime - FLOOD_START) / FLOOD_DURATION, 0.0f);
    sf::Vector2f size = m_field.size * left;
    return { m_field.getCenter() - size / 2.0f, size };
}

void FireGround::addPatch(sf::Vector2f position) {
    m_patches.push_back({ position, PATCH_TIME });
}

// delay зсуває цикл, щоб решітки вивергалися не всі разом. fmod - остача від ділення:
// час після кожного повного циклу знову починається з нуля
float FireGround::ventTime(const Vent& vent) const {
    return std::fmod(m_time + vent.delay, VENT_CYCLE);
}

bool FireGround::isErupting(const Vent& vent) const {
    return ventTime(vent) >= VENT_FIRE;
}

void FireGround::update(Tank& first, Tank& second, bool canHurt) {
    std::vector<bool> wasErupting;
    for (const auto& vent : m_vents) wasErupting.push_back(isErupting(vent));

    m_time += FRAME_TIME;

    for (std::size_t i = 0; i < m_vents.size(); ++i) {
        const Vent& vent = m_vents[i];
        if (isErupting(vent)) {
            if (!wasErupting[i]) m_ventSound.play();
            for (int k = 0; k < 4; ++k) addParticle(vent.center, vent.radius * 0.7f, 170.0f);
        }
        else if (ventTime(vent) > VENT_WARNING && std::rand() % 3 == 0) {
            addParticle(vent.center, vent.radius * 0.6f, 50.0f);
        }
    }

    // Над лавою зрідка спалахують язички
    for (const auto& pool : m_lava) {
        if (std::rand() % 7 == 0) {
            sf::Vector2f point(randomFloat(0.0f, pool.size.x), randomFloat(0.0f, pool.size.y));
            addParticle(pool.position + point, 3.0f, 45.0f);
        }
    }

    for (auto& patch : m_patches) {
        patch.timeLeft -= FRAME_TIME;
        if (std::rand() % 4 == 0) addParticle(patch.position, PATCH_RADIUS * 0.6f, 60.0f);
    }
    std::erase_if(m_patches, [](const Patch& patch) { return patch.timeLeft <= 0.0f; });

    for (auto& particle : m_particles) {
        particle.age += FRAME_TIME;
        particle.position += particle.velocity * FRAME_TIME;
    }
    std::erase_if(m_particles, [](const Particle& particle) { return particle.age >= particle.lifetime; });

    if (canHurt) {
        // Час іде лише під час самого бою, без заставки
        bool wasFlooding = isFlooding();
        m_roundTime += FRAME_TIME;
        if (isFlooding() && !wasFlooding) m_floodSound.play();

        hurt(first);
        hurt(second);
    }
}

// Рахуємо за центром танка: краєм гусениці зачепити лаву не страшно
void FireGround::hurt(Tank& tank) const {
    if (tank.isDead() || tank.isFireproof()) return;
    sf::Vector2f position = tank.getPosition();
    float damage = 0.0f;

    if (isFlooding() && !safeArea().contains(position)) damage = LAVA_DAMAGE;
    for (const auto& pool : m_lava) {
        if (pool.contains(position)) damage = std::max(damage, LAVA_DAMAGE);
    }
    for (const auto& vent : m_vents) {
        bool isInside = (vent.center - position).length() < vent.radius + 8.0f;
        if (isInside && isErupting(vent)) damage = std::max(damage, VENT_DAMAGE);
    }
    for (const auto& patch : m_patches) {
        if ((patch.position - position).length() < PATCH_RADIUS + 8.0f) damage = std::max(damage, PATCH_DAMAGE);
    }

    // Беремо найгарячіше, а не суму, інакше кілька плям поруч спалили б танк миттєво
    if (damage > 0.0f) {
        tank.takeDamage(damage * FRAME_TIME);
        tank.ignite(AFTER_BURN);
    }
}

void FireGround::addParticle(sf::Vector2f center, float spread, float rise) {
    Particle particle;
    particle.position = center + sf::Vector2f(randomFloat(-spread, spread), randomFloat(-spread, spread));
    particle.velocity = { randomFloat(-14.0f, 14.0f), -randomFloat(rise * 0.5f, rise) };
    particle.age = 0.0f;
    particle.lifetime = randomFloat(0.3f, 0.6f);
    particle.size = randomFloat(5.0f, 11.0f);
    m_particles.push_back(particle);
}

// --- МАЛЮВАННЯ ---

// Чотири прямокутники навколо ще сухої середини
void FireGround::drawFlood(sf::RenderWindow& window) const {
    sf::FloatRect safe = safeArea();
    sf::Vector2f start = m_field.position;
    sf::Vector2f end = m_field.position + m_field.size;
    sf::Vector2f safeEnd = safe.position + safe.size;

    // +1, щоб після округлення до цілих пікселів не лишилося щілин
    float width = m_field.size.x + 1.0f;
    const sf::FloatRect parts[] = {
        { start, { width, safe.position.y - start.y + 1.0f } },                                             // зверху
        { { start.x, safeEnd.y }, { width, end.y - safeEnd.y + 1.0f } },                                    // знизу
        { { start.x, safe.position.y }, { safe.position.x - start.x + 1.0f, safe.size.y + 1.0f } },         // ліворуч
        { { safeEnd.x, safe.position.y }, { end.x - safeEnd.x + 1.0f, safe.size.y + 1.0f } }                // праворуч
    };
    for (const auto& part : parts) {
        drawLavaSurface(window, m_resources, part, m_time);
    }

    // Розжарений край, щоб межу було добре видно
    sf::RectangleShape edge(safe.size);
    edge.setPosition(safe.position);
    edge.setFillColor(sf::Color::Transparent);
    edge.setOutlineColor(sf::Color(255, 210, 110));
    edge.setOutlineThickness(3.0f);
    window.draw(edge);
    edge.setOutlineColor(sf::Color(255, 90, 20, 45));
    edge.setOutlineThickness(-14.0f);       // від'ємна товщина - рамка всередину
    window.draw(edge, sf::BlendAdd);
}

void FireGround::drawFloor(sf::RenderWindow& window) const {
    for (const auto& pool : m_lava) {
        drawLava(window, m_resources, pool, m_time);
    }

    for (const auto& vent : m_vents) {
        float scale = vent.radius * 2.0f / static_cast<float>(m_resources.vent.getSize().x);
        drawSprite(window, m_resources.vent, vent.center, scale);

        // Перед виверженням решітка дедалі яскравіше розжарюється, це знак тікати
        float time = ventTime(vent);
        float heat = std::clamp((time - VENT_WARNING) / (VENT_FIRE - VENT_WARNING), 0.0f, 1.0f);
        if (heat > 0.0f) {
            drawGlow(window, m_resources, vent.center, vent.radius * (1.1f + 0.7f * heat), withAlpha(HOT, heat));
        }
    }

    if (isFlooding()) drawFlood(window);

    for (const auto& patch : m_patches) {
        float strength = std::min(patch.timeLeft, 1.0f);        // в останню секунду тане
        drawGlow(window, m_resources, patch.position, PATCH_RADIUS * 1.7f, withAlpha(HOT, 0.55f * strength));
    }
}

void FireGround::drawFlames(sf::RenderWindow& window) const {
    for (const auto& particle : m_particles) {
        // Спершу жовта, потім червона, і водночас зменшується й тане
        float part = particle.age / particle.lifetime;
        float size = particle.size * (1.0f - 0.6f * part);
        auto green = static_cast<std::uint8_t>(200.0f * (1.0f - part) + 40.0f);

        sf::CircleShape shape(size);
        shape.setOrigin({ size, size });
        shape.setPosition(particle.position);
        shape.setFillColor(withAlpha(sf::Color(255, green, 40), 0.6f * (1.0f - part)));
        window.draw(shape, sf::BlendAdd);
    }
}

// Праворуч від кнопки паузи. Коли час вийшов, замість цифр попередження посередині
void FireGround::drawTimer(sf::RenderWindow& window) const {
    if (!m_canFlood) return;
    sf::Vector2f top(m_field.getCenter().x, m_field.position.y);

    if (!isFlooding()) {
        // ceil округлює вгору, щоб нуль з'явився лише тоді, коли час справді вийшов
        int seconds = static_cast<int>(std::ceil(FLOOD_START - m_roundTime));
        std::string label = std::to_string(seconds / 60) + (seconds % 60 < 10 ? ":0" : ":") + std::to_string(seconds % 60);

        bool isHurry = seconds <= HURRY_TIME;
        sf::Text text = createText(m_resources.font, label, 22, top + sf::Vector2f(64.0f, 30.0f),
            isHurry ? sf::Color(255, 90, 60) : sf::Color(225, 230, 235));
        text.setStyle(sf::Text::Bold);
        text.setOutlineThickness(2.0f);
        text.setOutlineColor(sf::Color::Black);
        centerOrigin(text);
        window.draw(text);
        return;
    }

    float passed = m_roundTime - FLOOD_START;
    if (passed > FLOOD_MESSAGE_TIME) return;
    sf::Text text = createText(m_resources.font, "LAVA IS RISING!", 44, top + sf::Vector2f(0.0f, 170.0f),
        withAlpha(HOT, FLOOD_MESSAGE_TIME - passed));
    text.setStyle(sf::Text::Bold);
    text.setOutlineThickness(3.0f);
    text.setOutlineColor(withAlpha(sf::Color::Black, FLOOD_MESSAGE_TIME - passed));
    centerOrigin(text);
    window.draw(text);
}
