#include "resources.h"
#include <iostream>
#include <utility>

namespace {
    void printError(const std::string& path) {
        std::cout << "Помилка завантаження " << path << std::endl;
    }

    void loadFont(sf::Font& font, const std::string& path) {
        if (!font.openFromFile(path)) printError(path);
    }

    void loadTexture(sf::Texture& texture, const std::string& path) {
        if (!texture.loadFromFile(path)) printError(path);
    }

    void loadSound(sf::SoundBuffer& buffer, const std::string& path) {
        if (!buffer.loadFromFile(path)) printError(path);
    }
}

Resources::Resources() {
    loadFont(font, "arial.ttf");

    // Щоб додати новий скін, достатньо дописати рядок сюди
    addSkin("Default", "tank_body.png");
    addSkin("Armor 2", "tank_body2.png");

    loadTexture(turret, "tank_turret.png");
    loadTexture(doubleTurret, "dulo1.png");
    loadTexture(flameTurret, "flamethrower_turret.png");
    loadTexture(bullet, "bullet.png");
    loadTexture(doubleBullet, "bullet2.png");

    loadSound(engine, "engine.wav");
    loadSound(shoot, "shoot.wav");
    loadSound(doubleShoot, "sparky.wav");
    loadSound(laser, "laser.wav");
    loadSound(laserCharge, "laser_charge.wav");
    loadSound(laserOn, "turnon.wav");
    loadSound(laserOff, "turnout.wav");
    loadSound(flameStart, "flamethrower_start.wav");
    loadSound(flameLoop, "flamethrower_loop.wav");
    loadSound(flameStop, "flamethrower_stop.wav");
}

void Resources::addSkin(const std::string& name, const std::string& path) {
    Skin skin;
    skin.name = name;
    loadTexture(skin.texture, path);
    skins.push_back(std::move(skin));     // передаємо картинку без зайвого копіювання
}
