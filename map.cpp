#include "map.h"
#include <cstdlib>

namespace {
    // Порядок такий самий, як у MapType
    const std::vector<std::string> MAP_NAMES = {
        "Cross", "Bunkers", "Pillars", "Zigzag", "Fortress", "Arena", "Forest",
        "Canals", "Geysers", "Crucible", "Bridges", "Kiln", "Inferno", "Random"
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

    // --- ВОГНЯНІ КАРТИ (другий розділ) ---
    // Теж симетричні. Стіни закривають далекі постріли, а лава ділить поле:
    // об'їхати її довго, а навпростець гаряче

    BattleMap createFireMap(const std::vector<Block>& blocks, const std::vector<sf::FloatRect>& lava,
        const std::vector<Vent>& vents)
    {
        BattleMap map;
        map.isSteel = true;
        map.isFire = true;
        for (const auto& block : blocks) {
            map.obstacles.push_back(createBlock(block.size, block.position, sf::Color(92, 80, 78)));
        }
        map.lava = lava;
        map.vents = vents;
        return map;
    }

    // Два канали ділять поле навпіл, між ними широкий міст. Стовпи обабіч мосту
    // не дають прострілити карту наскрізь
    BattleMap createCanalsMap() {
        return createFireMap(
            {
                { { 215.0f, 120.0f }, { 30.0f, 150.0f } }, { { 555.0f, 330.0f }, { 30.0f, 150.0f } },
                { { 215.0f, 440.0f }, { 110.0f, 30.0f } }, { { 475.0f, 130.0f }, { 110.0f, 30.0f } },
                { { 280.0f, 265.0f }, { 28.0f, 70.0f } }, { { 492.0f, 265.0f }, { 28.0f, 70.0f } }
            },
            { { { 374.0f, 0.0f }, { 52.0f, 215.0f } }, { { 374.0f, 385.0f }, { 52.0f, 215.0f } } },
            {});
    }

    // Стіни хрестом і п'ять решіток на головних дорогах
    BattleMap createGeysersMap() {
        return createFireMap(
            {
                { { 378.0f, 105.0f }, { 44.0f, 100.0f } }, { { 378.0f, 395.0f }, { 44.0f, 100.0f } },
                { { 190.0f, 278.0f }, { 90.0f, 44.0f } }, { { 520.0f, 278.0f }, { 90.0f, 44.0f } },
                { { 70.0f, 120.0f }, { 90.0f, 28.0f } }, { { 640.0f, 452.0f }, { 90.0f, 28.0f } }
            },
            {},
            {
                { { 400.0f, 300.0f }, 0.0f },
                { { 270.0f, 165.0f }, 1.5f }, { { 530.0f, 435.0f }, 1.5f },
                { { 270.0f, 435.0f }, 3.0f }, { { 530.0f, 165.0f }, 3.0f }
            });
    }

    // Чотири басейни навколо стовпа
    BattleMap createCrucibleMap() {
        return createFireMap(
            {
                { { 368.0f, 268.0f }, { 64.0f, 64.0f } },
                { { 130.0f, 200.0f }, { 28.0f, 200.0f } }, { { 642.0f, 200.0f }, { 28.0f, 200.0f } },
                { { 330.0f, 92.0f }, { 140.0f, 26.0f } }, { { 330.0f, 482.0f }, { 140.0f, 26.0f } }
            },
            {
                { { 235.0f, 145.0f }, { 105.0f, 95.0f } }, { { 460.0f, 145.0f }, { 105.0f, 95.0f } },
                { { 235.0f, 360.0f }, { 105.0f, 95.0f } }, { { 460.0f, 360.0f }, { 105.0f, 95.0f } }
            },
            { { { 400.0f, 165.0f }, 0.0f }, { { 400.0f, 435.0f }, 2.2f } });
    }

    // Довгі канали з мостами, і на кожному мосту решітка
    BattleMap createBridgesMap() {
        return createFireMap(
            {
                { { 250.0f, 284.0f }, { 90.0f, 32.0f } }, { { 460.0f, 284.0f }, { 90.0f, 32.0f } },
                { { 385.0f, 90.0f }, { 30.0f, 62.0f } }, { { 385.0f, 448.0f }, { 30.0f, 62.0f } },
                { { 170.0f, 90.0f }, { 90.0f, 28.0f } }, { { 540.0f, 482.0f }, { 90.0f, 28.0f } }
            },
            {
                { { 110.0f, 180.0f }, { 235.0f, 44.0f } }, { { 455.0f, 180.0f }, { 235.0f, 44.0f } },
                { { 110.0f, 376.0f }, { 235.0f, 44.0f } }, { { 455.0f, 376.0f }, { 235.0f, 44.0f } }
            },
            { { { 400.0f, 202.0f }, 0.0f }, { { 400.0f, 398.0f }, 2.2f } });
    }

    // Тісна піч: короткі коридори, далеко не постріляєш
    BattleMap createKilnMap() {
        return createFireMap(
            {
                { { 250.0f, 115.0f }, { 28.0f, 175.0f } }, { { 522.0f, 310.0f }, { 28.0f, 175.0f } },
                { { 250.0f, 400.0f }, { 160.0f, 28.0f } }, { { 390.0f, 172.0f }, { 160.0f, 28.0f } },
                { { 90.0f, 230.0f }, { 28.0f, 140.0f } }, { { 682.0f, 230.0f }, { 28.0f, 140.0f } }
            },
            { { { 335.0f, 262.0f }, { 130.0f, 76.0f } } },
            {
                { { 180.0f, 165.0f }, 0.0f }, { { 620.0f, 435.0f }, 0.0f },
                { { 180.0f, 470.0f }, 2.2f }, { { 620.0f, 130.0f }, 2.2f }
            });
    }

    // Арена вогняного боса: лава по кутах, решітки зверху і знизу
    BattleMap createInfernoMap() {
        return createFireMap(
            {
                { { 280.0f, 262.0f }, { 34.0f, 76.0f } }, { { 486.0f, 262.0f }, { 34.0f, 76.0f } },
                { { 355.0f, 92.0f }, { 90.0f, 26.0f } }, { { 355.0f, 482.0f }, { 90.0f, 26.0f } }
            },
            {
                { { 130.0f, 120.0f }, { 150.0f, 52.0f } }, { { 520.0f, 120.0f }, { 150.0f, 52.0f } },
                { { 130.0f, 428.0f }, { 150.0f, 52.0f } }, { { 520.0f, 428.0f }, { 150.0f, 52.0f } }
            },
            { { { 400.0f, 175.0f }, 0.0f }, { { 400.0f, 425.0f }, 2.2f } });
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

bool BattleMap::isHot(sf::Vector2f point) const {
    for (const auto& pool : lava) {
        if (pool.contains(point)) return true;
    }
    for (const auto& vent : vents) {
        if ((point - vent.center).length() < vent.radius + 8.0f) return true;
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
    case MapType::CANALS: return createCanalsMap();
    case MapType::GEYSERS: return createGeysersMap();
    case MapType::CRUCIBLE: return createCrucibleMap();
    case MapType::BRIDGES: return createBridgesMap();
    case MapType::KILN: return createKilnMap();
    case MapType::INFERNO_ARENA: return createInfernoMap();
    default: return createCrossMap();
    }
}
