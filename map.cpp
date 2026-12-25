#include "map.h"
#include <cstdlib>

namespace {
    // Порядок такий самий, як у MapType
    const std::vector<std::string> MAP_NAMES = {
        "Cross", "Bunkers", "Pillars", "Zigzag", "Fortress", "Arena", "Forest", "Random"
    };

    sf::RectangleShape createBlock(sf::Vector2f size, sf::Vector2f position, sf::Color color) {
        sf::RectangleShape block(size);
        block.setPosition(position);
        block.setFillColor(color);
        block.setOutlineThickness(2.0f);
        block.setOutlineColor(sf::Color::White);
        return block;
    }

    // --- СТАЛЕВІ КАРТИ (перший розділ) ---
    // Усі симетричні відносно центру (400, 300), щоб жодна сторона не мала переваги.
    // Проїзди не вужчі за 105, інакше важкий танк не пройде

    struct Block {
        sf::Vector2f position;          // лівий верхній кут
        sf::Vector2f size;
    };

    BattleMap createSteelMap(const std::vector<Block>& blocks) {
        BattleMap map;
        map.isSteel = true;
        for (const auto& block : blocks) {
            map.obstacles.push_back(createBlock(block.size, block.position, sf::Color(98, 104, 112)));
        }
        return map;
    }

    BattleMap createCrossMap() {
        return createSteelMap({
            { { 370.0f, 270.0f }, { 60.0f, 60.0f } },
            { { 150.0f, 150.0f }, { 100.0f, 30.0f } },
            { { 550.0f, 150.0f }, { 100.0f, 30.0f } },
            { { 150.0f, 420.0f }, { 100.0f, 30.0f } },
            { { 550.0f, 420.0f }, { 100.0f, 30.0f } }
        });
    }

    BattleMap createBunkersMap() {
        return createSteelMap({
            { { 280.0f, 100.0f }, { 40.0f, 140.0f } },
            { { 480.0f, 360.0f }, { 40.0f, 140.0f } },
            { { 150.0f, 360.0f }, { 140.0f, 40.0f } },
            { { 510.0f, 200.0f }, { 140.0f, 40.0f } }
        });
    }

    // Вісім колон у шаховому порядку
    BattleMap createPillarsMap() {
        const sf::Vector2f size(44.0f, 44.0f);
        return createSteelMap({
            { { 200.0f, 125.0f }, size }, { { 378.0f, 125.0f }, size }, { { 556.0f, 125.0f }, size },
            { { 289.0f, 278.0f }, size }, { { 467.0f, 278.0f }, size },
            { { 200.0f, 431.0f }, size }, { { 378.0f, 431.0f }, size }, { { 556.0f, 431.0f }, size }
        });
    }

    // Три стіни сходинками: прямого шляху немає
    BattleMap createZigzagMap() {
        return createSteelMap({
            { { 200.0f, 110.0f }, { 30.0f, 170.0f } },
            { { 385.0f, 215.0f }, { 30.0f, 170.0f } },
            { { 570.0f, 320.0f }, { 30.0f, 170.0f } },
            { { 530.0f, 150.0f }, { 120.0f, 30.0f } },
            { { 150.0f, 420.0f }, { 120.0f, 30.0f } }
        });
    }

    // Чотири кути фортеці з воротами з кожного боку
    BattleMap createFortressMap() {
        return createSteelMap({
            { { 240.0f, 165.0f }, { 95.0f, 28.0f } }, { { 240.0f, 193.0f }, { 28.0f, 44.0f } },
            { { 465.0f, 165.0f }, { 95.0f, 28.0f } }, { { 532.0f, 193.0f }, { 28.0f, 44.0f } },
            { { 240.0f, 407.0f }, { 95.0f, 28.0f } }, { { 240.0f, 363.0f }, { 28.0f, 44.0f } },
            { { 465.0f, 407.0f }, { 95.0f, 28.0f } }, { { 532.0f, 363.0f }, { 28.0f, 44.0f } }
        });
    }

    // Арена боса: просторий центр і мало сховків
    BattleMap createArenaMap() {
        return createSteelMap({
            { { 290.0f, 155.0f }, { 220.0f, 30.0f } },
            { { 290.0f, 415.0f }, { 220.0f, 30.0f } },
            { { 165.0f, 265.0f }, { 34.0f, 70.0f } },
            { { 601.0f, 265.0f }, { 34.0f, 70.0f } }
        });
    }

    // Руїни і кущі. Карта симетрична відносно центру (400, 300), тому сторони рівні
    BattleMap createForestMap() {
        const sf::Color stone(105, 110, 100);
        const sf::Color wood(110, 75, 45);

        BattleMap map;
        map.groundColor = sf::Color(27, 40, 26);
        map.obstacles = {
            // Два кути зруйнованих стін навколо галявини
            createBlock({ 130.0f, 26.0f }, { 220.0f, 170.0f }, stone),
            createBlock({ 26.0f, 84.0f }, { 220.0f, 196.0f }, stone),
            createBlock({ 130.0f, 26.0f }, { 450.0f, 404.0f }, stone),
            createBlock({ 26.0f, 84.0f }, { 554.0f, 320.0f }, stone),

            // Повалені дерева
            createBlock({ 110.0f, 22.0f }, { 480.0f, 130.0f }, wood),
            createBlock({ 110.0f, 22.0f }, { 210.0f, 448.0f }, wood)
        };
        map.bushes = {
            { { 400.0f, 300.0f }, 72.0f },      // галявина посередині
            { { 110.0f, 120.0f }, 62.0f },
            { { 690.0f, 480.0f }, 62.0f },
            { { 670.0f, 200.0f }, 62.0f },
            { { 130.0f, 400.0f }, 62.0f }
        };
        return map;
    }
}

bool BattleMap::isInBush(sf::Vector2f point) const {
    // Танк має заїхати в кущ глибше, щоб його краї не стирчали
    const float margin = 28.0f;

    for (const auto& bush : bushes) {
        if ((point - bush.center).length() < bush.radius - margin) return true;
    }
    return false;
}

std::string getMapName(MapType type) {
    return MAP_NAMES[static_cast<std::size_t>(type)];
}

BattleMap createMap(MapType type) {
    if (type == MapType::RANDOM) {
        // RANDOM останній у списку, тому всі номери перед ним - справжні карти
        type = static_cast<MapType>(std::rand() % static_cast<int>(MapType::RANDOM));
    }

    switch (type) {
    case MapType::BUNKERS: return createBunkersMap();
    case MapType::PILLARS: return createPillarsMap();
    case MapType::ZIGZAG: return createZigzagMap();
    case MapType::FORTRESS: return createFortressMap();
    case MapType::ARENA: return createArenaMap();
    case MapType::FOREST: return createForestMap();
    default: return createCrossMap();
    }
}
