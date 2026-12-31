#include "ui.h"
#include "config.h"
#include "steel.h"
#include "ui_sound.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace {
    const float SHINE_TIME = 0.55f;         // скільки блиск біжить через кнопку
    const float SHINE_PAUSE = 3.5f;         // як часто головна кнопка блищить сама
    const float SLANT = 0.5f;               // нахил блиску і заливки

    const sf::Color DARK_TEXT(38, 20, 6);   // напис на яскравій кнопці

    using Points = std::vector<sf::Vector2f>;

    // Прямокутник навколо точки (0, 0), у якого зрізано лівий верхній і правий нижній кути
    Points createPlate(sf::Vector2f size, float cut) {
        sf::Vector2f half = size / 2.0f;
        return {
            { -half.x + cut, -half.y }, { half.x, -half.y }, { half.x, half.y - cut },
            { half.x - cut, half.y }, { -half.x, half.y }, { -half.x, -half.y + cut }
        };
    }

    float cutSize(sf::Vector2f size) {
        return std::min(size.x, size.y) * 0.24f;
    }

    // Ріже фігуру похилою лінією і лишає те, що ліворуч від неї (або праворуч)
    Points cutPlate(const Points& points, float lineX, bool keepsLeft) {
        // Відстань точки від лінії: додатна з того боку, який лишаємо
        auto distance = [&](sf::Vector2f point) {
            float x = point.x + point.y * SLANT - lineX;
            return keepsLeft ? -x : x;
        };

        Points result;
        for (std::size_t i = 0; i < points.size(); ++i) {
            sf::Vector2f start = points[i];
            sf::Vector2f end = points[(i + 1) % points.size()];
            float startDistance = distance(start);
            float endDistance = distance(end);

            if (startDistance >= 0.0f) result.push_back(start);
            // Кінці ребра по різні боки: додаємо точку, де лінія його перетинає
            if ((startDistance >= 0.0f) != (endDistance >= 0.0f)) {
                result.push_back(start + (end - start) * (startDistance / (startDistance - endDistance)));
            }
        }
        return result;
    }

    // Фігура, залита переходом від top до bottom. height - висота всієї пластини
    void drawPlate(sf::RenderWindow& window, const Points& points, float height, sf::Color top, sf::Color bottom,
        const sf::RenderStates& states)
    {
        if (points.size() < 3) return;
        sf::VertexArray shape(sf::PrimitiveType::TriangleFan, points.size());
        for (std::size_t i = 0; i < points.size(); ++i) {
            shape[i].position = points[i];
            shape[i].color = mixColors(top, bottom, points[i].y / height + 0.5f);
        }
        window.draw(shape, states);
    }

    void drawPlateOutline(sf::RenderWindow& window, const Points& points, float thickness, sf::Color color,
        const sf::RenderStates& states)
    {
        sf::ConvexShape shape(points.size());
        for (std::size_t i = 0; i < points.size(); ++i) {
            shape.setPoint(i, points[i]);
        }
        shape.setFillColor(sf::Color::Transparent);
        shape.setOutlineThickness(thickness);
        shape.setOutlineColor(color);
        window.draw(shape, states);
    }

    // М'яке сяйво навколо: кілька прозорих обводок, кожна ширша за попередню
    void drawHalo(sf::RenderWindow& window, const Points& points, sf::Color color, float strength,
        const sf::RenderStates& states)
    {
        if (strength < 0.01f) return;
        for (float thickness : { 4.0f, 7.0f, 11.0f, 16.0f }) {
            drawPlateOutline(window, points, thickness, withAlpha(color, 0.13f * strength), states);
        }
    }
}

// --- КНОПКА ---

Button::Button(const sf::Font& font, const std::string& label, unsigned int charSize,
    sf::Vector2f size, sf::Vector2f center, ButtonStyle style)
    : m_text(createText(font, label, charSize, { 0.0f, 0.0f })),
    m_size(size),
    m_center(center),
    m_style(style),
    m_shineTime(SHINE_TIME)     // поки не блищить
{
    centerOrigin(m_text);
}

bool Button::contains(sf::Vector2f point) const {
    return sf::FloatRect(m_center - m_size / 2.0f, m_size).contains(point);
}

bool Button::click(sf::Vector2f point) {
    if (!m_isEnabled || !contains(point)) return false;
    m_press.set(1.0f);
    requestUiSound(UiSound::CLICK);
    return true;
}

