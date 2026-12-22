#ifndef MENU_H
#define MENU_H

#include <string>

class GameMenu {
public:
    enum class MainChoice { NEW_GAME, LOAD_GAME, QUIT };
    enum class Strategy   { FIXED, RANDOM, INFINITE };

    MainChoice showMainMenu();
    Strategy   selectStrategy();
    int        selectRandomLevelCount();
    std::string selectFixedFile();
    std::string selectSaveFile();

    bool isEof();

private:
    bool eof_ = false;
};

#endif