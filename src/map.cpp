#include "map.h"
#include "robot.h"
#include "status.h"
#include <memory>
#include <algorithm>

double Point::length(){
    return sqrt(x*x + y*y);
}

Point operator+(const Point& a, const Point& b){
    return Point{a.x + b.x, a.y + b.y};
};

Point operator-(const Point& a, const Point& b){
    return a + Point{-b.x, -b.y};
};

Point& operator+=(Point& a, const Point& b) {
    a = a + b;
    return a;
}

Point& operator-=(Point& a, const Point& b) {
    a = a - b;
    return a;
}

bool operator==(const Point& a, const Point& b) {
    return a.x == b.x && a.y == b.y;
}

bool operator!=(const Point& a, const Point& b) {
    return !(a == b);
}

Cell::Cell(bool passable, char difficulty, bool discovered)
    :passable(passable),difficulty(difficulty),discovered(discovered){}

bool Cell::isPassable(){
    return this->passable;
};

bool Cell::isDiscovered(){
    return discovered;
}

char Cell::getDifficulty(){
    return difficulty;
}

void Cell::setPassable(bool passable){
    this->passable = passable;
}

void Cell::setDiscovered(bool discovered){
    this->discovered = discovered;
}

void Cell::setDifficulty(int difficulty){
    this->difficulty = difficulty;
}

bool Cell::hasStatusEffects() { return !statusEffects.empty(); }

std::vector<std::shared_ptr<RobotStatus>>& Cell::getStatusEffects() {
    return statusEffects;
}

void Cell::addStatusEffect(std::shared_ptr<RobotStatus> effect) {
    if (effect) statusEffects.push_back(std::move(effect));
}

void Cell::applyStatusEffectsTo(Robot& robot) {
    for (auto it = statusEffects.begin(); it != statusEffects.end(); ) {
        if (dynamic_cast<ItemGainStatus*>(it->get())) {
            robot.addStatus(std::shared_ptr<RobotStatus>(std::move(*it)));
            it = statusEffects.erase(it);
        } else {
            ++it;
        }
    }

    if (statusEffects.empty()) return;

    std::size_t idx = std::size_t(std::rand()) % statusEffects.size();
    robot.addStatus(std::shared_ptr<RobotStatus>(std::move(statusEffects[idx])));
    statusEffects.erase(statusEffects.begin() + std::ptrdiff_t(idx));
}

bool Cell::hasItem() {
    for (auto& e : statusEffects)
        if (dynamic_cast<ItemGainStatus*>(e.get())) return true;
    return false;
}

std::shared_ptr<Item> Cell::getItem() {
    for (auto& e : statusEffects)
        if (auto* ig = dynamic_cast<ItemGainStatus*>(e.get()))
            return ig->getItem();
    return nullptr;
}

int Cell::getItemCount() {
    for (auto& e : statusEffects)
        if (auto* ig = dynamic_cast<ItemGainStatus*>(e.get()))
            return ig->getCount();
    return 0;
}

void Cell::setItem(std::shared_ptr<Item> item, int count) {
statusEffects.push_back(std::make_shared<ItemGainStatus>(std::move(item), count));
}

void Cell::clearItem() {
    statusEffects.erase(
        std::remove_if(statusEffects.begin(), statusEffects.end(),
            [](const std::shared_ptr<RobotStatus>& p) {
                return dynamic_cast<ItemGainStatus*>(p.get()) != nullptr;
            }),
        statusEffects.end());
}

Map::Map(int size) : size(size), map(size) {
    for (auto& row : map) row.resize(size);
}

int Map::getSize(){
    return size;
}

Cell& Map::getCell(Point point){
    if(point.x >= this->size || point.y >= this->size || point.x < 0 || point.y < 0){
        throw std::invalid_argument("Invalid coordinates");
    }
    return this->map[point.y][point.x];
}

Cell& Map::getCell(int x, int y){
    return getCell(Point{x, y});
}

void Map::generateStatusEffects() {
    for (auto& row : map) for (auto& cell : row) {
        int r = std::rand() % 100;
        int count = (r < 90) ? 0 : (r < 99) ? 1 : 2;
        for (int i = 0; i < count; ++i) {
            std::shared_ptr<RobotStatus> effect;
            switch (std::rand() % 4) {
            case 0: effect = std::make_shared<SlowStatus>(1 + std::rand() % 2); break;
            case 1: effect = std::make_shared<OverloadStatus>(); break;
            case 2: effect = std::make_shared<BurningStatus>(1 + std::rand() % 3, 3 + std::rand() % 3); break;
            case 3: effect = std::make_shared<ShieldStatus>(5 + std::rand() % 11); break;
            }
            cell.addStatusEffect(std::move(effect));
        }
    }
}