void Button::setLabel(const std::string& label) {
    m_text.setString(label);
    centerOrigin(m_text);       // ширина напису змінилася, тому центр треба порахувати знову
}

void Button::update(sf::Vector2f mousePos) {
    bool wasHovered = m_hover.isHovered();
    m_hover.update(m_isEnabled && contains(mousePos));
    m_press.approach(0.0f, 0.15f);

    m_shineTime += FRAME_TIME;
    bool isShineAgain = m_style != ButtonStyle::NORMAL && m_shineTime > SHINE_PAUSE;
    if ((m_hover.isHovered() && !wasHovered) || isShineAgain) m_shineTime = 0.0f;
}

void Button::draw(sf::RenderWindow& window) const {
    const float hover = m_hover.get();
    const Points plate = createPlate(m_size, cutSize(m_size));

    // Усе малюємо навколо точки (0, 0), а transform ставить кнопку на місце і змінює її розмір
    float scale = 1.0f + 0.05f * hover - 0.08f * m_press.get();
    sf::RenderStates states;
    states.transform.translate(m_center).scale({ scale, scale });

    sf::Color top(74, 79, 88);
    sf::Color bottom(40, 43, 49);
    sf::Color brightTop(255, 190, 80);
    sf::Color brightBottom(236, 112, 20);
    if (m_style == ButtonStyle::READY) {
        brightTop = sf::Color(120, 225, 130);
        brightBottom = sf::Color(35, 150, 75);
    }
    bool isBright = m_style != ButtonStyle::NORMAL && m_isEnabled;

    sf::RenderStates shadow = states;
    shadow.transform.translate({ 0.0f, 5.0f });
    drawPlate(window, plate, m_size.y, sf::Color(0, 0, 0, 120), sf::Color(0, 0, 0, 120), shadow);
    drawHalo(window, plate, brightBottom, isBright ? 0.35f + 0.65f * hover : hover, states);

    // Під мишею світлішає яскрава кнопка, а темну заливає кольором зліва направо
    if (isBright) {
        drawPlate(window, plate, m_size.y, mixColors(brightTop, sf::Color::White, 0.25f * hover),
            mixColors(brightBottom, brightTop, 0.35f * hover), states);
    }
    else {
        if (!m_isEnabled) top = bottom = sf::Color(38, 40, 45);
        drawPlate(window, plate, m_size.y, top, bottom, states);

        float reach = m_size.x / 2.0f + m_size.y * SLANT;       // за цією межею від центру кнопки вже немає
        float fill = -reach + 5.0f + (reach * 2.0f) * hover;    // без миші видно лише вузьку смужку зліва
        if (m_isEnabled) drawPlate(window, cutPlate(plate, fill, true), m_size.y, brightTop, brightBottom, states);
    }

    // Блиск: похила світла смуга біжить зліва направо
    float shine = m_shineTime / SHINE_TIME;
    if (shine < 1.0f && m_isEnabled) {
        float x = (m_size.x + m_size.y * 2.0f) * (shine - 0.5f);
        float width = m_size.y * 0.35f;
        Points strip = cutPlate(cutPlate(plate, x + width, true), x - width, false);
        drawPlate(window, strip, m_size.y, sf::Color(255, 255, 255, 110), sf::Color(255, 255, 255, 50), states);
    }

    sf::Color border = isBright ? sf::Color(255, 225, 170) : mixColors(sf::Color(120, 126, 136), sf::Color(255, 215, 150), hover);
    if (m_style == ButtonStyle::READY) border = sf::Color(200, 255, 205);
    drawPlateOutline(window, plate, 1.5f, m_isEnabled ? border : sf::Color(75, 79, 86), states);

    sf::Text text = m_text;
    sf::Color textColor = isBright ? DARK_TEXT : mixColors(LIGHT_TEXT, DARK_TEXT, hover);
    text.setFillColor(m_isEnabled ? textColor : sf::Color(120, 125, 132));
    window.draw(text, states);
}

// --- КЛІТИНКА ---

void Tile::update(bool isHovered, bool isSelected) {
    m_hover.update(isHovered);
    m_select.approach(isSelected ? 1.0f : 0.0f);
}

