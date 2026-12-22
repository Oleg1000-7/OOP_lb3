#ifndef RENDERER_H
#define RENDERER_H

#include "input_config.h"
#include <iostream>
#include "map.h"
#include "robot.h"
#include "unit.h"
#include <typeinfo>
#include <algorithm>
#include <cstdint>
#include <vector>


class Renderer{
public:
    enum class Highlight {
        ENEMIES,
        IMPASSABLE,
        STATUS_CELLS
    };
private:
    std::map<Highlight, bool> highlightEnabled = {
        { Highlight::ENEMIES,     false },
        { Highlight::IMPASSABLE,  false },
        { Highlight::STATUS_CELLS, false }
    };
    const char* RESET   = "\033[0m";
    const char* RED     = "\033[31m";
    const char* BLUE    = "\033[34m";
    const char* GREEN   = "\033[32m";
    const char* YELLOW  = "\033[33m";

public:
    Renderer() = default;

    void draw(Map& map, std::vector<Unit*>& units, Robot& player, int turnNumber);
    void drawHUD(Robot& player);
    void showHelp(Robot& player, InputConfig& cfg);
    void showInventory(Robot& player);
    void showError(const std::string& msg);
    void showMessage(const std::string& msg);
    bool toggleHighlight(const std::string& type);
    void showUpgradeMenu(std::vector<std::string>& options);

private:
    const char* pickColor(Cell& c, char sym, bool isVisible);
};

#endif