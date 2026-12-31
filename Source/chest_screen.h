#ifndef CHEST_SCREEN_H
#define CHEST_SCREEN_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <cstddef>
#include <optional>
#include <vector>
#include "progress.h"
#include "resources.h"
#include "ui.h"

// Екран скрині після боса: клік відкриває її, вилітають три картки, гравець бере одну
class ChestScreen {
private:
    const Resources& m_resources;
    sf::Text m_title;
    sf::Text m_hint;
    Button m_takeButton;
    sf::Sound m_openSound;
    sf::FloatRect m_field;

    std::vector<WeaponCard> m_cards;
    std::vector<Hover> m_cardHovers;    // підсвітка кожної картки
    std::optional<std::size_t> m_selected;
    bool m_isOpen = false;
    float m_time = 0.0f;                // секунди від появи екрана, а після кліку - від відкриття

    sf::Vector2f chestCenter() const;
    sf::Vector2f cardCenter(std::size_t index) const;
    float cardPart(std::size_t index) const;    // наскільки картка вже вилетіла: від 0 до 1
    bool areCardsReady() const;

    void drawChest(sf::RenderWindow& window) const;
    void drawCard(sf::RenderWindow& window, std::size_t index) const;

public:
    explicit ChestScreen(const Resources& resources);

    void setField(const sf::FloatRect& field);
    void start(const std::vector<WeaponCard>& cards);
    void update();
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos);

    // Повертає номер картки, коли гравець її забрав
    std::optional<std::size_t> handleClick(sf::Vector2f mousePos);
};

#endif // CHEST_SCREEN_H
