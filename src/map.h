#ifndef MAP_H
#define MAP_H

#include <memory>
#include <stdexcept>
#include <vector>
#include <cmath>
#include "status.h"

struct Point{
    int x;
    int y;

    double length();
};

Point operator+(const Point& a, const Point& b);
Point operator-(const Point& a, const Point& b);
Point& operator+=(Point& a, const Point& b);
Point& operator-=(Point& a, const Point& b);
bool operator==(const Point& a, const Point& b);
bool operator!=(const Point& a, const Point& b);


class Cell{
private:
    std::vector<std::shared_ptr<RobotStatus>> statusEffects;
    bool passable;
    char difficulty;
    bool discovered = false;

public:
    Cell(bool passable = true, char difficulty = 1, bool discovered = false);
    bool isPassable();
    bool isDiscovered();
    char getDifficulty();

    void setPassable(bool passable);
    void setDiscovered(bool discovered);
    void setDifficulty(int difficulty);

    bool hasStatusEffects();
    std::vector<std::shared_ptr<RobotStatus>>& getStatusEffects();
    void addStatusEffect(std::shared_ptr<RobotStatus> effect);
    void applyStatusEffectsTo(Robot& robot);

    bool hasItem();
    std::shared_ptr<Item> getItem();
    int getItemCount();
    void setItem(std::shared_ptr<Item> type, int count);
    void clearItem();
};

class Map{
private:
    static const int MAX_MAP_SIZE = 50;

    int size;
    std::vector<std::vector<Cell>> map;

public:
    Map(const Map&) = delete;
    Map& operator=(const Map&) = delete;
    Map(Map&&) = default;
    Map& operator=(Map&&) = default;
    explicit Map(int size);

    void generateStatusEffects();
    int getSize();
    Cell& getCell(Point point);
    Cell& getCell(int x, int y);
};

#endif