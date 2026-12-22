#include "save.h"
#include <fstream>
#include <sstream>
#include <algorithm>


std::string quote(const std::string& s) { return "\"" + s + "\""; }

bool readQuoted(std::istringstream& iss, std::string& out) {
    iss >> std::ws;
    if (iss.peek() != '"') return false;
    iss.get();
    std::string s;
    char ch;
    while (iss.get(ch) && ch != '"') s += ch;
    out = s;
    return true;
}

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    size_t i = 0, n = line.size();
    while (i < n) {
        while (i < n && std::isspace(static_cast<unsigned char>(line[i]))) ++i;
        if (i >= n) break;
        if (line[i] == '"') {
            ++i;
            std::string tok;
            while (i < n && line[i] != '"') tok += line[i++];
            if (i < n) ++i;
            tokens.push_back(std::move(tok));
        } else {
            std::string tok;
            while (i < n && !std::isspace(static_cast<unsigned char>(line[i]))) tok += line[i++];
            tokens.push_back(std::move(tok));
        }
    }
    return tokens;
}

bool isIntToken(const std::string& s) {
    if (s.empty()) return false;
    size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
    if (i >= s.size()) return false;
    for (; i < s.size(); ++i)
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    return true;
}

bool parseStatusTokens(const std::vector<std::string>& toks, size_t start, StatusRecord& out) {
    if (start >= toks.size()) return false;
    std::string kind = toks[start];
    size_t idx = start + 1;

    if (kind == "Attack" && idx < toks.size() && toks[idx] == "Boost") {
        kind = "Attack Boost"; ++idx;
    } else if (kind == "Item" && idx < toks.size() && toks[idx] == "Gain") {
        kind = "Item Gain"; ++idx;
    }

    out.kind = kind;
    out.params.assign(toks.begin() + idx, toks.end());
    return true;
}

std::shared_ptr<Item> SaveSystem::makeItemByName(const std::string& name) {
    if (name == "Health Potion") return std::make_shared<HealthPotion>();
    if (name == "Energy Potion") return std::make_shared<EnergyPotion>();
    if (name == "Attack Boost")  return std::make_shared<AttackBoostItem>();
    return nullptr;
}

std::shared_ptr<RobotAbility> SaveSystem::makeAbilityByName(const std::string& name) {
    if (name == "Area Strike")   return std::make_shared<AreaStrikeAbility>();
    if (name == "Ranged Strike") return std::make_shared<RangedStrikeAbility>();
    if (name == "Heal")          return std::make_shared<HealAbility>();
    if (name == "Teleport")      return std::make_shared<TeleportAbility>();
    return nullptr;
}

std::shared_ptr<RobotStatus> SaveSystem::makeStatus(StatusRecord& rec) {
    if (rec.kind == "Slow") {
        int turns = rec.params.size() > 0 ? std::stoi(rec.params[0]) : 1;
        return std::make_shared<SlowStatus>(turns);
    }
    if (rec.kind == "Overload") return std::make_shared<OverloadStatus>();
    if (rec.kind == "Burning") {
        int turns = rec.params.size() > 0 ? std::stoi(rec.params[0]) : 3;
        int dmg   = rec.params.size() > 1 ? std::stoi(rec.params[1]) : BurningStatus::DEFAULT_DAMAGE;
        return std::make_shared<BurningStatus>(turns, dmg);
    }
    if (rec.kind == "Shield") {
        int amount = rec.params.size() > 0 ? std::stoi(rec.params[0]) : 0;
        return std::make_shared<ShieldStatus>(amount);
    }
    if (rec.kind == "Attack Boost") {
        int bonus = rec.params.size() > 0 ? std::stoi(rec.params[0]) : 10;
        int turns = rec.params.size() > 1 ? std::stoi(rec.params[1]) : 2;
        return std::make_shared<AttackBoostStatus>(bonus, turns);
    }
    if (rec.kind == "Item Gain") {
        if (rec.params.size() < 2) return nullptr;
        auto item = makeItemByName(rec.params[0]);
        if (!item) return nullptr;
        int cnt = std::stoi(rec.params[1]);
        return std::make_shared<ItemGainStatus>(std::move(item), cnt);
    }
    return nullptr;
}

