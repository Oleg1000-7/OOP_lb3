#include "render.h"
#include "robot.h"
#include "factory.h"
#include <vector>


void Renderer::draw(Map& map, std::vector<Unit*>& units, Robot& player, int turnNumber) {
    int n = map.getSize();
    std::vector<std::vector<char>> symbol(n, std::vector<char>(n, '%'));

    int totalBits = n * n;
    int words = (totalBits + 63) / 64;
    std::vector<uint64_t> visibleMask(words, 0);

    for (Unit* u : units) {
        if (!u || !u->isAlive()) continue;
        if (typeid(*u) != typeid(Robot)) continue;
        if (u->getFaction() != Unit::Faction::ALLY) continue;

        Robot* r = static_cast<Robot*>(u);
        Point pos = r->getPosition();
        int vr  = r->getVisibilityRange();

        int x0 = std::max(0, pos.x - vr);
        int x1 = std::min(n - 1, pos.x + vr);
        int y0 = std::max(0, pos.y - vr);
        int y1 = std::min(n - 1, pos.y + vr);

        for (int y = y0; y <= y1; ++y) {
            int rowBase = y * n;
            for (int x = x0; x <= x1; ++x) {
                int idx = rowBase + x;
                uint64_t bit = uint64_t(1) << (idx & 63);

                if (visibleMask[idx >> 6] & bit) continue;

                if (r->isVisible({x, y}))
                    visibleMask[idx >> 6] |= bit;
            }
        }
    }

    for (int y = 0; y < n; ++y) {
        int rowBase = y * n;
        for (int x = 0; x < n; ++x) {
            Point p{x, y};
            Cell& c = map.getCell(p);

            int idx = rowBase + x;
            bool isVisible = (visibleMask[idx >> 6] >> (idx & 63)) & 1ULL;

            if (!c.isDiscovered())
                symbol[y][x] = '%';
            else if (!c.isPassable())
                symbol[y][x] = '#';
            else if (c.hasItem() && isVisible)
                symbol[y][x] = '$';
            else
                symbol[y][x] = '.';
        }
    }

    for (Unit* u : units){
        if (!u || !u->isAlive()) continue;
        Point pos = u->getPosition();
        Cell& c = map.getCell(pos);
        if (!c.isDiscovered()) continue;

        if (typeid(*u) == typeid(Robot)){
            if (u->isPlayer())
                symbol[pos.y][pos.x] = 'O';
            else if (u->getFaction() == Robot::Faction::ALLY)
                symbol[pos.y][pos.x] = '@';
            else if (u->getFaction() == Robot::Faction::ENEMY){
                int idx = pos.y * n + pos.x;
                if (!((visibleMask[idx >> 6] >> (idx & 63)) & 1ULL)) continue;
                symbol[pos.y][pos.x] = 'X';
            }
        }
        else if (typeid(*u) == typeid(Factory)){
            std::vector<Point> occupied = u->getOccupied();
            for (Point p : occupied){
                symbol[p.y][p.x] = 'F';
            }
        }
    }

    for (int y = 0; y < n; y++) {
        int rowBase = y * n;
        for (int x = 0; x < n; x++) {
            Point p{x, y};
            Cell& c = map.getCell(p);
            char sym = symbol[y][x];

            int idx = rowBase + x;
            bool isVisible = (visibleMask[idx >> 6] >> (idx & 63)) & 1ULL;

            const char* color = pickColor(c, sym, isVisible);

            std::cout << color << sym << RESET << ' ';
        }
        std::cout << '\n';
    }

    std::cout << "Turn: " << turnNumber << "\t";
}

