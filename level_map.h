#ifndef LEVEL_MAP_H
#define LEVEL_MAP_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <optional>
#include <vector>
#include "levels.h"
#include "loadout.h"
#include "progress.h"
#include "resources.h"
#include "ui.h"

// Екран з мапою рівнів: сталеві плити, ланцюги, шестерні, монети й кнопка до гаража.
// Рівні відкриваються по черзі: пройдено completed() перших, наступний відкритий, решта на замку
class LevelMap {
private:
    // Розпечена іскра, що падає вниз
    struct Ember {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float lifetime;                 // скільки секунд ще світиться
    };

    const Resources& m_resources;
    const Progress& m_progress;         // лише читаємо, змінює його Game
    sf::Text m_title;
    Button m_backButton;
    sf::FloatRect m_garageButton;
    sf::FloatRect m_chapterPlate;       // номер розділу і стрілки до сусідніх
    sf::FloatRect m_field;
    int m_shownCoins;                   // число на екрані: після перемоги плавно доростає до справжнього

    std::size_t m_chapter;              // який розділ на екрані

    // Анімація
    float m_time = 0.0f;                // секунди, відколи відкрито мапу
    float m_unlockTime = 0.0f;          // скільки ще падає замок щойно відкритого рівня
    std::vector<float> m_shakes;        // скільки ще трясеться замок кожного рівня
    std::vector<Ember> m_embers;

    bool isLocked(std::size_t index) const { return index > completed(); }
    std::size_t completed() const { return m_progress.getCompleted(); }
    const Chapter& chapter() const { return getChapters()[m_chapter]; }
    std::size_t lastLevel() const { return chapter().first + chapter().count - 1; }
    bool isShown(std::size_t level) const { return level >= chapter().first && level <= lastLevel(); }
    void setChapter(std::size_t index);
    sf::FloatRect chapterArrow(bool isNext) const;
    float levelRadius(std::size_t index) const;
    sf::Vector2f levelCenter(std::size_t index) const;
    std::optional<std::size_t> levelAt(sf::Vector2f point) const;

    void updateEmbers();
    void addEmbers(sf::Vector2f position, int count);

    void drawBackground(sf::RenderWindow& window) const;
    void drawPath(sf::RenderWindow& window, std::size_t index) const;
    void drawLevel(sf::RenderWindow& window, std::size_t index, bool isHovered) const;
    void drawLock(sf::RenderWindow& window, std::size_t index) const;
    void drawChapterPlate(sf::RenderWindow& window, sf::Vector2f mousePos) const;
    void drawGarageButton(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout) const;
    void drawBadge(sf::RenderWindow& window, std::size_t index) const;
    void drawInfo(sf::RenderWindow& window, std::size_t index) const;
    void drawEmbers(sf::RenderWindow& window) const;

public:
    LevelMap(const Resources& resources, const Progress& progress);

    void setField(const sf::FloatRect& field);

    // Викликати щокадру, поки мапа на екрані
    void update();
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout);

    // Повертає номер рівня, якщо натиснули на відкритий рівень
    std::optional<std::size_t> handleClick(sf::Vector2f mousePos);
    bool isGarageClicked(sf::Vector2f mousePos) const { return m_garageButton.contains(mousePos); }
    bool isBackClicked(sf::Vector2f mousePos) const { return m_backButton.contains(mousePos); }

    // Анімація: з наступного рівня падає замок. Якщо він у новому розділі, показує той розділ
    void playUnlock();
};

#endif // LEVEL_MAP_H