bool SaveSystem::captureStatus(RobotStatus& s, StatusRecord& out) {
    std::string name = s.getName();
    out.kind = name;
    out.params.clear();

    if (auto* p = dynamic_cast<SlowStatus*>(&s)) {
        out.params.push_back(std::to_string(p->getTurnsLeft()));
        return true;
    }
    if (dynamic_cast<OverloadStatus*>(&s)) {
        return true;
    }
    if (auto* p = dynamic_cast<BurningStatus*>(&s)) {
        out.params.push_back(std::to_string(p->getTurnsLeft()));
        out.params.push_back(std::to_string(p->getDamagePerTurn()));
        return true;
    }
    if (auto* p = dynamic_cast<ShieldStatus*>(&s)) {
        out.params.push_back(std::to_string(p->getShieldAmount()));
        return true;
    }
    if (auto* p = dynamic_cast<AttackBoostStatus*>(&s)) {
        out.params.push_back(std::to_string(p->getBonus()));
        out.params.push_back(std::to_string(p->getTurnsLeft()));
        return true;
    }
    if (auto* p = dynamic_cast<ItemGainStatus*>(&s)) {
        auto item = p->getItem();
        if (!item) return false;
        out.params.push_back(item->getName());
        out.params.push_back(std::to_string(p->getCount()));
        return true;
    }
    return false;
}

std::string SaveSystem::strategyOf(ILevelGenerator& gen) {
    if (dynamic_cast<FileLevelGenerator*>(&gen))     return "fixed";
    if (dynamic_cast<RandomLevelGenerator*>(&gen))   return "random";
    if (dynamic_cast<InfiniteLevelGenerator*>(&gen)) return "infinite";
    return "";
}

bool SaveSystem::writeFile(const std::string& path, SaveSnapshot& snap) {
    std::ofstream out(path);
    if (!out) return false;

    out << "SAVE_VERSION " << snap.header.version << "\n"
        << "STRATEGY " << snap.header.strategy << "\n"
        << "SEED " << snap.header.seed << "\n"
        << "LEVEL_COUNT " << snap.header.levelCount << "\n"
        << "LEVEL_FILE " << quote(snap.header.levelFile) << "\n"
        << "CURRENT_LEVEL " << snap.header.currentLevel << "\n"
        << "TURN " << snap.header.turnNumber << "\n"
        << "MAP_SIZE " << snap.header.mapSize << "\n\n";

    auto writeStatus = [&](StatusRecord& sr, const char* prefix) {
        out << prefix << " " << quote(sr.kind);
        for (auto& p : sr.params) {
            bool numeric = !p.empty() &&
                std::all_of(p.begin(), p.end(), [](char c){
                    return std::isdigit(static_cast<unsigned char>(c)) || c == '-';
                });
            out << " " << (numeric ? p : quote(p));
        }
        out << "\n";
    };

    int n = snap.header.mapSize;
    for (int i = 0; i < (int)snap.cells.size(); ++i) {
        int x = i % n, y = i / n;
        CellRecord& cr = snap.cells[i];
        out << "CELL " << x << " " << y << " "
            << (cr.passable ? 1 : 0) << " "
            << cr.difficulty << " "
            << (cr.discovered ? 1 : 0) << "\n";

        for (auto& sr : cr.statuses) {
            out << "CELL_STATUS " << x << " " << y << " " << quote(sr.kind);
            for (auto& p : sr.params) {
                bool numeric = !p.empty() &&
                    std::all_of(p.begin(), p.end(), [](char c){
                        return std::isdigit(static_cast<unsigned char>(c)) || c == '-';
                    });
                out << " " << (numeric ? p : quote(p));
            }
            out << "\n";
        }
    }

    auto writeRobot = [&](RobotRecord& r, const char* tag) {
        out << tag << "\n"
            << "POS " << r.x << " " << r.y << "\n"
            << "HP " << r.hp << " " << r.maxHp << "\n"
            << "DAMAGE " << r.damage << "\n"
            << "ENERGY " << r.energy << " " << r.maxEnergy << "\n"
            << "LEVEL " << r.level << "\n"
            << "XP " << r.xp << " " << r.xpToNext << "\n"
            << "SPEED " << r.speed << "\n"
            << "VIS " << r.visibilityRange << "\n";
        for (auto& ar : r.abilities)
            out << "ABILITY " << quote(ar.name) << " " << ar.level << "\n";
        for (auto& ir : r.items)
            out << "ITEM " << quote(ir.name) << " " << ir.count << "\n";
        for (auto& sr : r.statuses) writeStatus(sr, "STATUS");
    };

    writeRobot(snap.player, "PLAYER");
    out << "\n";
    for (auto& e : snap.enemies) { writeRobot(e, "ENEMY"); out << "\n"; }

    for (auto& f : snap.factories) {
        out << "FACTORY\n"
            << "POS " << f.x << " " << f.y << "\n"
            << "HP " << f.hp << " " << f.maxHp << "\n"
            << "PERIOD " << f.period << "\n"
            << "TURNS_LEFT " << f.turnsLeft << "\n\n";
    }

    return true;
}