void Renderer::drawHUD(Robot& player){
    std::cout << "Level:" << player.getLevel() + 1 << '\t';
    std::cout << "EXP:" << player.getExperience() << "/" << player.getLevelUpExperience() << std::endl;
    std::cout << "Health:" << player.getHealth() << "/" << player.getMaxHealth() << '\t';
    std::cout << "Energy:" << player.getEnergy() << "/" << player.getMaxEnergy() << '\t';
    std::cout << "Speed:" << player.getSpeed() << std::endl;

    auto& abilities = player.getAbilities();
    std::cout << "Abilities:";
    if (abilities.empty())
        std::cout << " none";
    else {
        for (std::size_t i = 0; i < abilities.size(); i++){
            if (i > 0) std::cout << '\t';
            std::cout << "[" << i << "] " << abilities[i]->getName() << " Lv." << abilities[i]->getLevel();
        }
    }
    std::cout << std::endl;

    std::cout << "Statuses:";
    auto& statuses = player.getStatuses();
    if (statuses.empty()) {
        std::cout << " none";
    } else {
        for (std::size_t i = 0; i < statuses.size(); ++i)
            std::cout << '\t' << statuses[i]->describe();
    }
    std::cout << '\n';

    std::cout << "Items:";
    auto items = player.getItems();
    if (items.empty()) std::cout << " none";
    else for (auto& [name, cnt] : items)
        std::cout << "\t" << name << " x" << cnt;
    std::cout << std::endl;
}

void Renderer::showUpgradeMenu(std::vector<std::string>& options) {
    std::cout << "\n=== Level up! Choose an upgrade ===\n";
    for (std::size_t i = 0; i < options.size(); ++i)
        std::cout << "  " << i << ") " << options[i] << '\n';
    std::cout << "Choice: ";
}

void Renderer::showHelp(Robot& player, InputConfig& cfg) {
    std::cout << "\nCommands:\n";
    auto k = [&](CommandType t){ return cfg.getKey(t); };
    std::cout << "  [" << k(CommandType::MOVE)       << "] move       — then enter vector (dx dy)\n"
              << "  [" << k(CommandType::CAST)       << "] cast       — then enter ability index and optional target x y\n"
              << "  [" << k(CommandType::USE_ITEM)   << "] use item   — then enter item name\n"
              << "  [" << k(CommandType::SHOW_ITEMS) << "] items      — show inventory\n"
              << "  [" << k(CommandType::HIGHLIGHT)  << "] highlight  — then enter enemies/impassable/status\n"
              << "  [" << k(CommandType::SAVE)       << "] save       — then enter path\n"
              << "  [" << k(CommandType::LOAD)       << "] load       — then enter path\n"
              << "  [" << k(CommandType::HELP)       << "] help\n"
              << "  [" << k(CommandType::EXIT)       << "] exit to menu\n\n";

    const auto& abilities = player.getAbilities();
    if (!abilities.empty()) {
        std::cout << "Abilities:\n";
        for (std::size_t i = 0; i < abilities.size(); ++i)
            std::cout << "  " << i << ": " << abilities[i]->getName() << "\n";
    }
    std::cout << std::endl;
}

void Renderer::showError(const std::string& msg) {
    std::cout << "Error: " << msg << std::endl;
}

void Renderer::showMessage(const std::string& msg) {
    std::cout << msg << std::endl;
}

bool Renderer::toggleHighlight(const std::string& type) {
    Highlight h;
    if (type == "enemies") h = Highlight::ENEMIES;
    else if (type == "impassable") h = Highlight::IMPASSABLE;
    else if (type == "status") h = Highlight::STATUS_CELLS;
    else return false;

    highlightEnabled[h] = !highlightEnabled[h];
    return true;
}

const char* Renderer::pickColor(Cell& c, char sym, bool isVisible) {
    if (sym == 'X' && highlightEnabled.at(Highlight::ENEMIES))
        return RED;

    if (sym == '#' && highlightEnabled.at(Highlight::IMPASSABLE))
        return BLUE;

    if (highlightEnabled.at(Highlight::STATUS_CELLS) && isVisible) {
        bool hasStatus = false;

        for (auto& e : c.getStatusEffects())
            if (typeid(e.get()) != typeid(ItemGainStatus)){
                hasStatus = true;
                break;
            }

        if (hasStatus) return GREEN;
        if (c.hasItem())   return YELLOW;
    }

    return RESET;
}

void Renderer::showInventory(Robot& player) {
    auto items = player.getItems();
    if (items.empty()) { std::cout << "Inventory is empty\n"; return; }
    std::cout << "Inventory:\n";
    for (auto& [name, cnt] : items)
        std::cout << "  " << name << " x" << cnt << "\n";
}