void Tile::draw(sf::RenderWindow& window, const sf::FloatRect& area, sf::Color accent) const {
    const float hover = m_hover.get();
    const float select = m_select.get();
    const Points plate = createPlate(area.size, std::min(cutSize(area.size), 14.0f));

    sf::RenderStates states;
    states.transform.translate(area.getCenter());

    // Чим яскравіша клітинка, тим більше в ній кольору вибраного
    sf::Color top = mixColors(sf::Color(56, 60, 68), sf::Color(80, 85, 95), hover);
    sf::Color bottom = mixColors(sf::Color(34, 37, 42), sf::Color(50, 54, 61), hover);
    drawHalo(window, plate, accent, select * 0.7f, states);
    drawPlate(window, plate, area.size.y, mixColors(top, accent, 0.12f * select), mixColors(bottom, accent, 0.32f * select), states);

    sf::Color border = mixColors(sf::Color(88, 93, 102), sf::Color(190, 196, 205), hover);
    drawPlateOutline(window, plate, 1.0f + 1.5f * select, mixColors(border, accent, select), states);
}

// --- ПАНЕЛЬ І КОЛЬОРИ ---

void drawPanel(sf::RenderWindow& window, const sf::FloatRect& area, sf::Color accent) {
    const float cut = std::min(cutSize(area.size), 20.0f);
    const Points plate = createPlate(area.size, cut);

    sf::RenderStates states;
    states.transform.translate(area.getCenter());
    sf::RenderStates shadow = states;
    shadow.transform.translate({ 0.0f, 8.0f });

    drawPlate(window, plate, area.size.y, sf::Color(0, 0, 0, 110), sf::Color(0, 0, 0, 110), shadow);
    drawPlate(window, plate, area.size.y, sf::Color(46, 50, 57, 240), sf::Color(24, 26, 31, 240), states);
    drawPlateOutline(window, plate, 1.5f, sf::Color(98, 104, 114), states);

    sf::RectangleShape line({ area.size.x - cut, 3.0f });
    line.setPosition(area.position + sf::Vector2f(cut, -1.5f));
    line.setFillColor(accent);
    window.draw(line);
}

void drawStatBar(sf::RenderWindow& window, const sf::FloatRect& area, float part, sf::Color color) {
    drawGradient(window, area, sf::Color(16, 18, 21), sf::Color(28, 31, 36));
    sf::FloatRect filled(area.position, { area.size.x * std::clamp(part, 0.0f, 1.0f), area.size.y });
    drawGradient(window, filled, mixColors(color, sf::Color::White, 0.35f), color);
}

void drawGradient(sf::RenderWindow& window, const sf::FloatRect& area, sf::Color top, sf::Color bottom) {
    sf::Vector2f start = area.position;
    sf::Vector2f end = area.position + area.size;
    const sf::Vertex corners[] = {
        { start, top }, { { end.x, start.y }, top }, { { start.x, end.y }, bottom }, { end, bottom }
    };
    window.draw(corners, 4, sf::PrimitiveType::TriangleStrip);
}

sf::Color mixColors(sf::Color first, sf::Color second, float part) {
    part = std::clamp(part, 0.0f, 1.0f);
    auto mix = [part](std::uint8_t a, std::uint8_t b) {
        return static_cast<std::uint8_t>(std::lround(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * part));
    };
    return { mix(first.r, second.r), mix(first.g, second.g), mix(first.b, second.b), mix(first.a, second.a) };
}

// --- НАПИСИ ---

sf::Text createText(const sf::Font& font, const std::string& label, unsigned int charSize,
    sf::Vector2f position, sf::Color color)
{
    sf::Text text(font, label, charSize * static_cast<unsigned int>(TEXT_QUALITY));
    text.setScale({ 1.0f / TEXT_QUALITY, 1.0f / TEXT_QUALITY });
    text.setFillColor(color);
    text.setPosition(position);
    return text;
}

void setTextOutline(sf::Text& text, float thickness, sf::Color color) {
    text.setOutlineThickness(thickness * TEXT_QUALITY);
    text.setOutlineColor(color);
}

void centerOrigin(sf::Text& text) {
    text.setOrigin(text.getLocalBounds().getCenter());
}

void centerOriginX(sf::Text& text, float originY) {
    text.setOrigin({ text.getLocalBounds().getCenter().x, originY * TEXT_QUALITY });
}
