#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "game.h"
#include "render.h"
#include "input.h"
#include "save.h"

struct GameOutcome {
    enum class Kind { Won, Lost, ExitToMenu, LoadRequested } kind;
    SaveSnapshot load_snapshot;
};

template<typename Gen>
GameOutcome runGame(Game<Gen>&& game, Renderer& renderer, InputSystem& input);

template<typename Gen>
GameOutcome runGame(Game<Gen>&& game, Renderer& renderer, InputSystem& input) {
    auto redraw = [&]() {
        renderer.draw(game.getMap(), game.getUnits(), game.getPlayer(), game.getTurnNumber());
        renderer.drawHUD(game.getPlayer());
    };

    while (true) {
        if (!game.consumeRestored())
            game.beginLevel();

        while (game.getState() == Game<Gen>::State::RUNNING) {
            while (game.hasPendingUpgrade()) {
                renderer.showUpgradeMenu(game.getUpgradeOptions());
                int c = input.readChoice((int)game.getUpgradeOptions().size());
                if (c < 0) { renderer.showError("Invalid choice"); continue; }
                game.applyUpgradeChoice(c);
            }

            game.startPlayerTurn();
            if (game.getState() != Game<Gen>::State::RUNNING) break;

            redraw();

            bool turnEnded = false;
            while (!turnEnded) {
                Command cmd = input.readCommand();

                switch (cmd.type) {
                case CommandType::HIGHLIGHT:
                    if (!renderer.toggleHighlight(cmd.highlightType))
                        renderer.showError("Unknown highlight type");
                    else redraw();
                    continue;
                case CommandType::SHOW_ITEMS:
                    renderer.showInventory(game.getPlayer());
                    continue;
                case CommandType::HELP:
                    renderer.showHelp(game.getPlayer(), input.getConfig());
                    continue;
                case CommandType::SAVE:
                    if (SaveSystem::save(game, cmd.path))
                        renderer.showMessage("Saved to " + cmd.path);
                    else
                        renderer.showError("Save failed");
                    continue;
                case CommandType::LOAD: {
                    SaveSnapshot snap;
                    if (SaveSystem::parseFile(cmd.path, snap)) {
                        GameOutcome out;
                        out.kind = GameOutcome::Kind::LoadRequested;
                        out.load_snapshot = std::move(snap);
                        return out;
                    }
                    renderer.showError("Invalid save file: " + cmd.path);
                    continue;
                }
                case CommandType::EXIT: {
                    GameOutcome out;
                    out.kind = GameOutcome::Kind::ExitToMenu;
                    return out;
                }
                case CommandType::INVALID:
                    renderer.showError("Unknown command");
                    continue;
                default: break;
                }

                auto result = game.applyCommand(cmd);
                if (!result.error_message.empty())
                    renderer.showError(result.error_message);

                switch (result.kind) {
                case Game<Gen>::CommandResult::Kind::Continue:
                    break;
                case Game<Gen>::CommandResult::Kind::ContinueRedraw:
                    redraw();
                    break;
                case Game<Gen>::CommandResult::Kind::TurnEnded:
                    turnEnded = true;
                    break;
                }
            }

            game.endPlayerTurn();
        }

        if (game.getState() == Game<Gen>::State::LOST) {
            GameOutcome out; out.kind = GameOutcome::Kind::Lost; return out;
        }
        int total = game.getLevelCount();
        if (total >= 0 && game.getCurrentLevel() + 1 >= total) {
            GameOutcome out; out.kind = GameOutcome::Kind::Won; return out;
        }
        game.advanceToNextLevel();
    }
}

#endif