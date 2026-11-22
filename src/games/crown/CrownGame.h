#pragma once

#include "core/MiniGame.h"
#include "games/crown/TopDownCharacter.h"
#include "games/crown/TopDownWorld.h"

#include <memory>

// 搶蝸牛殼
// 【M1 stub】目前只有空白場地與兩名可走動的角色，用來驗證整個流程；
//  按 1 / 2 讓 P1 / P2 直接獲勝。完整玩法在計畫 002（M2–M6）實作。
// 同時繼承 MiniGame（場景）與 TopDownWorld（角色問「能不能走」的介面）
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
    void endWithWinner(int player);

    Rect arena;   // 可以走的範圍
    std::unique_ptr<TopDownCharacter> players[2];
    double elapsed = 0;
};
