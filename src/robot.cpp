#include "robot.h"
#include "factory.h"
#include "status.h"
#include <memory>
#include <vector>


Robot::Robot(Faction faction, Point position, bool isPlayer,
             int maxHealth, int speed, int damage,
             int maxEnergy, int visibilityRange)
    : Unit(faction, position, isPlayer, maxHealth, speed),
      damage(damage), energy(maxEnergy), maxEnergy(maxEnergy),
      experience(0), levelUpExperience(EXPERIENCE_UP), level(0),
      visibilityRange(visibilityRange) {}

int Robot::getDamage() {
    int dmg = damage;
    for (std::shared_ptr<RobotStatus>& s : statuses)
        if (auto* boost = dynamic_cast<AttackBoostStatus*>(s.get()))
            dmg += boost->getBonus();
    return dmg;
}
int Robot::getEnergy(){ return energy; }
int Robot::getMaxEnergy(){ return maxEnergy; }
int Robot::getExperience(){ return experience; }
int Robot::getLevelUpExperience(){ return levelUpExperience; }
int Robot::getLevel(){ return level; }
int Robot::getVisibilityRange(){ return visibilityRange; }
std::vector<std::shared_ptr<RobotAbility>>& Robot::getAbilities(){
    return abilities;
}
int Robot::getPendingUpgrades() { return pendingUpgrades; }
int Robot::findAbilityIndex(RobotAbility::AbilityType type) {
    for (std::size_t i = 0; i < abilities.size(); ++i)
        if (abilities[i]->getType() == type)
            return static_cast<int>(i);
    return -1;
}

void Robot::setDamage(int damage){
    if (damage < START_DAMAGE) this->damage = START_DAMAGE;
    else this->damage = damage;
}

void Robot::setEnergy(int energy){
    if (energy < 0) this->energy = 0;
    else if (energy > maxEnergy) this->energy = maxEnergy;
    else this->energy = energy;
}

void Robot::setMaxEnergy(int maxEnergy){
    if (maxEnergy < 0) this->maxEnergy = 0;
    else this->maxEnergy = maxEnergy;
}

void Robot::setExperience(int experience){
    if (experience < 0) this->experience = 0;
    else this->experience = experience;
}

void Robot::setLevelUpExperience(int levelUpExperience){
    if (levelUpExperience < 0) this->levelUpExperience = 0;
    else this->levelUpExperience = levelUpExperience;
}

void Robot::setVisibilityRange(int visRange){
    if (visRange < START_VISIBILITY_RANGE) visibilityRange = START_VISIBILITY_RANGE;
    else visibilityRange = visRange;
}

bool Robot::learnAbility(std::shared_ptr<RobotAbility> ability) {
    if (!ability) return false;
    abilities.push_back(std::move(ability));
    if (pendingUpgrades > 0) --pendingUpgrades;
    return true;
}

void Robot::addEnergy(int energy){
    setEnergy(this->energy + energy);
}

void Robot::addExperience(int experience){
    setExperience(this->experience + EXPERIENCE_UP);
    if (this->experience >= levelUpExperience){
        levelUp();
    }
}

void Robot::addAbility(std::shared_ptr<RobotAbility> ability) {
    if (!ability)
        return;
    abilities.push_back(std::move(ability));
}   

bool Robot::upgradeAbility(int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= abilities.size())
        return false;
    if (!abilities[index]->canUpgrade())
        return false;
    abilities[index]->upgrade();
    if (pendingUpgrades > 0) --pendingUpgrades;
    return true;
}

void Robot::levelUp(){
    level++;
    setExperience(getExperience() - getLevelUpExperience());
    setLevelUpExperience(getLevelUpExperience() + EXPERIENCE_UP);
    setMaxHealth(getMaxHealth() + HEALTH_UP);
    setHealth(getMaxHealth());
    setDamage(getDamage() + DAMAGE_UP);
    setMaxEnergy(getMaxEnergy() + 1);
    setEnergy(getMaxEnergy());
    setSpeed(getSpeed() + 1);

    if (isPlayer())
        ++pendingUpgrades;
}

