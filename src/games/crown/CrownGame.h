#pragma once

#include "core/MiniGame.h"
#include "games/crown/CrownCamera.h"
#include "games/crown/CrownHud.h"
#include "games/crown/CrownMap.h"
#include "games/crown/CrownPlayer.h"
#include "games/crown/SnailShell.h"
#include "games/crown/TopDownWorld.h"

#include <array>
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

protected:
    void updateGame(double dt) override;
    void drawGame() override;

private:
    // 一場遊戲的三個階段
    enum class Phase { Countdown, Playing, WinBanner };

    void updatePlaying(double dt);
    void handleShell();                   // 撿殼與搶殼
    void updateHoldTime(double dt);       // 持有秒數累加、勝利判定
    void startWinBanner(int player);
    void finishGame();

    void drawWorld(const std::vector<GameObject*>& drawOrder);
    void drawHud();

    CrownMap map;
    std::array<CrownPlayer, 2> players;
    SnailShell shell;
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
