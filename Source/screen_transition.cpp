#include "screen_transition.h"
#include "config.h"
#include "steel.h"
#include "ui.h"
#include "ui_sound.h"
#include <algorithm>
#include <utility>

namespace {
    // За скільки секунд екран закривається і відкривається
    const float FADE_TIME = 0.14f;
    const float GATES_TIME = 0.32f;
    const float GATES_HOLD = 0.12f;
}

void ScreenTransition::start(TransitionStyle style, std::function<void()> action) {
    m_style = style;
    m_action = std::move(action);
    m_hold = 0.0f;
}

void ScreenTransition::reveal(TransitionStyle style) {
    m_style = style;
    m_action = nullptr;
    m_cover = 1.0f;
    m_hold = 0.0f;
    if (style == TransitionStyle::GATES) requestUiSound(UiSound::GATE);
}

void ScreenTransition::update() {
    bool isGates = m_style == TransitionStyle::GATES;
    float step = FRAME_TIME / (isGates ? GATES_TIME : FADE_TIME);

    if (isClosing()) {
        m_cover = std::min(m_cover + step, 1.0f);
        if (m_cover < 1.0f) return;

        // Спершу забираємо дію собі: вона сама може почати новий перехід
        std::function<void()> action = std::exchange(m_action, nullptr);
        m_hold = isGates ? GATES_HOLD : 0.0f;
        if (isGates) requestUiSound(UiSound::GATE);
        action();
    }
    else if (m_hold > 0.0f) {
        m_hold -= FRAME_TIME;
    }
    else {
        m_cover = std::max(m_cover - step, 0.0f);
    }
}

void ScreenTransition::draw(sf::RenderWindow& window) const {
    if (m_cover <= 0.0f) return;
    const sf::View& view = window.getView();
    sf::FloatRect area(view.getCenter() - view.getSize() / 2.0f, view.getSize());

    if (m_style == TransitionStyle::GATES) {
        drawGate(window, area, true);
        drawGate(window, area, false);
    }
    else {
        sf::Color shade = withAlpha(sf::Color(10, 11, 14), m_cover);
        drawGradient(window, area, shade, shade);
    }
}

// Одна стулка: сталеві плити, а на краю небезпечні смуги
void ScreenTransition::drawGate(sf::RenderWindow& window, const sf::FloatRect& area, bool isLeft) const {
    const float side = isLeft ? -1.0f : 1.0f;
    const float width = area.size.x / 2.0f;
    const float edgeWidth = 26.0f;

    // Розганяється, коли зачиняється, і тому добре "б'є" посередині
    float open = 1.0f - m_cover * m_cover;
    float edge = area.getCenter().x + side * (width + 14.0f) * open;       // де зараз край стулки
    float left = isLeft ? edge - width : edge;

    sf::Sprite plates(m_resources.steelPlates, sf::IntRect({ 0, 0 }, sf::Vector2i(static_cast<int>(width) + 1, static_cast<int>(area.size.y) + 1)));
    plates.setPosition({ left, area.position.y });
    plates.setColor(sf::Color(175, 178, 186));
    window.draw(plates);

    sf::RectangleShape band({ edgeWidth, area.size.y });
    band.setPosition({ isLeft ? edge - edgeWidth : edge, area.position.y });
    band.setFillColor(sf::Color(22, 23, 26));
    band.setOutlineThickness(2.0f);
    band.setOutlineColor(sf::Color(110, 115, 124));
    window.draw(band);

    // Похилі помаранчеві смуги. На стулках вони віддзеркалені
    for (float y = area.position.y - edgeWidth; y < area.position.y + area.size.y; y += 44.0f) {
        sf::ConvexShape stripe(4);
        stripe.setPoint(0, { edge, y });
        stripe.setPoint(1, { edge + side * edgeWidth, y + edgeWidth });
        stripe.setPoint(2, { edge + side * edgeWidth, y + edgeWidth + 20.0f });
        stripe.setPoint(3, { edge, y + 20.0f });
        stripe.setFillColor(sf::Color(226, 138, 32));
        window.draw(stripe);
    }
}
