#include "input.h"
#include <iostream>
#include <sstream>
#include <limits>
#include <termios.h>
#include <unistd.h>

int InputSystem::readKey() {
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    char c;
    ssize_t n = read(STDIN_FILENO, &c, 1);

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);

    if (n == 0) return -1;
    if (n < 0)  return -2;
    return static_cast<unsigned char>(c);
}

Command InputSystem::readCommand() {
    while (true) {
        std::cout << "> " << std::flush;
        int k = readKey();
        if (k == -1) return Command{CommandType::EXIT};
        if (k < 0)  return Command{CommandType::INVALID};

        char key = static_cast<char>(k);
        std::cout << key << "\n";

        CommandType type = config_.getCommand(key);
        if (type == CommandType::INVALID) {
            std::cout << "Unknown key '" << key << "'. Press '"
                      << config_.getKey(CommandType::HELP) << "' for help.\n";
            continue;
        }
        Command cmd = buildCommand(type);
        if (cmd.type == CommandType::INVALID) {
            std::cout << "Cancelled.\n";
            continue;
        }
        return cmd;
    }
}

Command InputSystem::buildCommand(CommandType type) {
    Command cmd;
    cmd.type = type;

    switch (type) {
    case CommandType::MOVE: {
        std::cout << "Vector (dx dy): " << std::flush;
        int dx, dy;
        if (!(std::cin >> dx >> dy)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            cmd.type = CommandType::INVALID;
            break;
        }
        cmd.target = {dx, dy};
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        break;
    }
    case CommandType::CAST: {
        std::cout << "Ability index: " << std::flush;
        int idx;
        if (!(std::cin >> idx)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            cmd.type = CommandType::INVALID;
            break;
        }
        cmd.abilityInd = idx;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        std::cout << "Target x y (Enter for none): " << std::flush;
        std::string line;
        if (std::getline(std::cin, line)) {
            std::istringstream iss(line);
            int x, y;
            if (iss >> x >> y) { cmd.target = {x, y}; cmd.hasTarget = true; }
        }
        break;
    }
    case CommandType::USE_ITEM: {
        std::cout << "Item name: " << std::flush;
        std::getline(std::cin >> std::ws, cmd.itemName);
        break;
    }
    case CommandType::HIGHLIGHT: {
        std::cout << "Highlight type (enemies/impassable/status): " << std::flush;
        std::getline(std::cin >> std::ws, cmd.highlightType);
        break;
    }
    case CommandType::SAVE:
    case CommandType::LOAD: {
        std::cout << "Path: " << std::flush;
        std::getline(std::cin >> std::ws, cmd.path);
        break;
    }
    case CommandType::HELP:
    case CommandType::EXIT:
    case CommandType::SHOW_ITEMS:
        break;
    default:
        cmd.type = CommandType::INVALID;
        break;
    }
    return cmd;
}

int InputSystem::readChoice(int count) {
    std::cout << "Choice: " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) return -1;
    try {
        int v = std::stoi(line);
        if (v < 0 || v >= count) return -1;
        return v;
    } catch (...) {
        return -1;
    }
}