#include "core/MiniGame.h"

#include "core/Game.h"
#include "scenes/LobbyScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/ResultScene.h"
#include "scenes/SceneFactory.h"

#include <memory>

MiniGame::MiniGame(Game& game, GameId id)
    : Scene(game), id(id), pauseMenu(game.session().mode == GameMode::Story ? "Main Menu" : "Back to Lobby") {}

void MiniGame::update(double dt) {
    if (finished) return;

    // ESC：開關暫停選單（選單開著時按 ESC = 繼續）
    if (game.input().backPressed()) {
        paused = !paused;
        if (paused) pauseMenu.open();
        return;
    }

    if (!paused) {
        updateGame(dt);
        return;
    }

    switch (pauseMenu.update(game.input(), game.audio())) {
    case PauseMenu::Result::Resume: paused = false; break;
    case PauseMenu::Result::Restart: restart(); break;
    case PauseMenu::Result::Exit: exitToMenu(); break;
    case PauseMenu::Result::None: break;
    }
}

void MiniGame::draw() {
    drawGame();
    if (paused) pauseMenu.draw(game.resources(), game.audio());
}

void MiniGame::finish(const GameResult& result) {
    if (finished) return;
    finished = true;
    game.session().lastResult = result;
    game.scenes().changeScene(std::make_unique<ResultScene>(game));
}

GameId MiniGame::gameId() const { return id; }
bool MiniGame::isPaused() const { return paused; }

void MiniGame::restart() {
    finished = true;
    game.scenes().changeScene(SceneFactory::createMiniGame(id, game));
}

void MiniGame::exitToMenu() {
    finished = true;
    if (game.session().mode == GameMode::Story) {
        game.scenes().changeScene(std::make_unique<MainMenuScene>(game));
    } else {
        game.scenes().changeScene(std::make_unique<LobbyScene>(game));
    }
}
