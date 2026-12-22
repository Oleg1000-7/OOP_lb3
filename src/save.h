#ifndef SAVE_H
#define SAVE_H

#include "map.h"
#include "robot.h"
#include "factory.h"
#include "ability.h"
#include "item.h"
#include "status.h"
#include "levelgen.h"
#include <string>
#include <vector>
#include <memory>


template<typename Gen> class Game;


struct StatusRecord {
    std::string kind;
    std::vector<std::string> params;
};

struct AbilityRecord {
    std::string name;
    int level = 1;
};

struct ItemRecord {
    std::string name;
    int count = 0;
};

struct RobotRecord {
    int x = 0, y = 0;
    int hp = 0, maxHp = 0;
    int damage = 0;
    int energy = 0, maxEnergy = 0;
    int level = 0, xp = 0, xpToNext = 100;
    int speed = 0, visibilityRange = 5;
    std::vector<AbilityRecord> abilities;
    std::vector<StatusRecord>  statuses;
    std::vector<ItemRecord>    items;
};

struct FactoryRecord {
    int x = 0, y = 0;
    int hp = 0, maxHp = 0;
    int period = 0, turnsLeft = 0;
};

struct CellRecord {
    bool passable = true;
    int  difficulty = 0;
    bool discovered = false;
    std::vector<StatusRecord> statuses;
};

struct SaveHeader {
    int version = 1;
    std::string strategy;
    std::string levelFile;
    int levelCount = 0;
    int seed = 42;
    int currentLevel = 0;
    int turnNumber = 0;
    int mapSize = 0;
};

struct SaveSnapshot {
    SaveHeader header;
    std::vector<CellRecord> cells;
    RobotRecord player;
    std::vector<RobotRecord> enemies;
    std::vector<FactoryRecord> factories;
};

class SaveSystem {
public:
    static bool parseFile(const std::string& path, SaveSnapshot& out);
    static bool validate(SaveSnapshot& snap, std::string* error = nullptr);
    static std::string strategyOf(ILevelGenerator& gen);

    static std::shared_ptr<Item>         makeItemByName(const std::string& name);
    static std::shared_ptr<RobotAbility> makeAbilityByName(const std::string& name);
    static std::shared_ptr<RobotStatus>  makeStatus(StatusRecord& rec);
    static bool captureStatus(RobotStatus& s, StatusRecord& out);

    template<typename Gen>
    static bool save(Game<Gen>& game, const std::string& path);

    template<typename Gen>
    static bool restore(Game<Gen>& game, SaveSnapshot& snap);

private:
    template<typename Gen>
    static bool capture(Game<Gen>& game, SaveSnapshot& snap);

    static bool writeFile(const std::string& path, SaveSnapshot& snap);
};

template<typename Gen>
bool SaveSystem::save(Game<Gen>& game, const std::string& path) {
    SaveSnapshot snap;
    if (!capture(game, snap)) return false;
    return writeFile(path, snap);
}

template<typename Gen>
bool SaveSystem::capture(Game<Gen>& game, SaveSnapshot& snap) {
    snap.header.version = 1;
    snap.header.strategy = strategyOf(game.getGenerator());

    if (snap.header.strategy == "fixed") {
        if (auto* f = dynamic_cast<FileLevelGenerator*>(&game.getGenerator()))
            snap.header.levelFile = f->getFileName();
    } else if (snap.header.strategy == "random") {
        if (auto* r = dynamic_cast<RandomLevelGenerator*>(&game.getGenerator())) {
            snap.header.levelCount = r->getCount();
            snap.header.seed       = r->getSeed();
        }
    } else if (snap.header.strategy == "infinite") {
        if (auto* i = dynamic_cast<InfiniteLevelGenerator*>(&game.getGenerator()))
            snap.header.seed = i->getSeed();
    } else {
        return false;
    }

    snap.header.currentLevel = game.getCurrentLevel();
    snap.header.turnNumber   = game.getTurnNumber();

    // --- Map ---
    Map& map = game.getMap();
    int n = map.getSize();
    snap.header.mapSize = n;
    snap.cells.resize(n * n);

    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            Cell& c = map.getCell(x, y);
            CellRecord& cr = snap.cells[y * n + x];
            cr.passable   = c.isPassable();
            cr.difficulty = c.getDifficulty();
            cr.discovered = c.isDiscovered();
            for (auto& sp : c.getStatusEffects()) {
                StatusRecord sr;
                if (!captureStatus(*sp, sr)) return false;
                cr.statuses.push_back(std::move(sr));
            }
        }
    }

    // --- Player ---
    Robot& player = game.getPlayer();
    auto captureRobot = [](Robot& r, RobotRecord& out) -> bool {
        out.x = r.getPosition().x;
        out.y = r.getPosition().y;
        out.hp = r.getHealth();
        out.maxHp = r.getMaxHealth();
        out.damage = r.getBaseDamage();
        out.energy = r.getEnergy();
        out.maxEnergy = r.getMaxEnergy();
        out.level = r.getLevel();
        out.xp = r.getExperience();
        out.xpToNext = r.getLevelUpExperience();
        out.speed = r.getSpeed();
        out.visibilityRange = r.getVisibilityRange();

        for (auto& ab : r.getAbilities()) {
            AbilityRecord ar;
            ar.name = ab->getName();
            ar.level = ab->getLevel();
            out.abilities.push_back(std::move(ar));
        }
        for (auto& st : r.getStatuses()) {
            StatusRecord sr;
            if (!captureStatus(*st, sr)) return false;
            out.statuses.push_back(std::move(sr));
        }
        for (auto& [name, cnt] : r.getItems())
            out.items.push_back({name, cnt});
        return true;
    };

    if (!captureRobot(player, snap.player)) return false;

    // --- Enemies ---
    for (Unit* u : game.getUnits()) {
        if (!u || u == &player) continue;

        if (auto* f = dynamic_cast<Factory*>(u)) {
            FactoryRecord fr;
            fr.x = f->getPosition().x;
            fr.y = f->getPosition().y;
            fr.hp = f->getHealth();
            fr.maxHp = f->getMaxHealth();
            fr.period = f->getPeriod();
            fr.turnsLeft = f->getTurnsLeft();
            snap.factories.push_back(fr);
        } else if (auto* r = dynamic_cast<Robot*>(u)) {
            RobotRecord rr;
            if (!captureRobot(*r, rr)) return false;
            snap.enemies.push_back(std::move(rr));
        }
    }

    return true;
}

