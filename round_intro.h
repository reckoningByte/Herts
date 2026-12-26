#ifndef ROUND_INTRO_H
#define ROUND_INTRO_H

#include <SFML/Graphics.hpp>
#include <string>
#include "resources.h"

// Заставка перед раундом: час, табличка на ланцюгах і напис FIGHT!
// Самих танків клас не знає. Він лише каже, яку частину шляху вони вже проїхали,
// а рухає їх Game
class RoundIntro {
private:
    const Resources& m_resources;
    sf::Text m_title;                   // великий напис на табличці
    sf::Text m_subtitle;                // малий напис під ним
    sf::Text m_fightText;
    sf::Color m_borderColor;
    sf::FloatRect m_field;
    float m_time = 0.0f;                // скільки секунд триває заставка

    void drawSign(sf::RenderWindow& window);
    void drawFight(sf::RenderWindow& window);

public:
    explicit RoundIntro(const Resources& resources);

    void setField(const sf::FloatRect& field) { m_field = field; }

    void start(const std::string& title, const std::string& subtitle, bool isBoss);
    void skip();                        // одразу до бою
    void update();                      // викликати щокадру, поки йде раунд
    void draw(sf::RenderWindow& window);

    bool isActive() const;              // true, поки танками ще не можна керувати

    // Від 0 (ще не почали) до 1 (готово)
    float getDrivePart() const;
    float getTurretPart() const;
};

#endif // ROUND_INTRO_H
