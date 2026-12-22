#include "item.h"
#include "robot.h"
#include "status.h"
#include <memory>

// ----------------- HealthPotion -----------------
HealthPotion::HealthPotion(int healAmount)
    : healAmount(healAmount > 0 ? healAmount : DEFAULT_HEAL) {}

const char* HealthPotion::getName() { return "Health Potion"; }
std::string HealthPotion::describe() {
    return std::string("Health Potion (+") + std::to_string(healAmount) + " HP)";
}
bool HealthPotion::use(Robot& robot) {
    if (!robot.isAlive()) return false;
    robot.addHealth(healAmount);
    return true;
}

// ----------------- EnergyPotion -----------------
EnergyPotion::EnergyPotion(int energyAmount)
    : energyAmount(energyAmount > 0 ? energyAmount : DEFAULT_ENERGY) {}

const char* EnergyPotion::getName() { return "Energy Potion"; }
std::string EnergyPotion::describe() {
    return std::string("Energy Potion (+") + std::to_string(energyAmount) + " EN)";
}
bool EnergyPotion::use(Robot& robot) {
    if (!robot.isAlive()) return false;
    robot.addEnergy(energyAmount);
    return true;
}

// ----------------- AttackBoostItem -----------------
AttackBoostItem::AttackBoostItem(int bonus, int turns)
    : bonus(bonus > 0 ? bonus : DEFAULT_BONUS),
      turns(turns > 0 ? turns : DEFAULT_TURNS) {}

const char* AttackBoostItem::getName() { return "Attack Boost"; }
std::string AttackBoostItem::describe() {
    return std::string("Attack Boost (+") + std::to_string(bonus) +
           " ATK, " + std::to_string(turns) + "t)";
}
bool AttackBoostItem::use(Robot& robot) {
    if (!robot.isAlive()) return false;
    robot.addStatus(std::make_shared<AttackBoostStatus>(bonus, turns));
    return true;
}