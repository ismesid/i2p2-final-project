#pragma once

#include "core/GameSession.h"
#include "core/Scene.h"
#include "ui/ControlsGuide.h"
#include "ui/PauseMenu.h"

// 三款小遊戲（搶蝸牛殼、對打、宿舍物資爭奪戰）的共同父類別
// 暫停選單、開場按鍵說明與「結束後跳結算畫面」只寫在這裡一次，子類別只要實作 updateGame / drawGame
class MiniGame : public Scene {
public:
    MiniGame(Game& game, GameId id);

    // final：子類別不能覆寫，保證暫停邏輯一定會執行
    void update(double dt) final;
    void draw() final;

protected:
    virtual void updateGame(double dt) = 0;
    virtual void drawGame() = 0;
    // 開場按鍵說明的內容；預設回傳空表 = 這款遊戲不顯示說明（計畫 010）
    // 父類別決定「什麼時候顯示、顯示時暫停遊戲」，子類別只提供「要顯示什麼」
    virtual ControlsSheet controlsSheet() const;

    // 遊戲結束：存結果並切到結算畫面
    void finish(const GameResult& result);
    GameId gameId() const;
    bool isPaused() const;
    // 截圖除錯 --set guide=1：截圖模式預設不顯示說明，用這個強制顯示
    void forceControlsGuide();

    // Demo 模式（計畫 014）：遊戲中按 0 切換，招式沒有冷卻
    // 子類別覆寫成 true 才有 Demo 模式（多型）；預設 false（第三關按 0 沒有反應）
    virtual bool supportsDemoMode() const { return false; }
    // 切換的那一刻通知子類別（對打：關閉時把能量歸零）
    virtual void onDemoModeChanged(bool /*on*/) {}
    bool isDemoMode() const;

private:
    void restart();
    void exitToMenu();
    // 暫停選單關閉：取消暫停並存音量設定（Resume、ESC、Restart、Exit 都走這裡，計畫 013）
    void closePause();
    void saveAudioSettings();
    // 第一次 update() 或 draw() 時才呼叫 controlsSheet()：
    // 建構子裡呼叫虛擬函式只會呼叫到父類別的版本（子類別還沒建好），所以不能放在建構子
    void initGuideOnce();
    void drawDemoLabel();   // 畫面底部中間的「DEMO MODE」標籤

    GameId id;
    PauseMenu pauseMenu;
    bool paused = false;
    bool finished = false;
    ControlsGuide guide;
    ControlsSheet guideSheet;   // 存起來給暫停選單的 Controls 再打開
    bool guideInitialized = false;
    bool skipGuide = false;   // Restart 或截圖模式：不顯示開場說明
    bool demoUsedThisMatch = false;   // 這一場只要開過 Demo 就記住（中途關掉也一樣不進排行榜）
};
