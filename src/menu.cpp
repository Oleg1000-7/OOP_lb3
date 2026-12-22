#include "menu.h"
#include <iostream>
#include <limits>


bool GameMenu::isEof() { return eof_; }

GameMenu::MainChoice GameMenu::showMainMenu() {
    while (true) {
        std::cout << "\n=== Main Menu ===\n"
                  << "  1) New game\n"
                  << "  2) Load game\n"
                  << "  0) Quit\n"
                  << "Choice: " << std::flush;

        int v;
        if (!(std::cin >> v)) {
            if (std::cin.eof()) { eof_ = true; return MainChoice::QUIT; }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (v) {
        case 1: return MainChoice::NEW_GAME;
        case 2: return MainChoice::LOAD_GAME;
        case 0: return MainChoice::QUIT;
        default: std::cout << "Invalid\n";
        }
    }
}

GameMenu::Strategy GameMenu::selectStrategy() {
    while (true) {
        std::cout << "\nSelect level strategy:\n"
                  << "  1) Fixed levels (from file)\n"
                  << "  2) Random levels (fixed count)\n"
                  << "  3) Infinite mode\n"
                  << "Choice: " << std::flush;

        int v;
        if (!(std::cin >> v)) {
            if (std::cin.eof()) { eof_ = true; return Strategy::FIXED; }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (v == 1) return Strategy::FIXED;
        if (v == 2) return Strategy::RANDOM;
        if (v == 3) return Strategy::INFINITE;
        std::cout << "Invalid\n";
    }
}

int GameMenu::selectRandomLevelCount() {
    while (true) {
        std::cout << "How many random levels? " << std::flush;
        int v;
        if (!(std::cin >> v)) {
            if (std::cin.eof()) { eof_ = true; return 1; }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        if (v > 0) return v;
        std::cout << "Must be positive\n";
    }
}

std::string GameMenu::selectFixedFile() {
    std::cout << "Level file path: " << std::flush;
    std::string s;
    if (!std::getline(std::cin >> std::ws, s)) { eof_ = true; return {}; }
    return s;
}

std::string GameMenu::selectSaveFile() {
    std::cout << "Save file path: " << std::flush;
    std::string s;
    if (!std::getline(std::cin >> std::ws, s)) { eof_ = true; return {}; }
    return s;
}   