#pragma once

#include "games/crown/TopDownCharacter.h"

// 搶蝸牛殼的玩家：沿用四向動畫與滑牆移動，另外記錄「有沒有持殼」與「累積持有秒數」，
// 並能從障礙物中脫困。
class CrownPlayer : public TopDownCharacter {
public:
    CrownPlayer(int playerIndex, CharacterId id, InputManager& input, ResourceManager& resources,
                TopDownWorld& world, const Vec2& spawn);

    void resolveStuck();

    // 持殼狀態由 SnailShell::giveTo()／drop() 設定，玩家自己不會改
    void setHoldingShell(bool holding);
    bool isHoldingShell() const;

    double holdTime() const;
    void addHoldTime(double seconds);
    void setHoldTime(double seconds);   // 除錯用（--set p1time=）

    // 能不能撿殼／搶殼：暈眩中不行（M6 再加上「空中不行」）
    bool canTouchShell() const;

    // 持殼時 ×0.85，而且道具減速不生效（同舊作 handleMovement）
    double speedMultiplier() const override;

protected:
    double headDecorationHeight() const override;

private:
    Vec2 spawn;
    bool holdingShell = false;
    double heldSeconds = 0;
};
