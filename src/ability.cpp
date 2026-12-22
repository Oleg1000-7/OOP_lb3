#include "ability.h"
#include "robot.h"
#include "unit.h"
#include <memory>


bool withinRadius(Point a, Point b, int radius) {
    double m = (a - b).length();
    return m <= radius;
}

Unit* findUnitAt(Point p, std::vector<Unit*>& units) {
    for (Unit* u : units) {
        if (u->isAlive() && u->getPosition() == p)
            return u;
    }
    return nullptr;
}

RobotAbility::~RobotAbility() = default;

// ---------------- Удар вокруг ----------------

bool AreaStrikeAbility::canUse(Robot& user, Point target, Map& map,
                            std::vector<Unit*>&) { return true; }

void AreaStrikeAbility::use(Robot& user, Point, Map& map, std::vector<Unit*>& units) {
    for (Unit* u : units) {
        if (!u->isAlive() || u == &user)
            continue;

        if (u->getFaction() == user.getFaction())
            continue;

        if (withinRadius(user.getPosition(), u->getPosition(), radius)){
            user.makeDamage(*u);
            if (typeid(*u) == typeid(Robot)){
                static_cast<Robot*>(u)->addStatus(
                    std::make_shared<OverloadStatus>()
                );
            }
        }
    }
}

AreaStrikeAbility::AbilityType AreaStrikeAbility::getType() { return AbilityType::AREA_STRIKE; }
int AreaStrikeAbility::getLevel() { return level; }
int AreaStrikeAbility::getMaxLevel() { return MAX_LEVEL; }
bool AreaStrikeAbility::canUpgrade() { return level < MAX_LEVEL; }
void AreaStrikeAbility::upgrade() {
    if (!canUpgrade()) return;
    ++level; ++radius;
}
const char* AreaStrikeAbility::getUpgradeDescription() { return "Radius +1"; }


// ---------------- Дальний удар ----------------

bool RangedStrikeAbility::canUse(Robot& user, Point target, Map& map,
                            std::vector<Unit*>&){ return true; }

void RangedStrikeAbility::use(Robot& user, Point target, Map& map, std::vector<Unit*>& units) {
    Unit* targetUnit = findUnitAt(target, units);
    if (targetUnit == nullptr || targetUnit == &user)
        return;

    if (targetUnit->getFaction() == user.getFaction())
        return;

    targetUnit->takeDamage(user.getDamage());
    if (typeid(*targetUnit) == typeid(Robot)){
        static_cast<Robot*>(targetUnit)->addStatus(
            std::make_shared<BurningStatus>()
        );
    }
}

RangedStrikeAbility::AbilityType RangedStrikeAbility::getType() { return AbilityType::RANGED_STRIKE; }
int RangedStrikeAbility::getLevel() { return level; }
int RangedStrikeAbility::getMaxLevel() { return MAX_LEVEL; }
bool RangedStrikeAbility::canUpgrade() { return level < MAX_LEVEL; }
void RangedStrikeAbility::upgrade() {
    if (!canUpgrade()) return;
    ++level; 
    damage += DAMAGE_STEP;  
}
const char* RangedStrikeAbility::getUpgradeDescription() { return "Damage +5"; }

// ---------------- Лечение ----------------

bool HealAbility::canUse(Robot& user, Point target, Map& map,
                            std::vector<Unit*>&){ return true; }

void HealAbility::use(Robot& user, Point, Map&, std::vector<Unit*>&) {
    if (user.getHealth() + healAmount > user.getMaxHealth()){
        int amount = user.getHealth() + healAmount - user.getMaxHealth();
        user.addStatus(std::make_shared<ShieldStatus>(amount));
    }
    user.addHealth(healAmount);
}

HealAbility::AbilityType HealAbility::getType() { return AbilityType::HEAL; }
int HealAbility::getLevel() { return level; }
int HealAbility::getMaxLevel() { return MAX_LEVEL; }
bool HealAbility::canUpgrade() { return level < MAX_LEVEL; }
void HealAbility::upgrade() {
    if (!canUpgrade()) return;
    ++level; 
    healAmount += HEAL_STEP;  
}
const char* HealAbility::getUpgradeDescription() { return "Heal +5"; }

// ---------------- Телепортация ----------------

bool TeleportAbility::canUse(Robot& user, Point target, Map& map,
                            std::vector<Unit*>& units) {
    if (!user.isAlive())
        return false;

    if (target == user.getPosition())
        return false;

    if (!withinRadius(user.getPosition(), target, TELEPORT_RADIUS))
        return false;

    if (target.x < 0 || target.y < 0 ||
        target.x >= map.getSize() || target.y >= map.getSize())
        return false;

    Cell& cell = map.getCell(target);
    if (!cell.isPassable())
        return false;

    for (auto u : units){
        if (u->getPosition() == target)
            return false;
    }

    return true;
}

void TeleportAbility::use(Robot& user, Point target, Map& map,
                        std::vector<Unit*>&) {
    user.setPosition(target);

    if (user.getFaction() == Unit::Faction::ALLY)
        user.updateVisibility(map);
}

TeleportAbility::AbilityType TeleportAbility::getType() { return AbilityType::TELEPORT; }
int TeleportAbility::getLevel() { return level; }
int TeleportAbility::getMaxLevel() { return MAX_LEVEL; }
bool TeleportAbility::canUpgrade() { return energy > MIN_ENERGY && level < MAX_LEVEL; }
void TeleportAbility::upgrade() {
    if (!canUpgrade()) return;
    ++level; 
    --energy;  
}
const char* TeleportAbility::getUpgradeDescription() { return "Energy cost -1"; }

int AreaStrikeAbility::getEnergy() { return energy; }
int RangedStrikeAbility::getEnergy() { return energy; }
int HealAbility::getEnergy() { return energy; }
int TeleportAbility::getEnergy() { return energy; }

const char* AreaStrikeAbility::getName()   { return "Area Strike"; }
const char* RangedStrikeAbility::getName() { return "Ranged Strike"; }
const char* HealAbility::getName()         { return "Heal"; }
const char* TeleportAbility::getName()     { return "Teleport"; }
