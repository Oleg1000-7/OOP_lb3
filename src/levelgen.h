#ifndef LEVELGEN_H
#define LEVELGEN_H

#include "map.h"
#include "item.h"
#include <memory>
#include <vector>
#include <string>
#include <istream>

struct EnemySpawn {
    Point pos;
    int rank = 0;
};

struct ItemSpawn {
    Point pos;
    std::shared_ptr<Item> item;
    int count = 1;
};

struct LevelConfig {
    int mapSize = 0;
    Point playerStart{0, 0};
    std::vector<EnemySpawn> enemies;
    std::vector<Point> factories;
    std::vector<Point> impassable;
    std::vector<ItemSpawn> items;
    int statusDensityPercent = 10;
};

class ILevelGenerator {
public:
    virtual ~ILevelGenerator() = default;
    virtual int getLevelCount() = 0;
    virtual LevelConfig generateLevel(int levelIndex) = 0;
};

class FileLevelGenerator : public ILevelGenerator {
    std::string fileName_;
    std::vector<LevelConfig> levels_;
    static LevelConfig parseLevel(std::istream& in);
public:
    explicit FileLevelGenerator(const std::string& filename);
    int getLevelCount() override { return (int)levels_.size(); }
    LevelConfig generateLevel(int levelIndex) override;
    const std::string& getFileName();
};

class RandomLevelGenerator : public ILevelGenerator {
    int count_;
    int seed_;
public:
    explicit RandomLevelGenerator(int count, int seed = 42);
    int getLevelCount() override { return count_; }
    LevelConfig generateLevel(int levelIndex) override;
    int getCount();
    int getSeed();
};

class InfiniteLevelGenerator : public ILevelGenerator {
    int seed_;
public:
    explicit InfiniteLevelGenerator(int seed = 42);
    int getLevelCount() override { return -1; }
    LevelConfig generateLevel(int levelIndex) override {
        RandomLevelGenerator tmp(1, seed_ + levelIndex);
        return tmp.generateLevel(0);
    }
    int getSeed() { return seed_; }
};

#endif