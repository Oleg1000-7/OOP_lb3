#include "unit.h"


Unit::Unit(Faction faction, Point position, bool player, int maxHealth, int speed)
    :faction(faction), health(maxHealth), maxHealth(maxHealth), speed(speed), alive(true), player(player), position(position) {}

int Unit::getHealth(){ return health; }
int Unit::getMaxHealth(){ return maxHealth; }
int Unit::getSpeed(){ return speed; }
bool Unit::isAlive(){ return alive; }
bool Unit::isPlayer(){ return player; }
Unit::Faction Unit::getFaction(){ return faction; }
Point Unit::getPosition(){ return position; }

void Unit::setHealth(int health){
    if (health > maxHealth){
        this->health = maxHealth;
    }
    else{
        this->health = health;
    }
    if (health <= 0){
        alive = false;
    }
}

void Unit::setMaxHealth(int maxHealth){
    if (maxHealth < START_HEALTH){
        this->maxHealth = START_HEALTH;
    }
    else{
        this->maxHealth = maxHealth;
    }
}

void Unit::setSpeed(int speed){
    if (speed < START_SPEED){
        this->speed = START_SPEED;
    }
    else{
        this->speed = speed;
    }
}

void Unit::setPosition(Point position){
    this->position = position;
}

void Unit::addHealth(int health){
    setHealth(this->health + health);
}

void Unit::takeDamage(int amount) {
    if (amount > 0) addHealth(-amount);
}

void Unit::move(Point move, Map& map, std::vector<Unit*>& units){}

void Unit::turnAction(std::vector<Unit*>& units, Map& map){}

std::vector<Point>& Unit::getOccupied(){
    static std::vector<Point> empty;
    return empty;
}