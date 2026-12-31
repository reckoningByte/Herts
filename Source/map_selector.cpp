#include "map_selector.h"
#include "map.h"

namespace {
    const sf::Vector2f CENTER(400.0f, 487.0f);
    const float ARROW_DISTANCE = 128.0f;        // від назви до стрілки
}

MapSelector::MapSelector(const Resources& resources)
    : m_prevButton(resources.titleFont, "<", 20, { 38.0f, 38.0f }, CENTER - sf::Vector2f(ARROW_DISTANCE, 0.0f)),
    m_nextButton(resources.titleFont, ">", 20, { 38.0f, 38.0f }, CENTER + sf::Vector2f(ARROW_DISTANCE, 0.0f)),
    m_name(createText(resources.font, "", 18, CENTER))
{
    setMap(0);
}

void MapSelector::setMap(std::size_t index) {
    if (index != m_index) m_shift.set(index > m_index ? 30.0f : -30.0f);
    m_index = index;
    m_name.setString("Map: " + getMapName(static_cast<MapType>(index)));
    centerOriginX(m_name, 11.0f);
}

// Номер карти змінюється по колу
void MapSelector::handleClick(sf::Vector2f mousePos) {
    if (m_prevButton.click(mousePos)) setMap((m_index + MAP_TYPE_COUNT - 1) % MAP_TYPE_COUNT);
    if (m_nextButton.click(mousePos)) setMap((m_index + 1) % MAP_TYPE_COUNT);
}

void MapSelector::draw(sf::RenderWindow& window, sf::Vector2f mousePos, bool canChange) {
    const sf::Vector2f size(200.0f, 38.0f);
    drawPanel(window, { CENTER - size / 2.0f, size }, ACCENT);

    m_shift.approach(0.0f);
    m_name.setPosition(CENTER + sf::Vector2f(m_shift.get(), 0.0f));
    window.draw(m_name);

    if (!canChange) return;
    for (Button* button : { &m_prevButton, &m_nextButton }) {
        button->update(mousePos);
        button->draw(window);
    }
}
