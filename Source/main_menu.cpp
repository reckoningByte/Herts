#include "main_menu.h"
#include "config.h"
#include "steel.h"
#include "tank_picture.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace {
    const float CENTER = 400.0f;
    const float LOGO_Y = 150.0f;
    const float LOGO_WIDTH = 470.0f;
    const float LOGO_SHINE_PAUSE = 5.0f;        // як часто по назві пробігає світло
    const float ENTRANCE_TIME = 0.45f;          // скільки кнопка виїжджає на місце
}

MainMenu::MainMenu(const Resources& resources)
    : m_resources(resources)
{
    const sf::Font& font = resources.titleFont;
    m_buttons.emplace_back(font, "PLAY", 32u, sf::Vector2f(290.0f, 74.0f), sf::Vector2f(CENTER, 300.0f), ButtonStyle::MAIN);
    m_buttons.emplace_back(font, "WITH A FRIEND", 18u, sf::Vector2f(250.0f, 46.0f), sf::Vector2f(CENTER, 382.0f));
    m_buttons.emplace_back(font, "ONLINE", 18u, sf::Vector2f(250.0f, 46.0f), sf::Vector2f(CENTER, 444.0f));
    m_buttons.emplace_back(font, "EXIT", 18u, sf::Vector2f(250.0f, 46.0f), sf::Vector2f(CENTER, 506.0f));
}

std::optional<MainMenuAction> MainMenu::handleClick(sf::Vector2f mousePos) {
    for (std::size_t i = 0; i < m_buttons.size(); ++i) {
        if (m_buttons[i].click(mousePos)) return static_cast<MainMenuAction>(i);
    }
    return std::nullopt;
}

// Швидко на початку, повільно в кінці
float MainMenu::entrance(float start) const {
    float left = 1.0f - std::clamp((m_time - start) / ENTRANCE_TIME, 0.0f, 1.0f);
    return 1.0f - left * left * left;
}

void MainMenu::draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) {
    m_time += FRAME_TIME;

    // Ліворуч танк гравця, праворуч його суперник
    drawTank(window, loadout, true);
    drawTank(window, { WeaponType::DOUBLE, HullType::HEAVY, RED_SKIN }, false);
    drawLogo(window);
    drawHint(window);

    // Кнопки виїжджають знизу по черзі
    for (std::size_t i = 0; i < m_buttons.size(); ++i) {
        float part = entrance(0.12f + 0.07f * static_cast<float>(i));
        float hidden = (1.0f - part) * m_field.size.y * 0.6f;

        sf::Vector2f place = m_buttons[i].getCenter();
        m_buttons[i].update(mousePos);
        m_buttons[i].setCenter(place + sf::Vector2f(0.0f, hidden));
        m_buttons[i].draw(window);
        m_buttons[i].setCenter(place);
    }
}

// Підказка внизу екрана
void MainMenu::drawHint(sf::RenderWindow& window) const {
    float bottom = m_field.position.y + m_field.size.y;
    sf::Text text = createText(m_resources.font, "F11 - fullscreen", 14, { CENTER, bottom - 24.0f },
        withAlpha(GRAY_TEXT, 0.8f * entrance(0.5f)));
    centerOrigin(text);
    window.draw(text);
}

void MainMenu::drawLogo(sf::RenderWindow& window) const {
    const sf::Texture& texture = m_resources.logo;
    sf::Vector2f textureSize(texture.getSize());

    // Назва прилітає великою і стискається до свого розміру, а далі ледь помітно дихає
    float part = entrance(0.0f);
    float breath = 1.0f + 0.008f * std::sin(m_time * 1.6f);
    float scale = LOGO_WIDTH / textureSize.x * (1.0f + 0.5f * (1.0f - part)) * breath;
    sf::Vector2f center(CENTER, LOGO_Y);

    drawGlow(window, m_resources, center, 330.0f, withAlpha(sf::Color(255, 110, 25), (0.3f + 0.08f * std::sin(m_time * 1.6f)) * part));
    drawSprite(window, texture, center, scale, withAlpha(sf::Color::White, part));

    // Світло, що біжить по літерах: та сама картинка, але лише похила смужка і з додаванням кольору
    float shine = std::fmod(m_time, LOGO_SHINE_PAUSE) / 0.9f;
    if (shine >= 1.0f) return;
    float width = textureSize.y * 0.4f;
    float slant = textureSize.y * 0.35f;
    float x = -width - slant + (textureSize.x + 2.0f * (width + slant)) * shine;

    sf::VertexArray strip(sf::PrimitiveType::TriangleStrip);
    for (int i = -1; i <= 1; ++i) {
        // Посередині смужка яскрава, а краї прозорі
        sf::Color color(255, 235, 200, i == 0 ? 190 : 0);
        for (float y : { 0.0f, textureSize.y }) {
            sf::Vector2f point(x + static_cast<float>(i) * width + (y == 0.0f ? slant : -slant), y);
            strip.append({ point, color, point });      // точка на картинці та сама, що й на екрані
        }
    }
    sf::RenderStates states(sf::BlendAdd);
    states.texture = &texture;
    states.transform.translate(center).scale({ scale, scale }).translate(-textureSize / 2.0f);
    window.draw(strip, states);
}

void MainMenu::drawTank(sf::RenderWindow& window, const Loadout& loadout, bool isLeft) const {
    const float side = isLeft ? -1.0f : 1.0f;
    float edge = isLeft ? m_field.position.x : m_field.position.x + m_field.size.x;

    // На широкому екрані танк посередині вільного місця, на вузькому ховається за край
    float space = std::abs(edge - CENTER) - 145.0f;
    sf::Vector2f center(CENTER + side * (145.0f + std::max(space / 2.0f, 95.0f)), 400.0f);
    center.x += side * 420.0f * (1.0f - entrance(0.05f));

    sf::Color light = isLeft ? sf::Color(70, 150, 230) : sf::Color(230, 60, 35);
    drawGlow(window, m_resources, center, 210.0f, withAlpha(light, 0.42f + 0.08f * std::sin(m_time * 2.0f + side)));

    // Корпус дивиться вгору, а дуло водить стволом біля суперника
    float swing = 9.0f * std::sin(m_time * 0.8f + side) + 3.0f * std::sin(m_time * 2.1f);
    drawTankPicture(window, m_resources, loadout, center, 2.7f, sf::degrees(-side * (38.0f + swing)));
}
