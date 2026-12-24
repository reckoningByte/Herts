#ifndef CONFIG_H
#define CONFIG_H

// Спільні константи для всієї гри

// Найменший розмір поля в логічних одиницях. Меню і карти намальовані саме під нього.
// Якщо вікно ширше або вище, поле бою стає більшим (Game::handleResize)
inline constexpr float BASE_WIDTH = 800.0f;
inline constexpr float BASE_HEIGHT = 600.0f;

inline constexpr float FRAME_TIME = 0.016f;     // тривалість одного кадру в секундах (60 FPS)
inline constexpr float PI = 3.14159f;

#endif // CONFIG_H