void Robot::move(Point step, Map& map, std::vector<Unit*>& units){
    if (isSlowed()) return; 
    int dist = (int)std::sqrt((double)(step.x*step.x + step.y*step.y));
    if (dist == 0) return;

    Point current = position;
    int sumDifficulty = 0;

    for (int i = 1; i <= dist; i++){
        int nx = (int)std::lround(position.x + ((double)step.x * i / dist));
        int ny = (int)std::lround(position.y + ((double)step.y * i / dist));
        Point target{nx, ny};

        target.x = std::max(target.x, 0);
        target.y = std::max(target.y, 0);
        target.x = std::min(target.x, map.getSize() - 1);
        target.y = std::min(target.y, map.getSize() - 1);

        Cell& destCell = map.getCell(target);
        sumDifficulty += destCell.getDifficulty();  
        if (sumDifficulty > speed) break;
        
        bool empty = true;
        for (auto u : units){
            Factory* factory_ptr = dynamic_cast<Factory*>(u);
            if (factory_ptr){
                std::vector<Point> points = factory_ptr->getOccupied();
                for (Point p : points){
                    if (p == target){
                        empty = false;
                        break;
                    }
                }
            }
            else if (u->getPosition() == target){
                empty = false;
                break;
            }
        }

        if (!empty){
            Unit* other = nullptr;
            for(Unit* u : units){
                Factory* factory_ptr = dynamic_cast<Factory*>(u);
                if (factory_ptr){
                    std::vector<Point> points = factory_ptr->getOccupied();
                    for (Point p : points){
                        if (p == target){
                            other = u;
                            break;
                        }
                    }
                }
                else if (u->isAlive() && u->getPosition() == target){
                    other = u;
                    break;
                }
            };
            if (other != nullptr){
                interact(*other);
                if (other->isAlive()) break;

                break;
            }
        }

        if (destCell.isPassable()){
            current = target;

            if (destCell.hasStatusEffects()) {
                destCell.applyStatusEffectsTo(*this);
                if (isSlowed()) break;
            }
        }
    }

    position = current;

    if (this->getFaction() == Unit::Faction::ALLY)
        updateVisibility(map);
}

void Robot::move(Robot& target, Map& map, std::vector<Unit*>& units){
    move(target.getPosition() - this->getPosition(), map, units);
}

void Robot::updateVisibility(Map& map){
    int left = std::max(0, position.x - visibilityRange);
    int right = std::min(position.x + visibilityRange, map.getSize() - 1);
    int top = std::max(0, position.y - visibilityRange);
    int bottom = std::min(position.y + visibilityRange, map.getSize() - 1);

    for (int y = top; y <= bottom; y++){
        for (int x = left; x <= right; x++){
            Point p{x, y};
            if (isVisible(p))
                map.getCell(p).setDiscovered(true);
        }
    }
}

void Robot::interact(Unit& other){
    if (other.getFaction() == this->getFaction())
        heal(other);
    else
        makeDamage(other);
}

void Robot::heal(Unit& other){
    other.addHealth(HEAL * level);
}

void Robot::makeDamage(Unit& other, int* dmg){
    int amount = (dmg == nullptr) ? getDamage() : *dmg;
    other.takeDamage(amount);
    if (!other.isAlive()){
        this->addExperience(EXPERIENCE_UP);
        if (this->isPlayer()) {
            std::shared_ptr<Item> item;
            switch (std::rand() % 3) {
                case 0: item = std::make_shared<HealthPotion>(); break;
                case 1: item = std::make_shared<EnergyPotion>(); break;
                case 2: item = std::make_shared<AttackBoostItem>(); break;
            }
            addStatus(std::make_shared<ItemGainStatus>(item, 1));
        }
    }
}

bool Robot::useAbility(int index, Point target, Map& map, std::vector<Unit*>& units){
        if (!isAlive() || index < 0 || static_cast<std::size_t>(index) >= abilities.size())
            return false;

        for (auto it = statuses.begin(); it != statuses.end(); ++it) {
            if ((*it)->blocksAbilityUse()) {
                statuses.erase(it);
                return false;
            }
        }

        RobotAbility& ability = *abilities[index];

        if (!ability.canUse(*this, target, map, units))
            return false;
        
        if (getEnergy() >= ability.getEnergy()){
            addEnergy(-ability.getEnergy());
            ability.use(*this, target, map, units);
            return true;
        }
        
        return false;
}