bool SaveSystem::parseFile(const std::string& path, SaveSnapshot& out) {
    std::ifstream in(path);
    if (!in) return false;

    out = SaveSnapshot{};

    enum class Ctx { Top, Player, Enemy, Factory };
    Ctx ctx = Ctx::Top;
    RobotRecord* curRobot = nullptr;
    FactoryRecord* curFactory = nullptr;

    std::string line;
    int lastCellX = -1, lastCellY = -1;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream iss(line);
        std::string key;
        if (!(iss >> key)) continue;

        if (key == "SAVE_VERSION") { iss >> out.header.version; continue; }
        if (key == "STRATEGY")     { iss >> out.header.strategy; continue; }
        if (key == "SEED")         { iss >> out.header.seed; continue; }
        if (key == "LEVEL_COUNT")  { iss >> out.header.levelCount; continue; }
        if (key == "LEVEL_FILE")   { readQuoted(iss, out.header.levelFile); continue; }
        if (key == "CURRENT_LEVEL"){ iss >> out.header.currentLevel; continue; }
        if (key == "TURN")         { iss >> out.header.turnNumber; continue; }
        if (key == "MAP_SIZE")     { iss >> out.header.mapSize; continue; }

        if (key == "CELL") {
            int x, y, pass, diff, disc;
            if (!(iss >> x >> y >> pass >> diff >> disc)) return false;
            if ((int)out.cells.size() <= y * out.header.mapSize + x) {
                int needed = y * out.header.mapSize + x + 1;
                if (out.cells.size() < (size_t)needed) out.cells.resize(needed);
            }
            CellRecord& cr = out.cells[y * out.header.mapSize + x];
            cr.passable = pass != 0;
            cr.difficulty = diff;
            cr.discovered = disc != 0;

            lastCellX = x;
            lastCellY = y;
            ctx = Ctx::Top;
            curRobot = nullptr; curFactory = nullptr;
            continue;
        }

        if (key == "CELL_STATUS") {
            auto toks = tokenize(line);
            size_t start = 1;
            int cx = lastCellX, cy = lastCellY;

            if (toks.size() >= 3 && isIntToken(toks[1]) && isIntToken(toks[2])) {
                cx = std::stoi(toks[1]);
                cy = std::stoi(toks[2]);
                start = 3;
            }

            StatusRecord sr;
            if (!parseStatusTokens(toks, start, sr)) return false;

            int idx = cy * out.header.mapSize + cx;
            if (idx < 0 || idx >= (int)out.cells.size()) return false;
            out.cells[idx].statuses.push_back(std::move(sr));
            continue;
        }

        if (key == "PLAYER")  { ctx = Ctx::Player;  curRobot = &out.player;    continue; }
        if (key == "ENEMY")   { ctx = Ctx::Enemy;   out.enemies.push_back({}); curRobot = &out.enemies.back(); continue; }
        if (key == "FACTORY") { ctx = Ctx::Factory; out.factories.push_back({}); curFactory = &out.factories.back(); continue; }

        if (ctx == Ctx::Player || ctx == Ctx::Enemy) {
            if (!curRobot) return false;
            if (key == "POS")    { iss >> curRobot->x >> curRobot->y; continue; }
            if (key == "HP")     { iss >> curRobot->hp >> curRobot->maxHp; continue; }
            if (key == "DAMAGE") { iss >> curRobot->damage; continue; }
            if (key == "ENERGY") { iss >> curRobot->energy >> curRobot->maxEnergy; continue; }
            if (key == "LEVEL")  { iss >> curRobot->level; continue; }
            if (key == "XP")     { iss >> curRobot->xp >> curRobot->xpToNext; continue; }
            if (key == "SPEED")  { iss >> curRobot->speed; continue; }
            if (key == "VIS")    { iss >> curRobot->visibilityRange; continue; }
            if (key == "ABILITY") {
                AbilityRecord ar;
                if (!readQuoted(iss, ar.name)) return false;
                iss >> ar.level;
                curRobot->abilities.push_back(std::move(ar));
                continue;
            }
            if (key == "ITEM") {
                ItemRecord ir;
                if (!readQuoted(iss, ir.name)) return false;
                iss >> ir.count;
                curRobot->items.push_back(std::move(ir));
                continue;
            }
            if (key == "STATUS") {
                auto toks = tokenize(line);
                StatusRecord sr;
                if (!parseStatusTokens(toks, 1, sr)) return false;
                curRobot->statuses.push_back(std::move(sr));
                continue;
            }
        }

        if (ctx == Ctx::Factory) {
            if (!curFactory) return false;
            if (key == "POS")        { iss >> curFactory->x >> curFactory->y; continue; }
            if (key == "HP")         { iss >> curFactory->hp >> curFactory->maxHp; continue; }
            if (key == "PERIOD")     { iss >> curFactory->period; continue; }
            if (key == "TURNS_LEFT") { iss >> curFactory->turnsLeft; continue; }
        }

        return false;
    }

    return validate(out);
}

