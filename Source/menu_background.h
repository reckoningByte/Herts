#ifndef MENU_BACKGROUND_H
#define MENU_BACKGROUND_H

#include <SFML/Graphics.hpp>
#include <vector>
#include "resources.h"

// Живе тло меню: сталеві плити, шестерні, тепле світло знизу та іскри, що летять угору.
// Одне на всі екрани, тому між ними не "перестрибує"
class MenuBackground {
private:
    struct Spark {
        sf::Vector2f position;
        float speed;                // пікселів за секунду
        float phase;                // щоб кожна гойдалася по-своєму
        float size;
    };

    const Resources& m_resources;
    sf::FloatRect m_field;
    float m_time = 0.0f;
    std::vector<Spark> m_sparks;

    void placeSpark(Spark& spark, float y) const;

public:
    explicit MenuBackground(const Resources& resources);

    void setField(const sf::FloatRect& field);
    void update();
    void draw(sf::RenderWindow& window) const;
};

#endif // MENU_BACKGROUND_H
