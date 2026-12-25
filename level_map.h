#ifndef LEVEL_MAP_H
#define LEVEL_MAP_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <optional>
#include <vector>
#include "levels.h"
#include "loadout.h"
#include "loadout_panel.h"
#include "resources.h"
#include "ui.h"

// Екран з мапою рівнів: сталеві плити, ланцюги, шестерні й панель вибору танка.
// Рівні відкриваються по черзі: пройдено m_completed перших, наступний відкритий, решта на замку
class LevelMap {
private:
    // Розпечена іскра, що падає вниз
    struct Ember {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float lifetime;                 // скільки секунд ще світиться
    };

    const Resources& m_resources;
    sf::Text m_title;
    Button m_backButton;
    LoadoutPanel m_panel;
    sf::FloatRect m_field;
    sf::Vector2f m_panelPosition;
    std::size_t m_completed;

    // Анімація
    float m_time = 0.0f;                // секунди, відколи відкрито мапу
    float m_unlockTime = 0.0f;          // скільки ще падає замок щойно відкритого рівня
    std::vector<float> m_shakes;        // скільки ще трясеться замок кожного рівня
    std::vector<Ember> m_embers;

    bool isLocked(std::size_t index) const { return index > m_completed; }
    float levelRadius(std::size_t index) const;
    sf::Vector2f levelCenter(std::size_t index) const;
    std::optional<std::size_t> levelAt(sf::Vector2f point) const;

    void updateEmbers();
    void addEmbers(sf::Vector2f position, int count);

    void drawSprite(sf::RenderWindow& window, const sf::Texture& texture, sf::Vector2f center, float scale,
        sf::Color color = sf::Color::White, sf::Angle rotation = sf::Angle::Zero) const;
    void drawGlow(sf::RenderWindow& window, sf::Vector2f center, float radius, sf::Color color) const;
    void drawBackground(sf::RenderWindow& window) const;
    void drawChain(sf::RenderWindow& window, sf::Vector2f start, sf::Vector2f end, float sag, sf::Color color) const;
    void drawPath(sf::RenderWindow& window, std::size_t index) const;
    void drawLevel(sf::RenderWindow& window, std::size_t index, bool isHovered) const;
    void drawLock(sf::RenderWindow& window, std::size_t index) const;
    void drawInfo(sf::RenderWindow& window, std::size_t index) const;
    void drawEmbers(sf::RenderWindow& window) const;

public:
    explicit LevelMap(const Resources& resources);

    void setField(const sf::FloatRect& field);

    // Викликати щокадру, поки мапа на екрані
    void update();
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout);

    // Повертає номер рівня, якщо натиснули на відкритий рівень
    std::optional<std::size_t> handleClick(sf::Vector2f mousePos, Loadout& loadout);
    bool isBackClicked(sf::Vector2f mousePos) const { return m_backButton.contains(mousePos); }

    // Записує перемогу і відкриває наступний рівень
    void completeLevel(std::size_t index);
};

#endif // LEVEL_MAP_H