bool Robot::isVisible(Point point){
    Point distance = this->getPosition() - point;
    return std::sqrt((double)(distance.x*distance.x + distance.y*distance.y)) <= visibilityRange;
}

bool Robot::isVisible(Unit& u){
    return isVisible(u.getPosition());
}

Unit* Robot::findTarget(std::vector<Unit*>& units){
    Unit* target = nullptr;
    double minDist = 0;

    for (Unit* u : units){
        if (!u->isAlive() || !isVisible(*u)) continue;
        if (u->getFaction() == this->getFaction()) continue;

        Point diff{0, 0};
        Point curr_pos = this->getPosition();
        Factory* factory_ptr = dynamic_cast<Factory*>(u);
        if (factory_ptr){
            std::vector<Point> points = factory_ptr->getOccupied();
            for (Point p : points){
                p -= curr_pos;
                if (diff == Point{0, 0} || diff.length() > p.length())
                    diff = p;
            }
        }
        else 
            diff = u->getPosition() - curr_pos;
            
        double distance = std::sqrt((double)(diff.x*diff.x + diff.y*diff.y));

        if (target == nullptr || distance < minDist){
            target = u;
            minDist = distance;
        }
    }
    return target;
}

void Robot::turnAction(std::vector<Unit*>& units, Map& map){
    Point destination;
    Unit* target = findTarget(units);

    if (target == nullptr){
        destination = { (rand() % 3) - 1, (rand() % 3) - 1 };
    }
    else
        destination = target->getPosition() - getPosition();

    move(destination, map, units);
}

void Robot::addStatus(std::shared_ptr<RobotStatus> status) {
    if (!status) return;
    for (auto& existing : statuses) {
        if (existing->canMerge(*status)) {
            existing->merge(*status);
            return;
        }
    }
    statuses.push_back(std::move(status));
}

std::vector<std::shared_ptr<RobotStatus>>& Robot::getStatuses() {
    return statuses;
}

bool Robot::isSlowed() {
    for (auto& s : statuses)
        if (s->blocksMovement()) return true;
    return false;
}

void Robot::processStatusTurnStart() {
    std::size_t i = 0;
    while (i < statuses.size()) {
        RobotStatus* current = statuses[i].get();
        current->onTurnStart(*this);

        if (i < statuses.size() && statuses[i].get() == current)
            ++i;
    }
}

void Robot::processStatusTurnEnd() {
    for (auto& s : statuses) s->onTurnEnd(*this);
    for (auto it = statuses.begin(); it != statuses.end(); ) {
        if ((*it)->isExpired())
            it = statuses.erase(it);
        else
            ++it;
    }
}

void Robot::takeDamage(int amount) {
    if (amount <= 0) return;
    for (auto& s : statuses) {
        if (typeid(*s) == typeid(ShieldStatus))
            amount = ((ShieldStatus*)(s.get()))->absorbDamage(amount);
        if (amount <= 0) break;
    }

    for (auto it = statuses.begin(); it != statuses.end(); ) {
        if ((*it)->isExpired())
            it = statuses.erase(it);
        else
            ++it;
    }

    if (amount > 0) Unit::addHealth(-amount);
}

bool Robot::addItem(std::shared_ptr<Item> item, int count) {
    if (!item || count <= 0) return false;
    if (!isPlayer()) return false;

    auto& stack = inventory[item->getName()];
    if (!stack.prototype) stack.prototype = std::move(item);
    stack.count += count;
    return true;
}

std::map<std::string, int> Robot::getItems() {
    std::map<std::string, int> result;
    for (auto& [name, stack] : inventory)
        result[name] = stack.count;
    return result;
}

bool Robot::useItem(const std::string& name) {
    if (!isPlayer() || !isAlive()) return false;
    auto it = inventory.find(name);
    if (it == inventory.end() || it->second.count <= 0) return false;

    if (!it->second.prototype->use(*this)) return false;

    if (--it->second.count == 0) inventory.erase(it);
    return true;
}

void Robot::clearStatuses() { statuses.clear(); }
int  Robot::getBaseDamage() { return damage; }
void Robot::setLevel(int lvl) { this->level = lvl > 0 ? lvl : 0; }
void Robot::clearAbilities() { abilities.clear(); }
void Robot::clearInventory() { inventory.clear(); }