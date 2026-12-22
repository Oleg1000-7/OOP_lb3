#ifndef UNIT_H
#define UNIT_H

#include "map.h"
#include "cmath"
#include <vector>

class Unit{
public:
    enum class Faction{
        ENEMY,
        ALLY
    };

    static const int START_HEALTH = 20;
    static const int START_SPEED = 3;
    static const int START_VISIBILITY_RANGE = 5;
protected:
    Faction faction;
    int health;
    int maxHealth;
    int speed;

    bool alive;
    bool player;
    Point position;

public:
    explicit Unit(Faction faction, Point position,
        bool isPlayer = false,
        int maxHealth = START_HEALTH,
        int speed = START_SPEED);

    virtual ~Unit() = default;
    
    int getHealth();
    int getMaxHealth();
    int getSpeed();
    virtual std::vector<Point>& getOccupied();
    bool isAlive();
    bool isPlayer();
    Faction getFaction();
    Point getPosition();

    void setHealth(int health);
    void setMaxHealth(int maxHealth);
    void setSpeed(int speed);
    void setPosition(Point position);

    void addHealth(int health);
    virtual void takeDamage(int amount);
    virtual void move(Point move, Map& map, std::vector<Unit*>& units);
    virtual void turnAction(std::vector<Unit*>& units, Map& map);
};

#endif