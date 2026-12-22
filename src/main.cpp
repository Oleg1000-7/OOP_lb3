#include "game.h"
#include "controller.h"
#include "render.h"
#include "menu.h"
#include "save.h"
#include "input.h"
#include "input_config.h"
#include "levelgen.h"
#include <optional>

static std::optional<SaveSnapshot> launchFromSnapshot(SaveSnapshot& snap, Renderer& r, InputSystem& in) {
    GameOutcome out;
    if (snap.header.strategy == "fixed") {
        Game<FileLevelGenerator> g(FileLevelGenerator(snap.header.levelFile));
        if (!SaveSystem::restore(g, snap)) { r.showError("Restore failed"); return std::nullopt; }
        out = runGame(std::move(g), r, in);
    } else if (snap.header.strategy == "random") {
        Game<RandomLevelGenerator> g(RandomLevelGenerator(snap.header.levelCount, snap.header.seed));
        if (!SaveSystem::restore(g, snap)) { r.showError("Restore failed"); return std::nullopt; }
        out = runGame(std::move(g), r, in);
    } else if (snap.header.strategy == "infinite") {
        Game<InfiniteLevelGenerator> g(InfiniteLevelGenerator(snap.header.seed));
        if (!SaveSystem::restore(g, snap)) { r.showError("Restore failed"); return std::nullopt; }
        out = runGame(std::move(g), r, in);
    } else return std::nullopt;

    if (out.kind == GameOutcome::Kind::LoadRequested) return std::move(out.load_snapshot);
    return std::nullopt;
}

template<typename Gen>
std::optional<SaveSnapshot> launchNew(Gen gen, Renderer& r, InputSystem& in) {
    Game<Gen> g(std::move(gen));
    GameOutcome out = runGame(std::move(g), r, in);
    if (out.kind == GameOutcome::Kind::LoadRequested) return std::move(out.load_snapshot);
    return std::nullopt;
}

int main() {
    InputConfig cfg;
    std::string cfgErr;
    if (!cfg.loadFromFile("controls.txt", cfgErr))
        std::cerr << "[Warning] " << cfgErr << "\n";

    Renderer renderer;
    InputSystem input(cfg);
    GameMenu menu;
    std::optional<SaveSnapshot> toLoad;

    while (true) {
        if (toLoad.has_value()) {
            SaveSnapshot snap = std::move(*toLoad);
            toLoad.reset();
            toLoad = launchFromSnapshot(snap, renderer, input);
            continue;
        }

        auto choice = menu.showMainMenu();
        if (menu.isEof() || choice == GameMenu::MainChoice::QUIT) break;

        if (choice == GameMenu::MainChoice::NEW_GAME) {
            auto strat = menu.selectStrategy();
            if (menu.isEof()) break;
            switch (strat) {
            case GameMenu::Strategy::FIXED: {
                auto file = menu.selectFixedFile(); if (menu.isEof()) break;
                toLoad = launchNew(FileLevelGenerator(file), renderer, input);
                break;
            }
            case GameMenu::Strategy::RANDOM: {
                int n = menu.selectRandomLevelCount(); if (menu.isEof()) break;
                toLoad = launchNew(RandomLevelGenerator(n), renderer, input);
                break;
            }
            case GameMenu::Strategy::INFINITE:
                toLoad = launchNew(InfiniteLevelGenerator(), renderer, input);
                break;
            }
            continue;
        }
        if (choice == GameMenu::MainChoice::LOAD_GAME) {
            auto file = menu.selectSaveFile(); if (menu.isEof()) break;
            SaveSnapshot snap;
            if (!SaveSystem::parseFile(file, snap)) {
                renderer.showError("Invalid save file");
                continue;
            }
            toLoad = std::move(snap);
            continue;
        }
    }
    return 0;
}