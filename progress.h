#ifndef PROGRESS_H
#define PROGRESS_H

#include <cstddef>

// Прогрес зберігається у файлі progress.txt поруч із грою.
// Щоб почати спочатку, видали цей файл

// Скільки рівнів уже пройдено. Якщо файлу немає - 0
std::size_t loadProgress();

void saveProgress(std::size_t completedLevels);

#endif // PROGRESS_H
