#include "ui_sound.h"

namespace {
    std::optional<UiSound> requested;
}

void requestUiSound(UiSound sound) {
    // Клік важливіший за наведення, якщо в одному кадрі сталося і те, й інше
    if (sound == UiSound::HOVER && requested) return;
    requested = sound;
}

std::optional<UiSound> takeUiSound() {
    std::optional<UiSound> sound = requested;
    requested.reset();
    return sound;
}
