#include "animation.h"
#include "ui_sound.h"

void Hover::update(bool isHovered) {
    if (isHovered && !m_isHovered) requestUiSound(UiSound::HOVER);
    m_isHovered = isHovered;
    m_light.approach(isHovered ? 1.0f : 0.0f);
}
