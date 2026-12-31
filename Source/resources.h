#ifndef RESOURCES_H
#define RESOURCES_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <array>
#include <string>
#include <vector>
#include "loadout.h"

// Скін: колір танка. Для кожного корпусу потрібна своя картинка
struct Skin {
    sf::Color color;                                // зразок кольору для меню
    std::array<sf::Texture, HULL_COUNT> bodies;     // у тому ж порядку, що й HullType
};

// Усі файли гри: шрифт, картинки, звуки.
// Завантажуються один раз на старті, а танки й меню лише посилаються на них
class Resources {
private:
    void addSkin(sf::Color color, const std::string& turboPath, const std::string& mediumPath, const std::string& heavyPath);

public:
    sf::Font font;                      // звичайні написи
    sf::Font titleFont;                 // заголовки, кнопки й числа

    // Картинки
    std::vector<Skin> skins;
    sf::Texture turret;                 // вежа для Classic
    sf::Texture doubleTurret;
    sf::Texture flameTurret;
    sf::Texture laserTurret;
    sf::Texture freezerTurret;
    sf::Texture dualFreezerTurret;      // уся вежа для меню: щелепи розкриті
    sf::Texture dualFreezerBarrel;      // а в бою вона складається з частин: дуло,
    sf::Texture freezerJaw;             // дві щелепи
    sf::Texture freezerTube;            // і трубка, що висувається
    sf::Texture iceCrust;               // крига, що вкриває замерзлий танк
    sf::Texture armor;                  // плити спереду корпусу, носом донизу
    sf::Texture bush;
    sf::Texture bullet;
    sf::Texture doubleBullet;

    // Сталевий стиль: мапа рівнів і підлога
    sf::Texture logo;                   // назва гри в меню
    sf::Texture steelPlates;            // повторюється без шва
    sf::Texture linkFront;              // ланка ланцюга широким боком
    sf::Texture linkSide;               // і вузьким
    sf::Texture gear;
    sf::Texture levelPlate;
    sf::Texture bossPlate;
    sf::Texture brokenBossPlate;        // боса вже переможено
    sf::Texture lock;
    sf::Texture glow;
    sf::Texture coin;

    // Ливарня
    sf::Texture lava;                   // повторюється без шва
    sf::Texture vent;
    sf::Texture brokenFireBossPlate;
    sf::Texture mapArrow;               // вістрям праворуч
    sf::Texture fireBossPlate;

    // Електростанція
    sf::Texture shockPlate;
    sf::Texture electricBossPlate;
    sf::Texture brokenElectricBossPlate;

    sf::Texture chestBody;
    sf::Texture chestLid;

    // Звуки
    sf::SoundBuffer engine;
    sf::SoundBuffer shoot;
    sf::SoundBuffer doubleShoot;
    sf::SoundBuffer shotCharge;         // натяг у Charge Shot
    sf::SoundBuffer laser;
    sf::SoundBuffer laserCharge;
    sf::SoundBuffer laserOn;
    sf::SoundBuffer laserOff;
    sf::SoundBuffer flameStart;
    sf::SoundBuffer flameLoop;
    sf::SoundBuffer flameStop;
    sf::SoundBuffer freezerStart;
    sf::SoundBuffer freezerLoop;
    sf::SoundBuffer freezerStop;
    sf::SoundBuffer freezerSwitch;      // дуло перемикається на інший струмінь
    sf::SoundBuffer iceCrack;           // танк щойно замерз повністю
    sf::SoundBuffer zap;                // паркан, плита або блискавка
    sf::SoundBuffer roundEnd;           // кінець раунду, хто б не переміг
    sf::SoundBuffer matchWin;           // виграно весь матч
    sf::SoundBuffer chestOpen;
    sf::SoundBuffer uiHover;            // миша наїхала на кнопку
    sf::SoundBuffer uiClick;
    sf::SoundBuffer gate;               // ворота між меню і боєм

    Resources();

    const sf::Texture& getBody(HullType hull, std::size_t skin) const;
    const sf::Texture& getTurret(WeaponType weapon, std::size_t version = STANDARD) const;

    // Спрайти і звуки посилаються саме на цей об'єкт, тому копіювати його не можна
    Resources(const Resources&) = delete;
    Resources& operator=(const Resources&) = delete;
};

#endif // RESOURCES_H
