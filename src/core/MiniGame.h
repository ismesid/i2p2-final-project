#pragma once

#include "core/GameSession.h"
#include "core/Scene.h"
#include "ui/PauseMenu.h"

// 三款小遊戲（搶蝸牛殼、對打、宿舍物資爭奪戰）的共同父類別
// 暫停選單與「結束後跳結算畫面」只寫在這裡一次，子類別只要實作 updateGame / drawGame
class MiniGame : public Scene {
public:
    MiniGame(Game& game, GameId id);

    // final：子類別不能覆寫，保證暫停邏輯一定會執行
    void update(double dt) final;
    void draw() final;

protected:
    virtual void updateGame(double dt) = 0;
    virtual void drawGame() = 0;

    // 遊戲結束：存結果並切到結算畫面
    void finish(const GameResult& result);
    GameId gameId() const;
    bool isPaused() const;

private:
    void restart();
    void exitToMenu();

    GameId id;
    PauseMenu pauseMenu;
    bool paused = false;
    bool finished = false;
};
