#include "map.h"
#include <cstdlib>

namespace {
    sf::RectangleShape createBlock(sf::Vector2f size, sf::Vector2f position, sf::Color color) {
        sf::RectangleShape block(size);
        block.setPosition(position);
        block.setFillColor(color);
        block.setOutlineThickness(2.0f);
        block.setOutlineColor(sf::Color::White);
        return block;
    }

    Obstacles createCrossMap() {
        const sf::Color gray(100, 100, 100);
        return {
            createBlock({ 60.0f, 60.0f }, { 370.0f, 270.0f }, gray),
            createBlock({ 100.0f, 30.0f }, { 150.0f, 150.0f }, gray),
            createBlock({ 100.0f, 30.0f }, { 550.0f, 150.0f }, gray),
            createBlock({ 100.0f, 30.0f }, { 150.0f, 420.0f }, gray),
            createBlock({ 100.0f, 30.0f }, { 550.0f, 420.0f }, gray)
        };
    }

    Obstacles createBunkersMap() {
        const sf::Color brown(120, 90, 60);
        return {
            createBlock({ 40.0f, 140.0f }, { 280.0f, 100.0f }, brown),
            createBlock({ 40.0f, 140.0f }, { 480.0f, 360.0f }, brown),
            createBlock({ 140.0f, 40.0f }, { 150.0f, 360.0f }, brown),
            createBlock({ 140.0f, 40.0f }, { 510.0f, 100.0f }, brown)
        };
    }
}

Obstacles createMap(MapType type) {
    if (type == MapType::RANDOM) {
        type = (std::rand() % 2 == 0) ? MapType::CROSS : MapType::BUNKERS;
    }

    if (type == MapType::BUNKERS) {
        return createBunkersMap();
    }
    return createCrossMap();
}
