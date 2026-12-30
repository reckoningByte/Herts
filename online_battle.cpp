#include "online_battle.h"
#include <algorithm>
#include <cstddef>

namespace {
    // Невеликий запас згладжує нерівну мережу, а більший лише додавав би затримку
    const std::size_t MAX_INPUTS = 3;
    const std::size_t MAX_SNAPSHOTS = 2;
}

void RemoteInput::reset() {
    if (!m_queue.empty()) m_last.number = m_queue.back().number;
    m_queue.clear();
    m_last.input = TankInput{};
    m_last.togglesLaser = false;
}

InputMessage RemoteInput::take() {
    m_last.togglesLaser = false;
    m_last.input.turretTurn = 0.0f;     // клавішу можуть тримати далі, а клацання колеса було одне
    if (m_queue.empty()) return m_last;

    // Зайві кадри пропускаємо, але перемикання лазера з них не губимо
    bool togglesLaser = false;
    do {
        m_last = m_queue.front();
        m_queue.pop_front();
        togglesLaser = togglesLaser != m_last.togglesLaser;
    } while (m_queue.size() >= MAX_INPUTS);

    m_last.togglesLaser = togglesLaser;
    return m_last;
}

std::optional<SnapshotMessage> SnapshotQueue::take() {
    if (m_queue.empty()) return std::nullopt;

    SnapshotMessage message = std::move(m_queue.front());
    m_queue.pop_front();
    return message;
}

bool SnapshotQueue::isLate() const {
    return m_queue.size() >= MAX_SNAPSHOTS;
}
