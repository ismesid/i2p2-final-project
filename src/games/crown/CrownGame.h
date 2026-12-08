#pragma once

#include "core/MiniGame.h"
#include "games/crown/CrownCamera.h"
#include "games/crown/CrownHud.h"
#include "games/crown/CrownMap.h"
#include "games/crown/CrownPlayer.h"
#include "games/crown/SnailShell.h"
#include "games/crown/TopDownWorld.h"
#include "games/crown/WoodWall.h"

#include <array>
#include <memory>
#include <vector>

class GameObject;

// 搶蝸牛殼整場流程：開場倒數 → 遊戲 → 勝利橫幅 → finish() 進結算。
// 擁有地圖、兩名玩家、蝸牛殼、兩個鏡頭與 HUD；每種互動寫成一個 private 函式。
class CrownGame : public MiniGame, public TopDownWorld {
public:
    explicit CrownGame(Game& game);

    void onEnter() override;
    bool isBlocked(const Rect& feet, const TopDownCharacter& who) const override;
    void applyDebugOption(const std::string& key, const std::string& value) override;

    // ---- 技能透過這些公開函式操作世界（計畫 002 §3.2）----
    CrownPlayer& opponentOf(const CrownPlayer& player);
    SnailShell& shell();
    const CrownMap& map() const;
    // 放一面木牆（物件由 CrownGame 擁有，回傳參考讓 WoodWallSkill 之後收回）
    WoodWall& addWoodWall(const Vec2& center, const CrownPlayer& owner);
    // 木牆剛放下：若壓到對手，把對手推出去並暈眩（這面牆算已經暈過）
    void onWoodWallPlaced(WoodWall& wall);

protected:
    void updateGame(double dt) override;
    void drawGame() override;

private:
    // 一場遊戲的三個階段
    enum class Phase { Countdown, Playing, WinBanner };

    void updatePlaying(double dt);
    void handleShell();                   // 撿殼與搶殼
    void handleWoodWalls();               // 對手撞到木牆 → 暈眩（每面牆一次）
    void removeDeadObjects();
    void updateHoldTime(double dt);       // 持有秒數累加、勝利判定
    void startWinBanner(int player);
    void finishGame();

    // viewer：從哪位玩家的鏡頭看（1、2）；0 = 全圖除錯，兩人都顯示
    void drawWorld(int viewer);
    std::vector<GameObject*> buildDrawOrder(int viewer);
    void drawHud();

    CrownMap campusMap;
    std::array<CrownPlayer, 2> players;
    SnailShell snailShell;
    std::vector<std::unique_ptr<WoodWall>> woodWalls;   // unique_ptr：vector 變動時牆的位址不變
    std::array<CrownCamera, 2> cameras;
    CrownCamera overviewCamera;
    CrownHud hud;
    bool showOverview = false;
    double zoom;

    Phase phase = Phase::Countdown;
    double countdownTimer;        // 倒數剩幾秒
    double goTextTimer = 0;       // 「開始！」還要顯示幾秒
    double bannerTimer = 0;       // 勝利橫幅還要顯示幾秒
    int winner = 0;               // 1 或 2
    double elapsed = 0;           // 比賽用時（倒數不算）
};
