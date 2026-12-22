#include "status.h"
#include "robot.h"

RobotStatus::~RobotStatus() = default;
// --------StatusBase-------------------------
bool StatusBase::blocksMovement() { return false; }
bool StatusBase::blocksAbilityUse() { return false; }
bool StatusBase::isExpired() { return false; }
bool StatusBase::canMerge(RobotStatus& other) {
    return typeid(*this) == typeid(other);
}

// --------TimedStatus-------------------------
TimedStatus::TimedStatus(int turns) : turnsLeft(turns > 0 ? turns : 1) {}
void TimedStatus::onTurnEnd(Robot&) { if (turnsLeft > 0) --turnsLeft; }
bool TimedStatus::isExpired() { return turnsLeft <= 0; }

// --------Slow-------------------------
SlowStatus::SlowStatus(int turns) : TimedStatus(turns) {}
const char* SlowStatus::getName() { return "Slow"; }
std::string SlowStatus::describe() {
    return "Slow (" + std::to_string(turnsLeft) + ")";
}
void SlowStatus::merge(RobotStatus& other) {
    if (typeid(other) != typeid(SlowStatus)) return;
    turnsLeft += static_cast<SlowStatus&>(other).turnsLeft;
}
bool SlowStatus::blocksMovement() { return turnsLeft > 0; }

// --------Overload-------------------------
const char* OverloadStatus::getName() { return "Overload"; }
std::string OverloadStatus::describe() { return "Overload"; }
bool OverloadStatus::blocksAbilityUse() { return true; }

// --------Burning-------------------------
BurningStatus::BurningStatus(int turns, int damage)
    : TimedStatus(turns),
      damagePerTurn(damage > 0 ? damage : DEFAULT_DAMAGE) {}
const char* BurningStatus::getName() { return "Burning"; }
std::string BurningStatus::describe() {
    return "Burning (" + std::to_string(turnsLeft) + "t, "
         + std::to_string(damagePerTurn) + "/t)";
}
void BurningStatus::merge(RobotStatus& other) {
    if (typeid(other) != typeid(BurningStatus)) return;
    BurningStatus& o = static_cast<BurningStatus&>(other);
    turnsLeft += o.turnsLeft;
    if (o.damagePerTurn > damagePerTurn) damagePerTurn = o.damagePerTurn;
}
void BurningStatus::onTurnStart(Robot& robot) { robot.addHealth(-damagePerTurn); }

// --------Shield-------------------------
ShieldStatus::ShieldStatus(int amount) : shieldAmount(amount > 0 ? amount : 0) {}
const char* ShieldStatus::getName() { return "Shield"; }
std::string ShieldStatus::describe() {
    return "Shield (" + std::to_string(shieldAmount) + ")";
}
void ShieldStatus::merge(RobotStatus& other) {
    if (typeid(other) != typeid(ShieldStatus)) return;
    shieldAmount += static_cast<ShieldStatus&>(other).shieldAmount;
}
int ShieldStatus::absorbDamage(int amount) {
    if (amount <= 0) return 0;
    if (amount < shieldAmount) {
        shieldAmount -= amount;
        return 0;
    }
    int leftover = amount - shieldAmount;
    shieldAmount = 0;
    return leftover;
}
bool ShieldStatus::isExpired() { return shieldAmount <= 0; }

// --------AttackBoost-------------------------
AttackBoostStatus::AttackBoostStatus(int bonus, int turns)
    : TimedStatus(turns), bonus(bonus > 0 ? bonus : 1) {}

const char* AttackBoostStatus::getName() { return "Attack Boost"; }
std::string AttackBoostStatus::describe() {
    return "Attack Boost (+" + std::to_string(bonus) + ", "
         + std::to_string(turnsLeft) + "t)";
}
void AttackBoostStatus::merge(RobotStatus& other) {
    if (typeid(other) != typeid(AttackBoostStatus)) return;
    AttackBoostStatus& o = static_cast<AttackBoostStatus&>(other);
    bonus += o.bonus;
    if (o.turnsLeft > turnsLeft) turnsLeft = o.turnsLeft;
}

// --------ItemGain-------------------------
ItemGainStatus::ItemGainStatus(std::shared_ptr<Item> item, int count)
    : item(item), count(count > 0 ? count : 1) {}

const char* ItemGainStatus::getName() { return "Item Gain"; }
std::string ItemGainStatus::describe() {
    return "Item Gain (" + std::to_string(count) + ")";
}
void ItemGainStatus::merge(RobotStatus& other) {
    if (typeid(other) != typeid(ItemGainStatus)) return;
    auto& o = static_cast<ItemGainStatus&>(other);
    if (!o.item || std::string(item->getName()) != o.item->getName())
        return;
    count += o.count;
}
void ItemGainStatus::onTurnStart(Robot& robot) {
    if (!robot.isPlayer()) return;
    if (item) robot.addItem(item, count);
    count = 0;
}

bool ItemGainStatus::isExpired() { return count <= 0; }
std::shared_ptr<Item> ItemGainStatus::getItem() { return item; }
int ItemGainStatus::getCount() { return count; }

bool ItemGainStatus::canMerge(RobotStatus& other){
    if (typeid(*this) != typeid(other)) return false;
    auto& o = static_cast<ItemGainStatus&>(other);
    return item && o.item && std::string(item->getName()) == o.item->getName();
}