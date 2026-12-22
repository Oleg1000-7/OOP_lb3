#ifndef STATUS_H
#define STATUS_H

#include <string>
#include <memory>
#include "item.h"

class Robot;

class RobotStatus {
public:
    virtual ~RobotStatus() = 0;

    virtual const char* getName() = 0;
    virtual std::string describe() = 0;

    virtual void merge(RobotStatus& other) = 0;
    virtual bool canMerge(RobotStatus& other) = 0;

    virtual void onTurnStart(Robot& robot) = 0;
    virtual void onTurnEnd(Robot& robot) = 0;

    virtual bool blocksMovement() = 0;
    virtual bool blocksAbilityUse() = 0;
    virtual bool isExpired() = 0;
};

class StatusBase : public RobotStatus {
public:
    void merge(RobotStatus&) override {}
    void onTurnStart(Robot&) override {}
    void onTurnEnd(Robot&) override {}

    bool blocksMovement() override;
    bool blocksAbilityUse() override;
    bool isExpired() override;
    bool canMerge(RobotStatus& other) override;
};

class TimedStatus : public StatusBase {
protected:
    int turnsLeft;
public:
    explicit TimedStatus(int turns);

    void onTurnEnd(Robot&) override;
    bool isExpired() override;

    int getTurnsLeft() { return turnsLeft; }
};

class SlowStatus : public TimedStatus {
public:
    explicit SlowStatus(int turns = 1);
    const char* getName() override;
    std::string describe() override;
    void merge(RobotStatus& other) override;
    bool blocksMovement() override;
};

class OverloadStatus : public StatusBase {
public:
    const char* getName() override;
    std::string describe() override;
    bool blocksAbilityUse() override;
};

class BurningStatus : public TimedStatus {
    int damagePerTurn;
public:
    static constexpr int DEFAULT_DAMAGE = 5;
    explicit BurningStatus(int turns = 3, int damage = DEFAULT_DAMAGE);
    const char* getName() override;
    std::string describe() override;
    void merge(RobotStatus& other) override;
    void onTurnStart(Robot& robot) override;

    int getDamagePerTurn() { return damagePerTurn; }
};

class ShieldStatus : public StatusBase {
    int shieldAmount;
public:
    explicit ShieldStatus(int amount);
    const char* getName() override;
    std::string describe() override;
    void merge(RobotStatus& other) override;
    int absorbDamage(int amount);
    bool isExpired() override;

    int getShieldAmount() { return shieldAmount; }
};

class AttackBoostStatus : public TimedStatus {
    int bonus;
public:
    explicit AttackBoostStatus(int bonus = 10, int turns = 2);
    const char* getName() override;
    std::string describe() override;
    void merge(RobotStatus& other) override;
    int getBonus() { return bonus; }
};

class ItemGainStatus : public StatusBase {
private:
    std::shared_ptr<Item> item;
    int count;
public:
    explicit ItemGainStatus(std::shared_ptr<Item> type, int count = 1);
    const char* getName() override;
    std::string describe() override;
    void merge(RobotStatus& other) override;
    void onTurnStart(Robot& robot) override;
    bool isExpired() override;
    bool canMerge(RobotStatus& other) override;

    int getCount();
    std::shared_ptr<Item> getItem();
};

#endif