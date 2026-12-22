#include "levelgen.h"
#include "item.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cstdlib>
#include <algorithm>


FileLevelGenerator::FileLevelGenerator(const std::string& filename): fileName_(filename) {
    std::ifstream in(filename);
    if (!in) throw std::runtime_error("Cannot open level file: " + filename);

    while (true) {
        LevelConfig cfg = parseLevel(in);
        if (cfg.mapSize == 0) break;
        levels_.push_back(std::move(cfg));
    }
}

const std::string& FileLevelGenerator::getFileName() { return fileName_; }

LevelConfig FileLevelGenerator::parseLevel(std::istream& in) {
    LevelConfig cfg;
    cfg.mapSize = 0;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (line == "END") break;

        std::istringstream iss(line);
        std::string key;
        iss >> key;
        if (!iss) continue;

        if (key == "size") {
            iss >> cfg.mapSize;
            if (!cfg.mapSize) cfg.mapSize = 20;
        }
        else if (key == "player") {
            iss >> cfg.playerStart.x >> cfg.playerStart.y;
        }
        else if (key == "enemy") {
            EnemySpawn e;
            iss >> e.pos.x >> e.pos.y >> e.rank;
            cfg.enemies.push_back(e);
        }
        else if (key == "factory") {
            Point p;
            iss >> p.x >> p.y;
            cfg.factories.push_back(p);
        }
        else if (key == "impassable") {
            Point p;
            iss >> p.x >> p.y;
            cfg.impassable.push_back(p);
        }
        else if (key == "item") {
            ItemSpawn it;
            std::string type;
            iss >> it.pos.x >> it.pos.y >> type >> it.count;
            if (type == "health")      it.item = std::make_shared<HealthPotion>();
            else if (type == "energy") it.item = std::make_shared<EnergyPotion>();
            else if (type == "attack") it.item = std::make_shared<AttackBoostItem>();
            if (it.item) cfg.items.push_back(it);
        }
        else if (key == "status_density") {
            iss >> cfg.statusDensityPercent;
        }
    }
    return cfg;
}

LevelConfig FileLevelGenerator::generateLevel(int levelIndex) {
    if (levelIndex < 0 || levelIndex >= (int)levels_.size())
        throw std::out_of_range("Level index out of range");
    return levels_[levelIndex];
}

int RandomLevelGenerator::getCount() { return count_; }
int RandomLevelGenerator::getSeed() { return seed_;  }

RandomLevelGenerator::RandomLevelGenerator(int count, int seed)
    : count_(count), seed_(seed) {}

LevelConfig RandomLevelGenerator::generateLevel(int levelIndex) {
    std::srand(seed_ + levelIndex * 7919);
    LevelConfig cfg;

    cfg.mapSize = 20 + std::min(levelIndex, 10);
    cfg.playerStart = {0, cfg.mapSize - 1};

    int enemyCount = 3 + levelIndex;
    int enemyRank  = levelIndex;
    for (int i = 0; i < enemyCount; ++i) {
        Point p{std::rand() % cfg.mapSize, std::rand() % cfg.mapSize};
        if (p == cfg.playerStart) continue;
        cfg.enemies.push_back({p, enemyRank});
    }

    if (levelIndex >= 1) {
        Point fp{cfg.mapSize - 3, cfg.mapSize / 2};
        cfg.factories.push_back(fp);
    }

    int obsCount = 5 + 3 * levelIndex;
    for (int i = 0; i < obsCount; ++i) {
        Point p{std::rand() % cfg.mapSize, std::rand() % cfg.mapSize};
        if (p == cfg.playerStart) continue;
        cfg.impassable.push_back(p);
    }

    for (int i = 0; i < 3; ++i) {
        ItemSpawn it;
        it.pos = {std::rand() % cfg.mapSize, std::rand() % cfg.mapSize};
        if (it.pos == cfg.playerStart) continue;
        switch (std::rand() % 3) {
        case 0: it.item = std::make_shared<HealthPotion>();    break;
        case 1: it.item = std::make_shared<EnergyPotion>();    break;
        case 2: it.item = std::make_shared<AttackBoostItem>(); break;
        }
        cfg.items.push_back(it);
    }

    cfg.statusDensityPercent = 10 + 5 * levelIndex;
    return cfg;
}

InfiniteLevelGenerator::InfiniteLevelGenerator(int seed)
    : seed_(seed) {}