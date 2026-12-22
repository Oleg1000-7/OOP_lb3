#ifndef ROBOT_H
#define ROBOT_H

#include "ability.h"
#include "map.h"
#include "unit.h"
#include "status.h"
#include "ability.h"
#include <cmath>
#include <vector>
#include <memory>
#include <map>

class Robot : public Unit{
public:
    static const int HEAL = 10;
    static const int START_DAMAGE = 10;
    static const int START_ENERGY = 3;

    static const int HEALTH_UP = 10;
    static const int DAMAGE_UP = 10;
    static const int EXPERIENCE_UP = 100;
private:
    int damage;
    int energy;
    int maxEnergy;
    int experience;
    int levelUpExperience;
    int level;
    int pendingUpgrades = 0;

    int visibilityRange;

    std::vector<std::shared_ptr<RobotAbility>> abilities;
    std::vector<std::shared_ptr<RobotStatus>> statuses;
    struct ItemStack {
    std::shared_ptr<Item> prototype;
    int count = 0;
    };
    std::map<std::string, ItemStack> inventory;

public:
    explicit Robot(Faction faction, Point position,
                   bool isPlayer = false,
                   int maxHealth = Unit::START_HEALTH,
                   int speed = Unit::START_SPEED,
                   int damage = START_DAMAGE,
                   int maxEnergy = START_ENERGY,
                   int visibilityRange = Unit::START_VISIBILITY_RANGE);

    int getDamage();
    int getEnergy();
    int getMaxEnergy();
    int getExperience();
    int getLevelUpExperience();
    int getLevel();
    int getVisibilityRange();
    bool isSlowed();
    std::vector<std::shared_ptr<RobotAbility>>& getAbilities();
    std::vector<std::shared_ptr<RobotStatus>>& getStatuses();
    int getPendingUpgrades();
    int findAbilityIndex(RobotAbility::AbilityType type);

    void setDamage(int damage);
    void setEnergy(int energy);
    void setMaxEnergy(int maxEnergy);
    void setExperience(int experience);
    void setLevelUpExperience(int levelUpExperience);
    void setVisibilityRange(int visRange);

    void addEnergy(int energy);
    void addExperience(int experience);
    void addAbility(std::shared_ptr<RobotAbility> ability);
    void addStatus(std::shared_ptr<RobotStatus> status);
    void takeDamage(int amount) override;

    void processStatusTurnStart();
    void processStatusTurnEnd();

    bool upgradeAbility(int index);
    void levelUp();

    void move(Point move, Map& map, std::vector<Unit*>& units) override;
    void move(Robot& target, Map& map, std::vector<Unit*>& units);
    
    bool learnAbility(std::shared_ptr<RobotAbility> ability);
    void updateVisibility(Map& map);
    void interact(Unit& other);
    void heal(Unit& other);
    void makeDamage(Unit& other, int* dmg=nullptr);
    bool useAbility(int index,
                    Point target,
                    Map& map,
                    std::vector<Unit*>& units);

    bool isVisible(Point point);
    bool isVisible(Unit& u);
    Unit* findTarget(std::vector<Unit*>& units);
    void turnAction(std::vector<Unit*>& units, Map& map) override;

    bool addItem(std::shared_ptr<Item> type, int count = 1);
    std::map<std::string, int> getItems();
    bool useItem(const std::string& name);
    void clearStatuses();
    int  getBaseDamage();
    void setLevel(int lvl);
    void clearAbilities();
    void clearInventory();
};

#endif