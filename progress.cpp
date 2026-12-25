#include "progress.h"
#include <fstream>
#include <iostream>

namespace {
    const char* const FILE_NAME = "progress.txt";
}

std::size_t loadProgress() {
    std::ifstream file(FILE_NAME);
    std::size_t completedLevels = 0;

    // Якщо файлу немає або в ньому не число, читання не вдасться
    if (!(file >> completedLevels)) return 0;
    return completedLevels;
}

void saveProgress(std::size_t completedLevels) {
    std::ofstream file(FILE_NAME);      // старий вміст файлу стирається
    file << completedLevels;

    if (!file) {
        std::cout << "Помилка збереження " << FILE_NAME << std::endl;
    }
}
