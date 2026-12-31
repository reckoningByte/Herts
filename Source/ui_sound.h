#ifndef UI_SOUND_H
#define UI_SOUND_H

#include <optional>

// Звуки меню. Кнопки не грають їх самі, а лише просять: "потрібен такий звук".
// Раз на кадр Game забирає прохання і програє його. Так кнопкам не треба знати про sf::Sound
enum class UiSound {
    HOVER,          // миша наїхала на кнопку
    CLICK,
    GATE            // зачинилися сталеві ворота
};

void requestUiSound(UiSound sound);

// Останнє прохання. Після цього виклику його вже немає
std::optional<UiSound> takeUiSound();

#endif // UI_SOUND_H
