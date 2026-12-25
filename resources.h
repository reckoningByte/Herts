#ifndef RESOURCES_H
#define RESOURCES_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// Скін корпусу: назва для меню і картинка
struct Skin {
    std::string name;
    sf::Texture texture;
};

// Усі файли гри: шрифт, картинки, звуки.
// Завантажуються один раз на старті, а танки й меню лише посилаються на них
class Resources {
private:
    void addSkin(const std::string& name, const std::string& path);

public:
    sf::Font font;

    // Картинки
    std::vector<Skin> skins;
    sf::Texture turret;                 // вежа для Classic і Laser
    sf::Texture doubleTurret;
    sf::Texture flameTurret;
    sf::Texture bullet;
    sf::Texture doubleBullet;

    // Звуки
    sf::SoundBuffer engine;
    sf::SoundBuffer shoot;
    sf::SoundBuffer doubleShoot;
    sf::SoundBuffer laser;
    sf::SoundBuffer laserCharge;
    sf::SoundBuffer laserOn;
    sf::SoundBuffer laserOff;
    sf::SoundBuffer flameStart;
    sf::SoundBuffer flameLoop;
    sf::SoundBuffer flameStop;

    Resources();

    // Спрайти і звуки посилаються саме на цей об'єкт, тому копіювати його не можна
    Resources(const Resources&) = delete;
    Resources& operator=(const Resources&) = delete;
};

#endif // RESOURCES_H
