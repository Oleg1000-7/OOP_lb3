#ifndef FACTORY_H
#define FACTORY_H

#include "unit.h"
#include "robot.h"
#include "map.h"
#include <vector>

class Factory : public Unit{
private:
    static const int FACTORY_HEALTH = 1;
    static const int DEFAULT_PERIOD = 4;
    static const int FACTORY_SIZE = 2;

    int period;
    int turnsLeft;
    std::vector<Point> occupied;

public:
    explicit Factory(Point topLeft, int period = DEFAULT_PERIOD);

    void turnAction(std::vector<Unit*>& spawned, Map& map) override;
    bool isOcuupied(Point p);
    bool isReady();
    std::vector<Point>& getOccupied() override;

    bool trySpawnRobot(Map& map, std::vector<Unit*>& units, std::vector<Unit*>& spawned);
    int  getPeriod();
    int  getTurnsLeft();
    void setTurnsLeft(int t);
};

#endif