#include "resources.h"
#include <iostream>
#include <utility>

namespace {
    // Папки з файлами гри. Шляхи рахуються від папки, з якої запущено гру
    const std::string IMAGES = "Images/";
    const std::string SOUNDS = "Sounds/";
    const std::string FONTS = "Fonts/";

    void printError(const std::string& path) {
        std::cout << "Помилка завантаження " << path << std::endl;
    }

    void loadFont(sf::Font& font, const std::string& name) {
        const std::string path = FONTS + name;
        if (!font.openFromFile(path)) printError(path);
    }

    void loadTexture(sf::Texture& texture, const std::string& name) {
        const std::string path = IMAGES + name;
        if (!texture.loadFromFile(path)) printError(path);
    }

    void loadSound(sf::SoundBuffer& buffer, const std::string& name) {
        const std::string path = SOUNDS + name;
        if (!buffer.loadFromFile(path)) printError(path);
    }
}

Resources::Resources() {
    // Обидва шрифти вільні (ліцензія OFL у Fonts/fonts_license.txt), тому лежать разом із грою
    loadFont(font, "exo2.ttf");
    loadFont(titleFont, "russo_one.ttf");

    // Щоб додати новий скін, достатньо дописати рядок сюди
    addSkin(sf::Color(200, 200, 200), "tank_turbo.png", "tank_body.png", "tank_heavy.png");
    addSkin(sf::Color(134, 50, 50), "tank_turbo2.png", "tank_body2.png", "tank_heavy2.png");     // темно-червоний

    addSkin(sf::Color(82, 106, 126), "tank_turbo3.png", "tank_body3.png", "tank_heavy3.png");    // сталево-синій

    loadTexture(turret, "tank_turret.png");
    loadTexture(doubleTurret, "dulo1.png");
    loadTexture(flameTurret, "flamethrower_turret.png");
    loadTexture(laserTurret, "laser_turret.png");
    loadTexture(freezerTurret, "freezer_turret.png");
    loadTexture(dualFreezerTurret, "freezer_dual_turret.png");
    loadTexture(dualFreezerBarrel, "freezer_dual_barrel.png");
    loadTexture(freezerJaw, "freezer_jaw.png");
    loadTexture(freezerTube, "freezer_tube.png");
    for (sf::Texture* texture : { &dualFreezerTurret, &dualFreezerBarrel, &freezerJaw, &freezerTube }) {
        texture->setSmooth(true);       // щелепи повертаються, без згладжування були б сходинки
    }
    loadTexture(iceCrust, "ice_crust.png");
    iceCrust.setSmooth(true);
    loadTexture(armor, "tank_armor.png");
    armor.setSmooth(true);
    loadTexture(bush, "bush.png");
    loadTexture(bullet, "bullet.png");
    loadTexture(doubleBullet, "bullet2.png");

    loadTexture(logo, "logo.png");
    loadTexture(steelPlates, "map_steel.png");
    steelPlates.setRepeated(true);      // за краєм картинки починається вона ж
    loadTexture(linkFront, "map_link1.png");
    loadTexture(linkSide, "map_link2.png");
    loadTexture(gear, "map_gear.png");
    loadTexture(levelPlate, "map_node.png");
    loadTexture(bossPlate, "map_boss.png");
    loadTexture(brokenBossPlate, "map_boss_broken.png");
    loadTexture(mapArrow, "map_arrow.png");
    loadTexture(lock, "map_lock.png");
    loadTexture(glow, "map_glow.png");
    loadTexture(coin, "coin.png");
    loadTexture(lava, "lava.png");
    lava.setRepeated(true);
    loadTexture(vent, "vent.png");
    loadTexture(fireBossPlate, "boss_fire.png");
    loadTexture(brokenFireBossPlate, "boss_fire_broken.png");
    loadTexture(shockPlate, "shock_plate.png");
    loadTexture(electricBossPlate, "boss_electric.png");
    loadTexture(brokenElectricBossPlate, "boss_electric_broken.png");
    loadTexture(chestBody, "chest_body.png");
    loadTexture(chestLid, "chest_lid.png");

    // Картинки мапи малюються зменшеними й повернутими, згладжування прибирає сходинки
    for (sf::Texture* texture : { &logo, &linkFront, &linkSide, &gear, &levelPlate, &bossPlate, &lock, &glow,
        &coin, &chestBody, &chestLid, &vent, &fireBossPlate,
        &brokenBossPlate, &brokenFireBossPlate, &mapArrow,
        &shockPlate, &electricBossPlate, &brokenElectricBossPlate }) {
        texture->setSmooth(true);
    }

    loadSound(engine, "engine.wav");
    loadSound(shoot, "shoot.wav");
    loadSound(doubleShoot, "sparky.wav");
    loadSound(shotCharge, "shot_charge.wav");
    loadSound(laser, "laser.wav");
    loadSound(laserCharge, "laser_charge.wav");
    loadSound(laserOn, "turnon.wav");
    loadSound(laserOff, "turnout.wav");
    loadSound(flameStart, "flamethrower_start.wav");
    loadSound(flameLoop, "flamethrower_loop.wav");
    loadSound(flameStop, "flamethrower_stop.wav");
    loadSound(freezerStart, "freezer_start.wav");
    loadSound(freezerLoop, "freezer_loop.wav");
    loadSound(freezerStop, "freezer_stop.wav");
    loadSound(freezerSwitch, "freezer_switch.wav");
    loadSound(iceCrack, "ice_crack.wav");
    loadSound(zap, "zap.wav");
    loadSound(roundEnd, "round_end.wav");
    loadSound(matchWin, "match_win.wav");
    loadSound(chestOpen, "chest_open.wav");
    loadSound(uiHover, "ui_hover.wav");
    loadSound(uiClick, "ui_click.wav");
    loadSound(gate, "gate.wav");
}

void Resources::addSkin(sf::Color color, const std::string& turboPath, const std::string& mediumPath, const std::string& heavyPath) {
    Skin skin;
    skin.color = color;
    loadTexture(skin.bodies[static_cast<std::size_t>(HullType::TURBO)], turboPath);
    loadTexture(skin.bodies[static_cast<std::size_t>(HullType::MEDIUM)], mediumPath);
    loadTexture(skin.bodies[static_cast<std::size_t>(HullType::HEAVY)], heavyPath);
    skins.push_back(std::move(skin));     // передаємо картинки без зайвого копіювання
}

const sf::Texture& Resources::getBody(HullType hull, std::size_t skin) const {
    return skins[skin].bodies[static_cast<std::size_t>(hull)];
}

const sf::Texture& Resources::getTurret(WeaponType weapon, std::size_t version) const {
    switch (weapon) {
    case WeaponType::DOUBLE: return doubleTurret;
    case WeaponType::FLAMETHROWER: return flameTurret;
    case WeaponType::LASER: return laserTurret;
    case WeaponType::FREEZER: return version == DUAL_JET ? dualFreezerTurret : freezerTurret;
    default: return turret;
    }
}
