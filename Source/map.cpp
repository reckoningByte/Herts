#include "map.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
    // Порядок такий самий, як у MapType
    const std::vector<std::string> MAP_NAMES = {
        "Cross", "Bunkers", "Pillars", "Zigzag", "Fortress", "Arena", "Forest",
        "Canals", "Geysers", "Crucible", "Bridges", "Kiln", "Inferno",
        "Substation", "Relays", "Generators", "Switchyard", "Turbines", "Overload",
        "Icebox", "Pipeline", "Warehouse", "Frost Gate", "Glacier", "Random"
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

    // sideBlocks - перешкоди біля лівого краю, щоб у кутку не можна було відсидітися.
    // Правий край дістає такі самі, повернуті навколо центру (400, 300)
    BattleMap createFireMap(const std::vector<Block>& blocks, const std::vector<sf::FloatRect>& lava,
        const std::vector<Vent>& vents, const std::vector<Block>& sideBlocks)
    {
        const sf::Color stone(92, 80, 78);
        BattleMap map;
        map.isSteel = true;
        map.theme = Theme::FIRE;
        for (const auto& block : blocks) {
            map.obstacles.push_back(createBlock(block.size, block.position, stone));
        }
        for (const auto& block : sideBlocks) {
            sf::Vector2f opposite = sf::Vector2f(800.0f, 600.0f) - block.position - block.size;
            map.obstacles.push_back(createBlock(block.size, block.position, stone));
            map.obstacles.push_back(createBlock(block.size, opposite, stone));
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
            {},
            { { { 40.0f, 110.0f }, { 30.0f, 120.0f } }, { { -20.0f, 430.0f }, { 120.0f, 30.0f } } });
    }

    // Стіни хрестом і п'ять решіток на головних дорогах
    BattleMap createGeysersMap() {
        return createFireMap(
            {
                { { 378.0f, 105.0f }, { 44.0f, 100.0f } }, { { 378.0f, 395.0f }, { 44.0f, 100.0f } },
                { { 190.0f, 278.0f }, { 90.0f, 44.0f } }, { { 520.0f, 278.0f }, { 90.0f, 44.0f } },
                { { 20.0f, 120.0f }, { 90.0f, 28.0f } }, { { 690.0f, 452.0f }, { 90.0f, 28.0f } }
            },
            {},
            {
                { { 400.0f, 300.0f }, 0.0f },
                { { 270.0f, 165.0f }, 1.5f }, { { 530.0f, 435.0f }, 1.5f },
                { { 270.0f, 435.0f }, 3.0f }, { { 530.0f, 165.0f }, 3.0f }
            },
            { { { 20.0f, 385.0f }, { 30.0f, 110.0f } } });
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
            { { { 400.0f, 165.0f }, 0.0f }, { { 400.0f, 435.0f }, 2.2f } },
            { { { -10.0f, 110.0f }, { 30.0f, 95.0f } }, { { -10.0f, 395.0f }, { 30.0f, 95.0f } } });
    }

    // Довгі канали з мостами, і на кожному мосту решітка
    BattleMap createBridgesMap() {
        return createFireMap(
            {
                { { 250.0f, 284.0f }, { 90.0f, 32.0f } }, { { 460.0f, 284.0f }, { 90.0f, 32.0f } },
                { { 330.0f, 110.0f }, { 140.0f, 30.0f } }, { { 330.0f, 460.0f }, { 140.0f, 30.0f } },
                { { 170.0f, 90.0f }, { 90.0f, 28.0f } }, { { 540.0f, 482.0f }, { 90.0f, 28.0f } }
            },
            {
                { { 110.0f, 180.0f }, { 235.0f, 44.0f } }, { { 455.0f, 180.0f }, { 235.0f, 44.0f } },
                { { 110.0f, 376.0f }, { 235.0f, 44.0f } }, { { 455.0f, 376.0f }, { 235.0f, 44.0f } }
            },
            { { { 400.0f, 202.0f }, 0.0f }, { { 400.0f, 398.0f }, 2.2f } },
            { { { 20.0f, 110.0f }, { 30.0f, 110.0f } }, { { -15.0f, 440.0f }, { 115.0f, 30.0f } } });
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
            },
            { { { -22.0f, 115.0f }, { 40.0f, 40.0f } }, { { -22.0f, 445.0f }, { 40.0f, 40.0f } } });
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
            { { { 400.0f, 175.0f }, 0.0f }, { { 400.0f, 425.0f }, 2.2f } },
            { { { 20.0f, 115.0f }, { 30.0f, 110.0f } }, { { 20.0f, 375.0f }, { 30.0f, 110.0f } } });
    }

    // --- ЕЛЕКТРИЧНІ КАРТИ (третій розділ) ---
    // Паркани то перекривають дорогу і кулі, то вимикаються. Плити на головних дорогах сповільнюють

    ShockPlate createPlate(sf::Vector2f center, float delay, float size = 90.0f) {
        return { { center - sf::Vector2f(size, size) / 2.0f, { size, size } }, delay };
    }

    BattleMap createElectricMap(const std::vector<Block>& blocks, const std::vector<Fence>& fences,
        const std::vector<ShockPlate>& plates)
    {
        BattleMap map;
        map.isSteel = true;
        map.theme = Theme::ELECTRIC;
        for (const auto& block : blocks) {
            map.obstacles.push_back(createBlock(block.size, block.position, sf::Color(76, 90, 106)));
        }
        map.fences = fences;
        map.plates = plates;
        return map;
    }

    // Стіна з двох парканів посередині. Вмикаються по черзі, тож один проїзд завжди вільний
    BattleMap createSubstationMap() {
        return createElectricMap(
            {
                { { 372.0f, 258.0f }, { 56.0f, 84.0f } },
                { { 200.0f, 140.0f }, { 110.0f, 30.0f } }, { { 490.0f, 430.0f }, { 110.0f, 30.0f } },
                { { 180.0f, 330.0f }, { 30.0f, 120.0f } }, { { 590.0f, 150.0f }, { 30.0f, 120.0f } }
            },
            {
                { { 400.0f, 40.0f }, { 400.0f, 250.0f }, 0.0f },
                { { 400.0f, 350.0f }, { 400.0f, 560.0f }, 2.7f }
            },
            {});
    }

    // Плити на всіх перехрестях
    BattleMap createRelaysMap() {
        return createElectricMap(
            {
                { { 378.0f, 100.0f }, { 44.0f, 95.0f } }, { { 378.0f, 405.0f }, { 44.0f, 95.0f } },
                { { 190.0f, 282.0f }, { 100.0f, 36.0f } }, { { 510.0f, 282.0f }, { 100.0f, 36.0f } },
                { { 60.0f, 140.0f }, { 30.0f, 110.0f } }, { { 710.0f, 350.0f }, { 30.0f, 110.0f } }
            },
            {},
            {
                createPlate({ 400.0f, 300.0f }, 0.0f),
                createPlate({ 265.0f, 175.0f }, 1.7f), createPlate({ 535.0f, 425.0f }, 1.7f),
                createPlate({ 265.0f, 425.0f }, 3.3f), createPlate({ 535.0f, 175.0f }, 3.3f)
            });
    }

    // Чотири генератори, між ними паркани, а в центрі плита
    BattleMap createGeneratorsMap() {
        const sf::Vector2f size(72.0f, 72.0f);
        return createElectricMap(
            {
                { { 220.0f, 135.0f }, size }, { { 508.0f, 135.0f }, size },
                { { 220.0f, 393.0f }, size }, { { 508.0f, 393.0f }, size },
                { { 60.0f, 240.0f }, { 28.0f, 120.0f } }, { { 712.0f, 240.0f }, { 28.0f, 120.0f } }
            },
            {
                { { 300.0f, 171.0f }, { 500.0f, 171.0f }, 0.0f }, { { 300.0f, 429.0f }, { 500.0f, 429.0f }, 0.0f },
                { { 256.0f, 215.0f }, { 256.0f, 385.0f }, 2.7f }, { { 544.0f, 215.0f }, { 544.0f, 385.0f }, 2.7f }
            },
            { createPlate({ 400.0f, 300.0f }, 1.0f, 104.0f) });
    }

    // Два довгі паркани сходинками
    BattleMap createSwitchyardMap() {
        return createElectricMap(
            {
                { { 250.0f, 310.0f }, { 34.0f, 150.0f } }, { { 516.0f, 140.0f }, { 34.0f, 150.0f } },
                { { 340.0f, 284.0f }, { 120.0f, 32.0f } },
                { { 90.0f, 130.0f }, { 100.0f, 30.0f } }, { { 610.0f, 440.0f }, { 100.0f, 30.0f } }
            },
            {
                { { 267.0f, 60.0f }, { 267.0f, 295.0f }, 0.0f }, { { 533.0f, 305.0f }, { 533.0f, 540.0f }, 2.7f }
            },
            {
                createPlate({ 400.0f, 170.0f }, 0.0f), createPlate({ 400.0f, 430.0f }, 2.5f),
                createPlate({ 140.0f, 300.0f }, 1.2f), createPlate({ 660.0f, 300.0f }, 1.2f)
            });
    }

    // Довгі турбіни, а між ними коридор із парканом
    BattleMap createTurbinesMap() {
        return createElectricMap(
            {
                { { 190.0f, 135.0f }, { 190.0f, 38.0f } }, { { 420.0f, 427.0f }, { 190.0f, 38.0f } },
                { { 130.0f, 290.0f }, { 34.0f, 120.0f } }, { { 636.0f, 190.0f }, { 34.0f, 120.0f } }
            },
            {
                { { 400.0f, 185.0f }, { 400.0f, 415.0f }, 0.0f },
                { { 500.0f, 30.0f }, { 500.0f, 170.0f }, 2.7f }, { { 300.0f, 430.0f }, { 300.0f, 570.0f }, 2.7f }
            },
            { createPlate({ 270.0f, 300.0f }, 0.8f, 100.0f), createPlate({ 530.0f, 300.0f }, 3.3f, 100.0f) });
    }

    // Арена боса. Плит лише три: на них він заряджається, а гравець може їх стерегти
    BattleMap createOverloadMap() {
        return createElectricMap(
            {
                { { 270.0f, 110.0f }, { 140.0f, 30.0f } }, { { 390.0f, 460.0f }, { 140.0f, 30.0f } },
                { { 140.0f, 215.0f }, { 30.0f, 130.0f } }, { { 630.0f, 255.0f }, { 30.0f, 130.0f } },
                { { 300.0f, 205.0f }, { 30.0f, 120.0f } }, { { 470.0f, 275.0f }, { 30.0f, 120.0f } }
            },
            {},
            {
                createPlate({ 400.0f, 300.0f }, 0.0f, 116.0f),
                createPlate({ 250.0f, 420.0f }, 2.5f, 110.0f), createPlate({ 550.0f, 180.0f }, 2.5f, 110.0f)
            });
    }

    // --- КАРТИ ХОЛОДИЛЬНИКА (четвертий розділ) ---
    // Багато укриттів по всьому полю: від холодного струменя рятує лише стіна

    BattleMap createIceMap(const std::vector<Block>& blocks) {
        BattleMap map;
        map.isSteel = true;
        map.theme = Theme::ICE;
        for (const auto& block : blocks) {
            map.obstacles.push_back(createBlock(block.size, block.position, sf::Color(112, 146, 172)));
        }
        return map;
    }

    // Кімната з чотирма входами по кутах
    BattleMap createIceboxMap() {
        return createIceMap({
            { { 300.0f, 170.0f }, { 200.0f, 30.0f } }, { { 300.0f, 400.0f }, { 200.0f, 30.0f } },
            { { 170.0f, 245.0f }, { 30.0f, 110.0f } }, { { 600.0f, 245.0f }, { 30.0f, 110.0f } },
            { { 20.0f, 100.0f }, { 40.0f, 100.0f } }, { { 740.0f, 400.0f }, { 40.0f, 100.0f } }
        });
    }

    // Довгі труби сходинками
    BattleMap createPipelineMap() {
        return createIceMap({
            { { 180.0f, 150.0f }, { 240.0f, 28.0f } }, { { 380.0f, 422.0f }, { 240.0f, 28.0f } },
            { { 300.0f, 290.0f }, { 28.0f, 120.0f } }, { { 472.0f, 190.0f }, { 28.0f, 120.0f } },
            { { 70.0f, 330.0f }, { 28.0f, 120.0f } }, { { 702.0f, 150.0f }, { 28.0f, 120.0f } }
        });
    }

    // Склад: два ряди ящиків
    BattleMap createWarehouseMap() {
        const sf::Vector2f crate(70.0f, 70.0f);
        return createIceMap({
            { { 170.0f, 112.0f }, crate }, { { 365.0f, 112.0f }, crate }, { { 560.0f, 112.0f }, crate },
            { { 170.0f, 418.0f }, crate }, { { 365.0f, 418.0f }, crate }, { { 560.0f, 418.0f }, crate },
            { { 257.0f, 285.0f }, { 90.0f, 30.0f } }, { { 453.0f, 285.0f }, { 90.0f, 30.0f } },
            { { 40.0f, 250.0f }, { 30.0f, 100.0f } }, { { 730.0f, 250.0f }, { 30.0f, 100.0f } }
        });
    }

    // Стіна з проїздом посередині
    BattleMap createFrostGateMap() {
        return createIceMap({
            { { 385.0f, 60.0f }, { 30.0f, 165.0f } }, { { 385.0f, 375.0f }, { 30.0f, 165.0f } },
            { { 160.0f, 200.0f }, { 110.0f, 30.0f } }, { { 530.0f, 370.0f }, { 110.0f, 30.0f } },
            { { 200.0f, 400.0f }, { 30.0f, 110.0f } }, { { 570.0f, 90.0f }, { 30.0f, 110.0f } },
            { { 40.0f, 320.0f }, { 90.0f, 30.0f } }, { { 670.0f, 250.0f }, { 90.0f, 30.0f } }
        });
    }

    // Брила в центрі, а навколо уламки
    BattleMap createGlacierMap() {
        return createIceMap({
            { { 360.0f, 260.0f }, { 80.0f, 80.0f } },
            { { 250.0f, 118.0f }, { 130.0f, 30.0f } }, { { 420.0f, 452.0f }, { 130.0f, 30.0f } },
            { { 560.0f, 150.0f }, { 30.0f, 130.0f } }, { { 210.0f, 320.0f }, { 30.0f, 130.0f } },
            { { 90.0f, 140.0f }, { 30.0f, 120.0f } }, { { 680.0f, 340.0f }, { 30.0f, 120.0f } }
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

bool BattleMap::isHot(sf::Vector2f point) const {
    for (const auto& pool : lava) {
        if (pool.contains(point)) return true;
    }
    for (const auto& vent : vents) {
        if ((point - vent.center).length() < vent.radius + 8.0f) return true;
    }
    return false;
}

bool BattleMap::willShock(const sf::FloatRect& body, float seconds) const {
    // Паркан ранить, якщо торкнутися його корпусом, а плита - лише коли на ній центр танка
    bool isFenceHit = std::any_of(fences.begin(), fences.end(), [&](const Fence& fence) {
        return fence.timer.isLiveAfter(seconds) && fence.getBounds().findIntersection(body).has_value();
    });
    return isFenceHit || std::any_of(plates.begin(), plates.end(), [&](const ShockPlate& plate) {
        return plate.timer.isLiveAfter(seconds) && plate.area.contains(body.getCenter());
    });
}

sf::FloatRect Fence::getBounds() const {
    const float width = 8.0f;
    sf::Vector2f corner(std::min(start.x, end.x), std::min(start.y, end.y));
    sf::Vector2f size(std::abs(end.x - start.x), std::abs(end.y - start.y));
    return { corner - sf::Vector2f(width, width) / 2.0f, size + sf::Vector2f(width, width) };
}

bool BattleMap::isInLiveFence(sf::Vector2f point) const {
    return std::any_of(fences.begin(), fences.end(), [&](const Fence& fence) {
        return fence.state == ElectricState::ON && fence.getBounds().contains(point);
    });
}

bool BattleMap::isOnLivePlate(sf::Vector2f point) const {
    return std::any_of(plates.begin(), plates.end(), [&](const ShockPlate& plate) {
        return plate.state == ElectricState::ON && plate.area.contains(point);
    });
}

std::size_t BattleMap::countLive() const {
    auto isLive = [](const auto& item) { return item.state == ElectricState::ON; };
    return static_cast<std::size_t>(std::count_if(fences.begin(), fences.end(), isLive)
        + std::count_if(plates.begin(), plates.end(), isLive));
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
    case MapType::SUBSTATION: return createSubstationMap();
    case MapType::RELAYS: return createRelaysMap();
    case MapType::GENERATORS: return createGeneratorsMap();
    case MapType::SWITCHYARD: return createSwitchyardMap();
    case MapType::TURBINES: return createTurbinesMap();
    case MapType::OVERLOAD: return createOverloadMap();
    case MapType::ICEBOX: return createIceboxMap();
    case MapType::PIPELINE: return createPipelineMap();
    case MapType::WAREHOUSE: return createWarehouseMap();
    case MapType::FROST_GATE: return createFrostGateMap();
    case MapType::GLACIER: return createGlacierMap();
    default: return createCrossMap();
    }
}
