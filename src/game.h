#ifndef GAME_H
#define GAME_H

#include "save.h"
#include "map.h"
#include "robot.h"
#include "factory.h"
#include "levelgen.h"
#include <vector>
#include <memory>
#include "command.h"

template<typename Gen>
class Game {
public:
    enum class State { RUNNING, WON, LOST };

    struct CommandResult {
        enum class Kind { Continue, ContinueRedraw, TurnEnded } kind = Kind::Continue;
        std::string error_message;
    };

private:
    Gen generator_;
    Map map_;
    std::vector<Unit*> units_;
    Robot* player_;
    int currentLevel_ = 0;
    int turnNumber_ = 0;
    State state_ = State::RUNNING;
    bool restored_ = false;

    std::vector<std::string>               pendingUpgradeOptions_;
    std::vector<RobotAbility::AbilityType> pendingUpgradeTypes_;
    std::vector<bool>                      pendingUpgradeIsUpgrade_;

    void applyConfig(LevelConfig& cfg);
    void resetPlayerForNewLevel();
    void computerTurn();
    void regenerateEnergy();
    void checkWinCondition();
    void removeDeadUnits();
    void rebuildUpgradeOptions();

public:
    explicit Game(Gen gen);
    ~Game();
    Game(Game&) = delete;
    Game& operator=(Game&) = delete;
    Game(Game&&) noexcept = default;
    Game& operator=(Game&&) noexcept = default;

    void beginLevel();
    void advanceToNextLevel();
    bool consumeRestored();

    void startPlayerTurn();
    CommandResult applyCommand(Command& cmd);
    void endPlayerTurn();

    bool hasPendingUpgrade() {
        if (player_->getPendingUpgrades() <= 0) return false;
        if (pendingUpgradeOptions_.empty()) rebuildUpgradeOptions();
        return true;
    }
    std::vector<std::string>& getUpgradeOptions() { return pendingUpgradeOptions_; }
    void applyUpgradeChoice(int index);

    Map& getMap() { return map_; }
    std::vector<Unit*>& getUnits() { return units_; }
    Robot& getPlayer() { return *player_; }
    int getTurnNumber() { return turnNumber_; }
    int getCurrentLevel() { return currentLevel_; }
    int getLevelCount() { return generator_.getLevelCount(); }
    State getState() { return state_; }
    Gen& getGenerator() { return generator_; }

    void replaceState(Map&& newMap, std::vector<Unit*> newUnits, Robot* newPlayer,
                      int newLevel, int newTurn) {
        for (Unit* u : units_) delete u;
        units_ = std::move(newUnits);
        map_ = std::move(newMap);
        player_ = newPlayer;
        currentLevel_ = newLevel;
        turnNumber_ = newTurn;
        state_ = State::RUNNING;
        restored_ = true;
    }
    void markRestored() { restored_ = true; }

    void spawnEnemy(Point pos, int rank = 0);
    void spawnAlly(Point pos);
    void spawnFactory(Point pos);
};

template<typename Gen>
Game<Gen>::Game(Gen gen) : generator_(std::move(gen)), map_(1) {
    player_ = new Robot(Unit::Faction::ALLY, {0, 0}, true);
    player_->addAbility(std::make_shared<AreaStrikeAbility>());
    units_.push_back(player_);
}

template<typename Gen>
Game<Gen>::~Game() { for (Unit* u : units_) delete u; units_.clear(); }

template<typename Gen>
bool Game<Gen>::consumeRestored() { bool r = restored_; restored_ = false; return r; }

template<typename Gen>
void Game<Gen>::beginLevel() {
    LevelConfig cfg = generator_.generateLevel(currentLevel_);
    applyConfig(cfg);
    state_ = State::RUNNING;
}

template<typename Gen>
void Game<Gen>::advanceToNextLevel() {
    currentLevel_++;
    resetPlayerForNewLevel();
}

template<typename Gen>
void Game<Gen>::startPlayerTurn() {
    player_->processStatusTurnStart();
    if (!player_->isAlive()) { checkWinCondition(); return; }
    removeDeadUnits();
}

template<typename Gen>
typename Game<Gen>::CommandResult Game<Gen>::applyCommand(Command& cmd) {
    CommandResult r;
    switch (cmd.type) {
    case CommandType::MOVE:
        player_->move({cmd.target.x, -cmd.target.y}, map_, units_);
        r.kind = CommandResult::Kind::TurnEnded;
        return r;

    case CommandType::CAST: {
        auto& abilities = player_->getAbilities();
        if (cmd.abilityInd < 0 || (size_t)cmd.abilityInd >= abilities.size()) {
            r.error_message = "No such ability"; return r;
        }
        if (player_->useAbility(cmd.abilityInd, cmd.target, map_, units_)) {
            removeDeadUnits();
            r.kind = CommandResult::Kind::ContinueRedraw;
        } else {
            r.error_message = "Cannot use this ability";
        }
        return r;
    }
    case CommandType::USE_ITEM:
        if (player_->useItem(cmd.itemName))
            r.kind = CommandResult::Kind::ContinueRedraw;
        else
            r.error_message = "Cannot use this item";
        return r;

    default:
        return r;
    }
}

template<typename Gen>
void Game<Gen>::endPlayerTurn() {
    player_->processStatusTurnEnd();
    computerTurn();
    removeDeadUnits();
    regenerateEnergy();
    checkWinCondition();
    turnNumber_++;
}

