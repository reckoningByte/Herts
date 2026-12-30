#ifndef ONLINE_BATTLE_H
#define ONLINE_BATTLE_H

#include <cstdint>
#include <deque>
#include <optional>
#include "net_messages.h"

// Кнопки друга на комп'ютері господаря. Мережа приносить їх нерівно: то жодних, то одразу кілька.
// Тому вони стоять у черзі, і кожен кадр бою забирає одні
class RemoteInput {
private:
    std::deque<InputMessage> m_queue;
    InputMessage m_last;                // якщо свіжих немає, друг, мабуть, досі тисне те саме

public:
    void reset();                       // новий раунд. Номери при цьому йдуть далі
    void add(const InputMessage& message) { m_queue.push_back(message); }
    InputMessage take();
    std::uint32_t getLastNumber() const { return m_last.number; }
};

// Стани бою на комп'ютері друга: теж черга, бо приходять так само нерівно
class SnapshotQueue {
private:
    std::deque<SnapshotMessage> m_queue;

public:
    void reset() { m_queue.clear(); }
    void add(const SnapshotMessage& message) { m_queue.push_back(message); }

    // Наступний стан. Порожньо, якщо він ще не прийшов
    std::optional<SnapshotMessage> take();

    // Чи відстає черга: тоді за кадр треба показати більше одного стану, щоб наздогнати
    bool isLate() const;
    bool isEmpty() const { return m_queue.empty(); }
};

#endif // ONLINE_BATTLE_H
