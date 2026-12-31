#ifndef MAP_SELECTOR_H
#define MAP_SELECTOR_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include "resources.h"
#include "ui.h"

// Вибір карти: назва, а з боків стрілки. Спільний для гри з другом удома й через мережу
class MapSelector {
private:
    Button m_prevButton;
    Button m_nextButton;
    sf::Text m_name;
    std::size_t m_index = 0;
    Smooth m_shift;             // нова назва приїжджає збоку

public:
    explicit MapSelector(const Resources& resources);

    void setMap(std::size_t index);
    std::size_t getMap() const { return m_index; }
    void handleClick(sf::Vector2f mousePos);
    // canChange = false ховає стрілки: карту вибирає хтось інший
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, bool canChange = true);
};

#endif // MAP_SELECTOR_H