bool SaveSystem::validate(SaveSnapshot& snap, std::string* err) {
    auto fail = [&](const std::string& msg) {
        if (err) *err = msg;
        return false;
    };

    if (snap.header.version != 1)            return fail("unsupported version");
    if (snap.header.strategy != "fixed" &&
        snap.header.strategy != "random" &&
        snap.header.strategy != "infinite")  return fail("unknown strategy");
    if (snap.header.mapSize <= 0 || snap.header.mapSize > 50)
                                             return fail("invalid map size");
    int n = snap.header.mapSize;
    if ((int)snap.cells.size() != n * n)     return fail("cell count mismatch");
    if (snap.header.currentLevel < 0)        return fail("negative level");
    if (snap.header.turnNumber < 0)          return fail("negative turn");

    if (snap.header.strategy == "random" && snap.header.levelCount <= 0)
                                             return fail("random strategy needs levelCount > 0");

    auto checkRobot = [&](RobotRecord& r) -> bool {
        if (r.x < 0 || r.x >= n || r.y < 0 || r.y >= n) return false;
        if (r.hp < 0 || r.maxHp <= 0 || r.hp > r.maxHp)  return false;
        if (r.energy < 0 || r.maxEnergy < 0 || r.energy > r.maxEnergy) return false;
        if (r.level < 0 || r.xp < 0) return false;
        if (r.speed <= 0 || r.visibilityRange <= 0) return false;

        for (auto& ar : r.abilities) {
            if (!makeAbilityByName(ar.name)) return false;
            if (ar.level < 1) return false;
        }
        for (auto& ir : r.items) {
            if (!makeItemByName(ir.name)) return false;
            if (ir.count <= 0) return false;
        }
        for (auto& sr : r.statuses) {
            if (!makeStatus(sr)) return false;
        }
        return true;
    };

    if (!checkRobot(snap.player)) return fail("invalid player");
    for (auto& e : snap.enemies) if (!checkRobot(e)) return fail("invalid enemy");

    for (auto& f : snap.factories) {
        if (f.x < 0 || f.x >= n || f.y < 0 || f.y >= n) return fail("invalid factory pos");
        if (f.hp < 0 || f.maxHp <= 0 || f.hp > f.maxHp)  return fail("invalid factory hp");
        if (f.period <= 0 || f.turnsLeft < 0) return fail("invalid factory timing");
    }

    for (auto& cr : snap.cells) {
        for (auto& sr : cr.statuses)
            if (!makeStatus(sr)) return fail("invalid cell status: " + sr.kind);
    }

    return true;
}