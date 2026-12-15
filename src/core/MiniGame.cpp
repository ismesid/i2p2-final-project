#include "core/MiniGame.h"

#include "core/Game.h"
#include "scenes/LobbyScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/ResultScene.h"
#include "scenes/SceneFactory.h"

#include <memory>

MiniGame::MiniGame(Game& game, GameId id)
    : Scene(game), id(id), pauseMenu(game.session().mode == GameMode::Story ? "Main Menu" : "Back to Lobby") {
    // 旗標只用一次：讀出來後不論這款遊戲有沒有說明都清掉，才不會漏到下一場
    skipGuide = game.session().skipNextControlsGuide || game.isScreenshotMode();
    game.session().skipNextControlsGuide = false;
}

ControlsSheet MiniGame::controlsSheet() const { return ControlsSheet(); }

void MiniGame::initGuideOnce() {
    if (guideInitialized) return;
    guideInitialized = true;
    if (skipGuide) return;
    ControlsSheet sheet = controlsSheet();
    if (sheet.empty()) return;
    guide.open(sheet, game.session().p1Char, game.session().p2Char, ControlsGuide::Mode::Ready);
}

void MiniGame::forceControlsGuide() {
    skipGuide = false;
    guideInitialized = false;
    initGuideOnce();
}

void MiniGame::update(double dt) {
    if (finished) return;
    initGuideOnce();

    // ESC：開關暫停選單（選單開著時按 ESC = 繼續）
    if (game.input().backPressed()) {
        paused = !paused;
        if (paused) pauseMenu.open();
        return;
    }

    if (!paused) {
        // 開場說明開著時遊戲不更新（倒數不會跑、角色不能動）；
        // 說明關閉的那一幀也直接 return，按 F 準備不會同時觸發加速／輕攻擊
        if (guide.isOpen()) {
            guide.update(game.input(), dt);
            return;
        }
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
    initGuideOnce();   // 淡入期間只會呼叫 draw()，這裡也要初始化，說明才不會晚出現
    drawGame();
    if (guide.isOpen()) guide.draw(game.resources());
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
    // 已經看過說明 → 重來不再顯示；要在建立新場景「之前」設（新場景的建構子會讀它）
    game.session().skipNextControlsGuide = true;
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
