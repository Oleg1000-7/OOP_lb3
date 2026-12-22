#ifndef COMMAND_H
#define COMMAND_H

#include "map.h"
#include <string>

enum class CommandType {
    MOVE, CAST, USE_ITEM, SHOW_ITEMS, HIGHLIGHT, SAVE, LOAD, HELP, EXIT, INVALID
};

struct Command {
    CommandType type = CommandType::INVALID;
    int abilityInd = -1;
    bool hasTarget = false;
    Point target{0, 0};
    std::string itemName;
    std::string highlightType;
    std::string path;
};

#endif