template<typename Gen>
void Game<Gen>::rebuildUpgradeOptions() {
    pendingUpgradeOptions_.clear();
    pendingUpgradeTypes_.clear();
    pendingUpgradeIsUpgrade_.clear();

    RobotAbility::AbilityType all[] = {
        RobotAbility::AbilityType::AREA_STRIKE,
        RobotAbility::AbilityType::RANGED_STRIKE,
        RobotAbility::AbilityType::HEAL,
        RobotAbility::AbilityType::TELEPORT
    };
    for (auto t : all) {
        int idx = player_->findAbilityIndex(t);
        if (idx < 0) {
            pendingUpgradeOptions_.push_back(std::string("Learn ") + abilityName(t));
            pendingUpgradeTypes_.push_back(t);
            pendingUpgradeIsUpgrade_.push_back(false);
        } else {
            auto& ab = player_->getAbilities()[idx];
            if (ab->canUpgrade()) {
                pendingUpgradeOptions_.push_back(
                    std::string("Upgrade ") + abilityName(t) +
                    " (Lv " + std::to_string(ab->getLevel()) + " -> " +
                    std::to_string(ab->getLevel() + 1) + "): " + ab->getUpgradeDescription());
                pendingUpgradeTypes_.push_back(t);
                pendingUpgradeIsUpgrade_.push_back(true);
            }
        }
    }
}

template<typename Gen>
void Game<Gen>::applyUpgradeChoice(int index) {
    if (index < 0 || index >= (int)pendingUpgradeOptions_.size()) return;

    if (pendingUpgradeIsUpgrade_[index]) {
        int idx = player_->findAbilityIndex(pendingUpgradeTypes_[index]);
        player_->upgradeAbility(idx);
    } else {
        player_->learnAbility(makeAbility(pendingUpgradeTypes_[index]));
    }

    if (player_->getPendingUpgrades() > 0)
        rebuildUpgradeOptions();
    else
        pendingUpgradeOptions_.clear();
}

template<typename Gen>
void Game<Gen>::applyConfig(LevelConfig& cfg) {
    map_ = Map(cfg.mapSize);
    map_.generateStatusEffects();

    for (auto it = units_.begin(); it != units_.end(); ) {
        if (*it != player_) { delete *it; it = units_.erase(it); }
        else ++it;
    }

    for (Point p : cfg.impassable) map_.getCell(p).setPassable(false);
    for (auto& it : cfg.items) map_.getCell(it.pos).setItem(it.item, it.count);

    player_->setPosition(cfg.playerStart);
    player_->updateVisibility(map_);

    for (auto& e : cfg.enemies) spawnEnemy(e.pos, e.rank);
    for (Point f : cfg.factories) spawnFactory(f);
}

template<typename Gen>
void Game<Gen>::resetPlayerForNewLevel() {
    player_->setEnergy(player_->getMaxEnergy());
    player_->clearStatuses();
}

template<typename Gen>
void Game<Gen>::spawnEnemy(Point pos, int rank) {
    int hp  = Unit::START_HEALTH + rank * 10;
    int dmg = Robot::START_DAMAGE + rank * 10;
    int spd = Unit::START_SPEED  + rank;
    Robot* e = new Robot(Unit::Faction::ENEMY, pos, false, hp, spd, dmg);
    units_.push_back(e);
}

template<typename Gen>
void Game<Gen>::computerTurn() {
    std::vector<Unit*> spawned;

    for (Unit* u : units_) {
        if (!u->isAlive() || u->isPlayer()) continue;

        auto* factory_ptr = dynamic_cast<Factory*>(u);
        if (factory_ptr) {
            if (factory_ptr->isReady())
                factory_ptr->trySpawnRobot(map_, units_, spawned);
            else
                factory_ptr->turnAction(units_, map_);
        } else {
            Robot* r = static_cast<Robot*>(u);
            r->processStatusTurnStart();
            if (!r->isAlive()) continue;
            r->turnAction(units_, map_);
            r->processStatusTurnEnd();
        }
    }

    units_.insert(units_.end(), spawned.begin(), spawned.end());
}

template<typename Gen>
void Game<Gen>::regenerateEnergy() {
    for (Unit* u : units_) {
        if (typeid(*u) != typeid(Robot)) continue;
        auto* r = static_cast<Robot*>(u);
        if (r->isAlive())
            r->addEnergy(1 + (int)r->getMaxEnergy() / 4);
    }
}

template<typename Gen>
void Game<Gen>::checkWinCondition() {
    bool anyEnemyAlive = false;
    for (Unit* u : units_) {
        if (u->getFaction() == Unit::Faction::ENEMY && u->isAlive()) {
            anyEnemyAlive = true;
            break;
        }
    }
    if (!anyEnemyAlive && player_->isAlive())
        state_ = State::WON;
    if (!player_->isAlive())
        state_ = State::LOST;
}

template<typename Gen>
void Game<Gen>::removeDeadUnits() {
    auto it = units_.begin();
    while (it != units_.end()) {
        Unit* u = *it;
        if (!u->isAlive() && u != player_) {
            delete u;
            it = units_.erase(it);
        } else {
            ++it;
        }
    }
}



template<typename Gen>
void Game<Gen>::spawnAlly(Point pos) {
    Robot* a = new Robot(Unit::Faction::ALLY, pos);
    units_.push_back(a);
}

template<typename Gen>
void Game<Gen>::spawnFactory(Point pos) {
    Factory* f = new Factory(pos);
    units_.push_back(f);
}

#endif