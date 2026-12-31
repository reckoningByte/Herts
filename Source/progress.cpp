#include "progress.h"
#include "levels.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>

namespace {
    const char* const FILE_NAME = "progress.txt";

    const int START_COINS = 100;
    const int WIN_COINS = 100;
    const int PERFECT_COINS = 50;           // додатково, якщо не програно жодного раунду
    const std::size_t CHEST_SIZE = 3;       // скільки карток у скрині

    // У файлі картка - два числа: дуло і версія
    void writeCards(std::ostream& file, const std::string& name, const std::vector<WeaponCard>& cards) {
        file << name;
        for (const auto& card : cards) {
            file << ' ' << static_cast<int>(card.weapon) << ' ' << card.version;
        }
        file << '\n';
    }

    std::vector<WeaponCard> readCards(std::istream& line) {
        std::vector<WeaponCard> cards;
        int weapon = 0;
        std::size_t version = 0;
        while (line >> weapon >> version) {
            // Файл могли змінити руками, тому дуло, якого не існує, пропускаємо
            if (weapon < 0 || weapon >= static_cast<int>(ALL_WEAPONS.size())) continue;
            auto type = static_cast<WeaponType>(weapon);
            if (hasWeaponVersion(type, version)) cards.push_back({ type, version });
        }
        return cards;
    }
}

Progress::Progress()
    : m_coins(START_COINS), m_perfect(getLevels().size(), false)
{
    load();
}

// Кожен рядок файлу - назва і значення, наприклад "coins 250"
void Progress::load() {
    std::ifstream file(FILE_NAME);
    std::string text;

    while (std::getline(file, text)) {
        std::istringstream line(text);
        std::string name;
        if (!(line >> name)) continue;

        if (name == "completed") {
            line >> m_completed;
        }
        else if (name == "coins") {
            line >> m_coins;
        }
        else if (name == "perfect") {
            std::size_t level = 0;
            while (line >> level) {
                if (level < m_perfect.size()) m_perfect[level] = true;
            }
        }
        else if (name == "chest") {
            m_chestCards = readCards(line);
        }
        else if (name == "weapons") {
            m_weapons = readCards(line);
        }
        else if (std::isdigit(static_cast<unsigned char>(name[0]))) {
            // Старий формат: у файлі лише число пройдених рівнів. Даємо за них усе, що належить
            file.close();       // finishLevel зараз запише в цей файл новий формат
            std::size_t levels = std::min<std::size_t>(std::strtoul(name.c_str(), nullptr, 10), getLevels().size());
            for (std::size_t i = 0; i < levels; ++i) {
                finishLevel(i, false);
            }
            break;
        }
    }

    m_completed = std::min(m_completed, getLevels().size());
    m_coins = std::max(m_coins, 0);
}

void Progress::save() const {
    std::ofstream file(FILE_NAME);      // старий вміст файлу стирається
    file << "completed " << m_completed << '\n';
    file << "coins " << m_coins << '\n';

    file << "perfect";
    for (std::size_t i = 0; i < m_perfect.size(); ++i) {
        if (m_perfect[i]) file << ' ' << i;
    }
    file << '\n';

    writeCards(file, "chest", m_chestCards);
    writeCards(file, "weapons", m_weapons);

    if (!file) {
        std::cout << "Помилка збереження " << FILE_NAME << std::endl;
    }
}

int Progress::getReward(std::size_t level, bool isPerfect) const {
    if (getLevels()[level].isBoss) return 0;

    int coins = 0;
    if (level >= m_completed) coins += WIN_COINS;               // ще не пройдений
    if (isPerfect && !m_perfect[level]) coins += PERFECT_COINS;
    return coins;
}

int Progress::finishLevel(std::size_t level, bool isPerfect) {
    int reward = getReward(level, isPerfect);
    m_coins += reward;
    if (isPerfect) m_perfect[level] = true;

    if (level == m_completed) {
        m_completed++;
        if (getLevels()[level].isBoss) fillChest(getLevels()[level].botLoadout);
    }

    save();
    return reward;
}

bool Progress::hasWeapon(const WeaponCard& card) const {
    return std::any_of(m_weapons.begin(), m_weapons.end(), [&card](const WeaponCard& owned) {
        return owned.weapon == card.weapon && owned.version == card.version;
    });
}

// Три випадкові картки, яких гравець ще не має. Одна з них завжди для дула боса.
// Їх одразу записують у файл, тому перезапуск гри інших карток не дасть
void Progress::fillChest(const Loadout& boss) {
    std::vector<WeaponCard> cards;
    for (WeaponType type : ALL_WEAPONS) {
        // Стартову версію не кладемо, хіба що інших у дула ще немає
        std::size_t count = getWeaponVersions(type).size();
        // Лазер і фрізер надто особливі, щоб випадати з будь-якої скрині: лише від боса, який ними воює
        bool isSpecial = type == WeaponType::LASER || type == WeaponType::FREEZER;
        if (isSpecial && type != boss.weapon) continue;
        for (std::size_t version = (count > 1) ? 1 : 0; version < count; ++version) {
            if (!hasWeaponVersion(type, version)) continue;
            WeaponCard card{ type, version };
            if (!hasWeapon(card)) cards.push_back(card);
        }
    }

    // Перемішуємо: кожен елемент міняємо місцями з випадковим із тих, що перед ним
    auto shuffle = [](std::vector<WeaponCard>& list) {
        for (std::size_t i = list.size(); i > 1; --i) {
            std::swap(list[i - 1], list[static_cast<std::size_t>(std::rand()) % i]);
        }
    };
    shuffle(cards);
    // Дуло боса наперед, а порядок решти не змінюється. Найперша - точнісінько його версія
    auto others = std::stable_partition(cards.begin(), cards.end(), [&boss](const WeaponCard& card) {
        return card.weapon == boss.weapon;
    });
    std::stable_partition(cards.begin(), others, [&boss](const WeaponCard& card) {
        return card.version == boss.version;
    });

    // Спершу беремо картки для різних дул, а якщо їх забракне, то будь-які
    m_chestCards.clear();
    for (bool allowSameWeapon : { false, true }) {
        for (const auto& card : cards) {
            if (m_chestCards.size() == CHEST_SIZE) break;

            bool isRepeated = std::any_of(m_chestCards.begin(), m_chestCards.end(), [&](const WeaponCard& taken) {
                return taken.weapon == card.weapon && (!allowSameWeapon || taken.version == card.version);
            });
            if (!isRepeated) m_chestCards.push_back(card);
        }
    }
    shuffle(m_chestCards);      // щоб картка боса не завжди була першою
}

WeaponCard Progress::takeCard(std::size_t index) {
    WeaponCard card = m_chestCards[index];
    m_weapons.push_back(card);
    m_chestCards.clear();
    save();
    return card;
}
