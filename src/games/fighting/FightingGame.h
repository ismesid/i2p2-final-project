#pragma once

#include "core/MiniGame.h"
#include "games/fighting/FightingHud.h"
#include "games/fighting/FightingMap.h"
#include "games/fighting/PlatformCharacter.h"

#include <memory>
#include <string>

// 蝸牛殼保衛戰（橫向平台對打）
// 繼承 MiniGame：暫停選單、Restart、結束後跳結算畫面都由父類別處理，這裡只寫對打本身
// 負責：回合流程（三戰兩勝）、計時、命中判定、命中停頓、場外與勝負
class FightingGame : public MiniGame {
public:
    explicit FightingGame(Game& game);

    void onEnter() override;
    // 截圖除錯：p1hp=、p2hp=、p1pos=x,y、p2pos=x,y、p1energy=、p2energy=、time=
    void applyDebugOption(const std::string& key, const std::string& value) override;

protected:
    void updateGame(double dt) override;
    void drawGame() override;

private:
    // Intro：「Round N / Fight!」倒數，不能操作
    // Fighting：對戰中
    // RoundOver：勝負已定，顯示勝者（忽略輸入與命中，角色只跑物理）
    enum class RoundState { Intro, Fighting, RoundOver };

    void startRound();
    double computeWorldDt(double dt);   // 命中停頓 → 0、KO 慢動作 → 變慢、其他 → 原本的 dt
    void startShake();
    void updateFighting(double dt);
    void separateBodies();
    static double pushRoom(const PlatformCharacter& p, int dir);   // 這個方向還能被推多遠
    void checkHits();
    void checkRoundEnd();
    void onTimeUp();
    void endRound(int winner);   // 0 = 平手、1 = P1、2 = P2
    void finishMatch();
    void setControl(bool enabled);

    FightingMap map;
    FightingHud hud;
    std::unique_ptr<PlatformCharacter> players[2];

    RoundState state = RoundState::Intro;
    double stateTimer = 0;
    int roundNumber = 0;
    int wins[2] = {0, 0};
    int roundWinner = 0;
    double timeLeft = 0;
    bool overtime = false;
    double overtimeBannerTimer = 0;
    double hitstopTimer = 0;     // 命中停頓剩餘時間
    double slowmoTimer = 0;      // KO 慢動作剩餘時間（真實秒數）
    double shakeTimer = 0;       // 畫面震動剩餘時間
    Vec2 shakeOffset;
    double elapsed = 0;          // 整場秒數（結算用）
    int damageDealt[2] = {0, 0};
};
