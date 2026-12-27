#ifndef PROGRESS_H
#define PROGRESS_H

#include <cstddef>
#include <vector>
#include "loadout.h"

// Дуло конкретної версії: картка у скрині або вже здобута зброя
struct WeaponCard {
    WeaponType weapon;
    std::size_t version;
};

// Усе, що гравець здобув: рівні, монети, зброя. Зберігається у файлі progress.txt
// поруч із грою після кожної зміни. Щоб почати спочатку, видали цей файл
class Progress {
private:
    std::size_t m_completed = 0;            // скільки рівнів пройдено
    int m_coins;
    std::vector<bool> m_perfect;            // які рівні пройдено без жодного програного раунду
    std::vector<WeaponCard> m_chestCards;   // картки скрині, яку ще не відкрили. Порожньо - скрині немає
    std::vector<WeaponCard> m_weapons;      // зброя зі скринь

    void load();
    void save() const;
    bool hasWeapon(const WeaponCard& card) const;
    void fillChest(WeaponType bossWeapon);

public:
    Progress();

    std::size_t getCompleted() const { return m_completed; }
    int getCoins() const { return m_coins; }
    bool isPerfect(std::size_t level) const { return m_perfect[level]; }

    // Скільки монет дасть перемога на рівні. isPerfect - чи без програних раундів.
    // Кожну нагороду дають один раз, а за боса замість монет скриня
    int getReward(std::size_t level, bool isPerfect) const;

    // Записує перемогу і повертає, скільки монет вона дала
    int finishLevel(std::size_t level, bool isPerfect);

    bool hasChest() const { return !m_chestCards.empty(); }
    const std::vector<WeaponCard>& getChestCards() const { return m_chestCards; }
    WeaponCard takeCard(std::size_t index);     // забирає картку, скриня зникає
};

#endif // PROGRESS_H
