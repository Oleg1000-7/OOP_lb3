#ifndef ABILITY_H
#define ABILITY_H

#include "map.h"
#include <vector>
#include <memory>
#include "status.h"

class Robot;
class Unit;


class RobotAbility {
public:
    enum class AbilityType {
        AREA_STRIKE,
        RANGED_STRIKE,
        HEAL,
        TELEPORT
    };

    virtual ~RobotAbility() = 0;

    virtual const char* getName() = 0;

    virtual AbilityType getType() = 0;
    virtual int getLevel() = 0;
    virtual int getMaxLevel() = 0;
    virtual bool canUpgrade() = 0;
    virtual void upgrade() = 0;
    virtual const char* getUpgradeDescription() = 0;

    virtual int getEnergy() = 0;

    virtual bool canUse(Robot& user, Point target, Map& map,
                            std::vector<Unit*>&) = 0;

    virtual void use(Robot& user,
                    Point target,
                    Map& map,
                    std::vector<Unit*>& units) = 0;
};

class AreaStrikeAbility : public RobotAbility {
private:
    const int AREA_RADIUS = 1;
    const int MAX_LEVEL = 3;
    int energy = 3;

    int radius = 2 * AREA_RADIUS;
    int level  = 1;

public:
    int getEnergy() override;

    const char* getName() override;

    void use(Robot& user, Point target, Map& map,
            std::vector<Unit*>& units) override;

    bool canUse(Robot& user, Point target, Map& map,
                            std::vector<Unit*>&) override;
    
    AbilityType getType() override;
    int getLevel() override;
    int getMaxLevel() override;
    bool canUpgrade() override;
    void upgrade() override;
    const char* getUpgradeDescription() override;
};

class RangedStrikeAbility : public RobotAbility {
private:
    const int energy = 1;

    int level = 1;
    const int MAX_LEVEL = 3;
    const int DAMAGE_STEP = 5;
    int damage = 2 * DAMAGE_STEP;

public:
    int getEnergy() override;

    const char* getName() override;

    void use(Robot& user, Point target, Map& map,
            std::vector<Unit*>& units) override;

    bool canUse(Robot& user, Point target, Map& map,
                            std::vector<Unit*>&) override;

    AbilityType getType() override;
    int getLevel() override;
    int getMaxLevel() override;
    bool canUpgrade() override;
    void upgrade() override;
    const char* getUpgradeDescription() override;
};

class HealAbility : public RobotAbility {
private:
    const int HEAL_AMOUNT = 10;
    const int energy = 3;

    int healAmount = HEAL_AMOUNT;
    int level = 1;
    static constexpr int MAX_LEVEL = 3;
    static constexpr int HEAL_STEP = 5;

public:
    int getEnergy() override;

    const char* getName() override;

    void use(Robot& user, Point target, Map& map,
            std::vector<Unit*>& units) override;
    
    bool canUse(Robot& user, Point target, Map& map,
                            std::vector<Unit*>&) override;

    AbilityType getType() override;
    int getLevel() override;
    int getMaxLevel() override;
    bool canUpgrade() override;
    void upgrade() override;
    const char* getUpgradeDescription() override;
};

class TeleportAbility : public RobotAbility {
private:
    const int TELEPORT_RADIUS = 5;
    int energy = 3;

    int level = 1;
    static constexpr int MAX_LEVEL = 3;
    static constexpr int MIN_ENERGY = 1;

public:
    int getEnergy() override;

    const char* getName() override;

    bool canUse(Robot& user, Point target, Map& map,
                std::vector<Unit*>& units) override;

    void use(Robot& user, Point target, Map& map,
            std::vector<Unit*>& units) override;

    AbilityType getType() override;
    int getLevel() override;
    int getMaxLevel() override;
    bool canUpgrade() override;
    void upgrade() override;
    const char* getUpgradeDescription() override;
};

inline std::shared_ptr<RobotAbility> makeAbility(RobotAbility::AbilityType type) {
    switch (type) {
    case RobotAbility::AbilityType::AREA_STRIKE: return std::make_shared<AreaStrikeAbility>();
    case RobotAbility::AbilityType::RANGED_STRIKE: return std::make_shared<RangedStrikeAbility>();
    case RobotAbility::AbilityType::HEAL: return std::make_shared<HealAbility>();
    case RobotAbility::AbilityType::TELEPORT: return std::make_shared<TeleportAbility>();
    }
    return nullptr;
}

inline const char* abilityName(RobotAbility::AbilityType type) {
    switch (type) {
    case RobotAbility::AbilityType::AREA_STRIKE:   return "Area Strike";
    case RobotAbility::AbilityType::RANGED_STRIKE: return "Ranged Strike";
    case RobotAbility::AbilityType::HEAL:          return "Heal";
    case RobotAbility::AbilityType::TELEPORT:      return "Teleport";
    }
    return "?";
}

#endif