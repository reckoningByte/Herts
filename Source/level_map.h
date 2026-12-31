#ifndef LEVEL_MAP_H
#define LEVEL_MAP_H

#include <SFML/Graphics.hpp>
#include <array>
#include <cstddef>
#include <optional>
#include <vector>
#include "levels.h"
#include "loadout.h"
#include "progress.h"
#include "resources.h"
#include "ui.h"

// Екран з мапою рівнів: сталеві плити, ланцюги, шестерні, монети й кнопка до гаража.
// Рівні відкриваються по черзі: пройдено completed() перших, наступний відкритий, решта на замку.
// Розділи стоять поруч, як вагони: стрілки по боках перевозять від одного до іншого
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
    Button m_backButton;
    sf::FloatRect m_garageButton;
    sf::FloatRect m_chapterPlate;       // номер розділу
    sf::FloatRect m_field;
    int m_shownCoins;                   // число на екрані: після перемоги плавно доростає до справжнього

    std::size_t m_chapter;              // який розділ на екрані
    std::size_t m_previousChapter;      // звідки їдемо, поки триває переїзд

    // Анімація
    float m_time = 0.0f;                // секунди, відколи відкрито мапу
    bool m_isWaiting = false;           // є що показати, але гравець ще не повернувся на мапу
    float m_slideTime = 0.0f;           // скільки ще триває переїзд між розділами
    std::vector<Hover> m_levelHovers;   // підсвітка кожного рівня під мишею
    std::array<Hover, 2> m_arrowHovers; // ліва стрілка і права
    Hover m_garageHover;
    float m_gearAngle = 0.0f;           // градуси
    float m_destroyTime = 0.0f;         // скільки ще триває знищення щойно переможеного боса
    float m_unlockTime = 0.0f;          // скільки ще падає замок щойно відкритого рівня
    std::vector<float> m_shakes;        // скільки ще трясеться замок кожного рівня
    std::vector<Ember> m_embers;

    bool isLocked(std::size_t index) const { return index > completed(); }
    std::size_t completed() const { return m_progress.getCompleted(); }
    const Chapter& chapter() const { return getChapters()[m_chapter]; }
    std::size_t lastLevel() const { return chapter().first + chapter().count - 1; }
    bool isShown(std::size_t level) const { return level >= chapter().first && level <= lastLevel(); }
    bool isBroken(std::size_t index) const;     // чи лежить на місці боса сам брухт

    bool hasChapter(bool isNext) const { return isNext ? m_chapter + 1 < getChapters().size() : m_chapter > 0; }
    void slideTo(std::size_t index);
    float slideDirection() const { return m_chapter > m_previousChapter ? 1.0f : -1.0f; }
    float slidePart() const;                    // яку частку шляху вже проїхали: від 0 до 1
    sf::FloatRect arrowArea(bool isNext) const;
    float levelRadius(std::size_t index) const;
    sf::Vector2f levelCenter(std::size_t index) const;
    std::optional<std::size_t> levelAt(sf::Vector2f point) const;

    void updateHovers(sf::Vector2f mousePos);
    void updateSlide();
    void updateDestroy();
    void updateUnlock();
    void updateEmbers();
    void addEmbers(sf::Vector2f position, int count, float power = 1.0f);

    // Розділ цілком, зсунутий на offset пікселів убік
    void drawChapter(sf::RenderWindow& window, std::size_t index, float offset) const;
    void drawSeam(sf::RenderWindow& window, float x) const;
    void drawBackground(sf::RenderWindow& window, Theme theme) const;
    void drawCoils(sf::RenderWindow& window) const;
    void drawFrost(sf::RenderWindow& window) const;
    void drawPath(sf::RenderWindow& window, std::size_t index) const;
    void drawLevel(sf::RenderWindow& window, std::size_t index) const;
    void drawBoss(sf::RenderWindow& window, std::size_t index, float radius) const;
    void drawLock(sf::RenderWindow& window, std::size_t index) const;
    void drawChapterPlate(sf::RenderWindow& window) const;
    void drawArrow(sf::RenderWindow& window, bool isNext) const;
    void drawGarageButton(sf::RenderWindow& window, const Loadout& loadout) const;
    void drawBadge(sf::RenderWindow& window, std::size_t index) const;
    void drawInfo(sf::RenderWindow& window, std::size_t index) const;
    void drawEmbers(sf::RenderWindow& window) const;

public:
    LevelMap(const Resources& resources, const Progress& progress);

    void setField(const sf::FloatRect& field);

    // Викликати щокадру на будь-якому екрані: переїзд і вибух ідуть далі й без глядача
    void update();
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout);

    // Повертає номер рівня, якщо натиснули на відкритий рівень
    std::optional<std::size_t> handleClick(sf::Vector2f mousePos);
    bool isGarageClicked(sf::Vector2f mousePos) const;
    bool isBackClicked(sf::Vector2f mousePos) { return m_backButton.click(mousePos); }

    // Анімація після першої перемоги на рівні: з наступного падає замок.
    // Після боса довша: він розвалюється, мапа їде до нового розділу, і лише тоді падає замок
    void playUnlock();

    // Після бою: нові монети й сцена з босом почнуться, щойно гравець побачить мапу
    void waitForPlayer() { m_isWaiting = true; }
};

#endif // LEVEL_MAP_H