template<typename Gen>
bool SaveSystem::restore(Game<Gen>& game, SaveSnapshot& snap) {
    std::string err;
    if (!validate(snap, &err)) return false;
    if (snap.header.strategy != strategyOf(game.getGenerator())) return false;

    Map newMap(snap.header.mapSize);
    int n = snap.header.mapSize;
    for (int i = 0; i < (int)snap.cells.size(); ++i) {
        int x = i % n, y = i / n;
        CellRecord& cr = snap.cells[i];
        Cell& c = newMap.getCell(x, y);
        c.setPassable(cr.passable);
        c.setDiscovered(cr.discovered);
        c.setDifficulty(cr.difficulty);
        for (auto& sr : cr.statuses) {
            auto st = makeStatus(sr);
            if (!st) return false;
            c.addStatusEffect(std::move(st));
        }
    }

    auto buildRobot = [](RobotRecord& rec, Unit::Faction faction, bool isPlayer)
        -> std::unique_ptr<Robot> {
        auto r = std::make_unique<Robot>(
            faction, Point{rec.x, rec.y}, isPlayer,
            rec.maxHp, rec.speed, rec.damage, rec.maxEnergy, rec.visibilityRange
        );
        r->setHealth(rec.hp);
        r->setEnergy(rec.energy);
        r->setLevel(rec.level);
        r->setExperience(rec.xp);
        r->setLevelUpExperience(rec.xpToNext);

        for (auto& ar : rec.abilities) {
            auto ab = makeAbilityByName(ar.name);
            if (!ab) return nullptr;
            r->addAbility(ab);
            int idx = r->findAbilityIndex(ab->getType());
            for (int l = 1; l < ar.level; ++l)
                if (!r->upgradeAbility(idx)) break;
        }
        for (auto& sr : rec.statuses) {
            auto st = makeStatus(sr);
            if (!st) return nullptr;
            r->addStatus(st);
        }
        for (auto& ir : rec.items) {
            auto it = makeItemByName(ir.name);
            if (!it) return nullptr;
            r->addItem(std::move(it), ir.count);
        }
        return r;
    };

    auto player = buildRobot(snap.player, Unit::Faction::ALLY, true);
    if (!player) return false;

    std::vector<Unit*> newUnits;
    Robot* playerPtr = player.release();
    newUnits.push_back(playerPtr);

    for (auto& er : snap.enemies) {
        auto e = buildRobot(er, Unit::Faction::ENEMY, false);
        if (!e) {
            for (Unit* u : newUnits) delete u;
            return false;
        }
        newUnits.push_back(e.release());
    }

    for (auto& fr : snap.factories) {
        auto f = std::make_unique<Factory>(Point{fr.x, fr.y}, fr.period);
        f->setTurnsLeft(fr.turnsLeft);
        f->setMaxHealth(fr.maxHp);
        f->setHealth(fr.hp);
        newUnits.push_back(f.release());
    }

    game.replaceState(std::move(newMap), std::move(newUnits), playerPtr,
                      snap.header.currentLevel, snap.header.turnNumber);
    game.markRestored();
    return true;
}

#endif