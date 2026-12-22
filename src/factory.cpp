#include "factory.h"
#include "map.h"
#include <vector>


int  Factory::getPeriod() { return period; }
int  Factory::getTurnsLeft() { return turnsLeft; }
void Factory::setTurnsLeft(int t)  { turnsLeft = t; }

Factory::Factory(Point topLeft, int period)
    : Unit(Faction::ENEMY, topLeft,false,FACTORY_HEALTH,0),
      period(period > 0 ? period : DEFAULT_PERIOD),
      turnsLeft(period > 0 ? period : DEFAULT_PERIOD)
{
    for (int dy = 0; dy < FACTORY_SIZE; ++dy){
        for (int dx = 0; dx < FACTORY_SIZE; ++dx){
            occupied.push_back(Point{topLeft.x + dx, topLeft.y + dy});
        }
    }
}

bool Factory::isOcuupied(Point p){
    for (Point& c : occupied){
        if (c.x == p.x && c.y == p.y) return true;
    }
    return false;
}

bool Factory::isReady(){
    return turnsLeft == 0;
}

std::vector<Point>& Factory::getOccupied(){
    return occupied;
}

void Factory::turnAction(std::vector<Unit*>&, Map& map){
    if (!isAlive()) return;

    if (turnsLeft > 0){
        turnsLeft--;
        return;
    }
}

bool Factory::trySpawnRobot(Map& map, std::vector<Unit*>& units, std::vector<Unit*>& spawned){
    turnsLeft = period;
    Point diff[] = {
        {-1, -1}, {0, -1}, {1, -1},
        {2, -1}, {2, 0}, {2, 1},
        {2,2}, {1,2 }, {0, 2},
        {-1, 2}, {-1, 1}, {-1, 0}
        };
    
    std::vector<Point> result; 
    int n = map.getSize();

    for (int i = 0; i < 12; i++){
        Point p = Point{ position.x, position.y} + diff[i];

        if (p.x < 0 || p.y < 0 || p.x >= n || p.y >= n) continue;

        if (isOcuupied(p)) continue;

        Cell& cell = map.getCell(p);
        if (!cell.isPassable()) continue;

        bool unit_in_cell = false;
        for (auto u : units){
            if (u->getPosition() == p){
                unit_in_cell = true;
                break;
            }
        }
        if (unit_in_cell) continue;

        Robot* enemy = new Robot(Robot::Faction::ENEMY, p);
        spawned.push_back(enemy);
        return true;
    }

    return false;
}
