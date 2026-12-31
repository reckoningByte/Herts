#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include <SFML/Graphics.hpp>
#include <optional>
#include <vector>
#include "loadout.h"
#include "resources.h"
#include "ui.h"

enum class MainMenuAction {
    PLAY,
    WITH_A_FRIEND,
    ONLINE,
    EXIT
};

// Перший екран гри: назва, кнопки і два танки, що цілять один в одного
class MainMenu {
private:
    const Resources& m_resources;
    std::vector<Button> m_buttons;      // у тому ж порядку, що й MainMenuAction
    sf::FloatRect m_field;
    float m_time = 0.0f;                // секунди, відколи відкрили меню

    float entrance(float start) const;  // наскільки річ уже виїхала на місце: від 0 до 1
    void drawHint(sf::RenderWindow& window) const;
    void drawLogo(sf::RenderWindow& window) const;
    void drawTank(sf::RenderWindow& window, const Loadout& loadout, bool isLeft) const;

public:
    explicit MainMenu(const Resources& resources);

    void setField(const sf::FloatRect& field) { m_field = field; }
    void open() { m_time = 0.0f; }      // усе виїжджає на свої місця знову
    std::optional<MainMenuAction> handleClick(sf::Vector2f mousePos);
    void draw(sf::RenderWindow& window, sf::Vector2f mousePos, const Loadout& loadout);
};

#endif // MAIN_MENU_H
