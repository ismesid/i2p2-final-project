#include "core/MiniGame.h"

#include "core/AssetPaths.h"
#include "core/Game.h"
#include "ui/UiDraw.h"
#include "scenes/LobbyScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/ResultScene.h"
#include "scenes/SceneFactory.h"

#include <allegro5/allegro_primitives.h>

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
    guideSheet = controlsSheet();
    if (guideSheet.empty()) return;            // 這款遊戲沒有說明（例：宿舍物資爭奪戰）→ 什麼都不變
    pauseMenu.setHasControls(true);            // 暫停選單多一項 Controls
    if (skipGuide) return;
    guide.open(guideSheet, game.session().p1Char, game.session().p2Char, ControlsGuide::Mode::Ready);
}

void MiniGame::forceControlsGuide() {
    skipGuide = false;
    guideInitialized = false;
    initGuideOnce();
}

void MiniGame::update(double dt) {
    if (finished) return;
    initGuideOnce();

    // 從暫停選單打開的說明（查看模式）：ESC／確認都交給說明處理（關閉 → 回到暫停選單），
    // 不能讓下面的 ESC 把暫停也一起關掉
    if (guide.isOpen() && guide.mode() == ControlsGuide::Mode::View) {
        guide.update(game.input(), dt);
        return;
    }

    // ESC：開關暫停選單（選單開著時按 ESC = 繼續）
    if (game.input().backPressed()) {
        if (paused) {
            closePause();
        } else {
            paused = true;
            pauseMenu.open();
        }
        return;
    }

    if (!paused) {
        // 開場說明開著時遊戲不更新（倒數不會跑、角色不能動）；
        // 說明關閉的那一幀也直接 return，按 F 準備不會同時觸發加速／輕攻擊
        if (guide.isOpen()) {
            guide.update(game.input(), dt);
            return;
        }
        // Demo 模式開關（計畫 014）：放在暫停、開場說明的 return 之後，那些時候按 0 不會切換
        if (supportsDemoMode() &&
            (game.input().wasKeyPressed(ALLEGRO_KEY_0) || game.input().wasKeyPressed(ALLEGRO_KEY_PAD_0))) {
            game.session().demoMode = !game.session().demoMode;
            onDemoModeChanged(game.session().demoMode);
        }
        if (isDemoMode()) demoUsedThisMatch = true;
        updateGame(dt);
        return;
    }

    switch (pauseMenu.update(game.input(), game.audio(), dt)) {
    case PauseMenu::Result::Resume: closePause(); break;
    case PauseMenu::Result::Restart:
        closePause();
        restart();
        break;
    case PauseMenu::Result::Controls:
        if (guide.isOpen()) {
            closePause();   // 開場說明（Ready）本來就開著 → 直接回到它，不要蓋掉兩人的準備狀態
        } else {
            // 暫停選單只是暫時被說明蓋住（關掉說明會回到暫停選單），所以只存檔、不取消暫停
            saveAudioSettings();
            // 只打開就結束這一幀：同一下確認鍵不會立刻把說明關掉
            guide.open(guideSheet, game.session().p1Char, game.session().p2Char, ControlsGuide::Mode::View);
        }
        break;
    case PauseMenu::Result::Exit:
        closePause();
        exitToMenu();
        break;
    case PauseMenu::Result::None: break;
    }
}

void MiniGame::draw() {
    initGuideOnce();   // 淡入期間只會呼叫 draw()，這裡也要初始化，說明才不會晚出現
    drawGame();
    if (isDemoMode()) drawDemoLabel();   // 畫在說明、暫停選單之前，不會蓋住它們
    // 疊放順序：遊戲 →（開場說明）→ 暫停選單；從暫停選單打開的說明（查看模式）畫在最上層、不畫暫停選單
    bool viewing = guide.isOpen() && guide.mode() == ControlsGuide::Mode::View;
    if (guide.isOpen() && !viewing) guide.draw(game.resources());
    if (paused && !viewing) pauseMenu.draw(game.resources(), game.audio());
    if (viewing) guide.draw(game.resources());
}

void MiniGame::finish(const GameResult& result) {
    if (finished) return;
    finished = true;
    game.session().lastResult = result;
    game.session().lastResult.demoUsed = demoUsedThisMatch;   // result 是 const 參考，改存好的那份
    game.scenes().changeScene(std::make_unique<ResultScene>(game));
}

GameId MiniGame::gameId() const { return id; }
bool MiniGame::isDemoMode() const { return supportsDemoMode() && game.session().demoMode; }

void MiniGame::drawDemoLabel() {
    // 底部中間（上方中間是計時器）：深色圓角底＋黃字，讓觀眾知道現在是展示模式
    ALLEGRO_FONT* font = game.resources().font(AssetPaths::FONT_NUMBER, 20);
    const char* text = "DEMO MODE";
    const float w = al_get_text_width(font, text) + 24.0f;
    const float h = al_get_font_line_height(font) + 10.0f;
    const float x = (Game::SCREEN_W - w) / 2;
    const float y = Game::SCREEN_H - h - 16;
    al_draw_filled_rounded_rectangle(x, y, x + w, y + h, 6, 6, al_map_rgba(20, 16, 24, 210));
    al_draw_rounded_rectangle(x, y, x + w, y + h, 6, 6, al_map_rgb(255, 210, 80), 2);
    UiDraw::outlinedText(font, al_map_rgb(255, 225, 100), al_map_rgb(15, 10, 20), Game::SCREEN_W / 2.0f, y + 5,
                         ALLEGRO_ALIGN_CENTRE, text, 2);
}
bool MiniGame::isPaused() const { return paused; }

void MiniGame::closePause() {
    paused = false;
    saveAudioSettings();
}

void MiniGame::saveAudioSettings() {
    // PauseMenu 只拿得到 AudioManager，所以存檔由這裡負責
    game.save().saveSettings(game.audio().bgmVolume(), game.audio().sfxVolume());
}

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
