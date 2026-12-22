#ifndef ITEM_H
#define ITEM_H

#include <string>

class Robot;

class Item {
public:

    virtual ~Item() = default;

    virtual const char* getName() = 0;

    virtual bool use(Robot& robot) = 0;

    virtual std::string describe() = 0;
};

class HealthPotion : public Item {
private:
    static const int DEFAULT_HEAL = 20;
    int healAmount;
public:
    explicit HealthPotion(int healAmount = DEFAULT_HEAL);

    const char* getName() override;
    bool use(Robot& robot) override;
    std::string describe() override;
};

class EnergyPotion : public Item {
private:
    static const int DEFAULT_ENERGY = 3;
    int energyAmount;
public:
    explicit EnergyPotion(int energyAmount = DEFAULT_ENERGY);

    const char* getName() override;
    bool use(Robot& robot) override;
    std::string describe() override;
};

class AttackBoostItem : public Item {
private:
    static const int DEFAULT_BONUS = 10;
    static const int DEFAULT_TURNS = 2;
    int bonus;
    int turns;
public:
    explicit AttackBoostItem(int bonus = DEFAULT_BONUS, int turns = DEFAULT_TURNS);

    const char* getName() override;
    bool use(Robot& robot) override;
    std::string describe() override;
};

#endif