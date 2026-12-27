#ifndef LOADOUT_H
#define LOADOUT_H

#include <cstddef>
#include <string>
#include <vector>

// Чим танк стріляє
enum class WeaponType {
    CLASSIC,
    DOUBLE,
    FLAMETHROWER,
    LASER
};

// Версії дула. Нульова - стартова, решта сильніші за неї, але рівні між собою
inline constexpr std::size_t STANDARD = 0;
// Просте дуло:
inline constexpr std::size_t BURST = 1;            // три кулі одна за одною
inline constexpr std::size_t AUTO = 2;             // автомат: стріляє, поки тримаєш кнопку
// Подвійне дуло:
inline constexpr std::size_t CHARGE_SHOT = 1;      // що довше тримаєш кнопку, то швидші кулі
inline constexpr std::size_t EMP = 2;              // влучили обидві кулі - ворог без нітро і повільний
inline constexpr std::size_t TESLA = 3;            // між кулями тягнеться блискавка. Поки вимкнена в loadout.cpp
// Вогнемет:
inline constexpr std::size_t RED_HOT = 1;          // дуло довго лишається розжареним
inline constexpr std::size_t AFTERBURN = 2;        // ворог ще кілька секунд горить сам
inline constexpr std::size_t INFERNO = 3;          // обидва ефекти разом. Лише для боса, у гаражі немає

// На чому танк їздить
enum class HullType {
    TURBO,
    MEDIUM,
    HEAVY
};

inline constexpr std::size_t HULL_COUNT = 3;

// Характеристики корпусу. Щоб змінити баланс, правимо числа в loadout.cpp
struct HullStats {
    std::string name;
    float speed;            // пікселів за кадр
    float rotationSpeed;    // градусів за кадр
    float maxHp;
    float maxNitro;
    float turretScale;      // масштаб вежі: на більшому корпусі вона більша
};

// Номери скінів у Resources::skins
inline constexpr std::size_t GRAY_SKIN = 0;        // боти
inline constexpr std::size_t GREEN_SKIN = 1;
inline constexpr std::size_t BLUE_SKIN = 2;        // гравець

// Усе, що гравець вибирає перед боєм
struct Loadout {
    WeaponType weapon = WeaponType::CLASSIC;
    HullType hull = HullType::MEDIUM;
    std::size_t skin = BLUE_SKIN;
    std::size_t version = STANDARD;     // версія дула
};

const HullStats& getHullStats(HullType type);
std::string getWeaponName(WeaponType type);

// Назви всіх версій дула по порядку. Скільки назв, стільки й версій
const std::vector<std::string>& getWeaponVersions(WeaponType type);

// Повна назва, наприклад "Red Hot Flamethrower"
std::string getFullWeaponName(WeaponType type, std::size_t version);

// Опис для картки, кожен елемент - окремий рядок
std::vector<std::string> getWeaponDescription(WeaponType type, std::size_t version);

#endif // LOADOUT_H
