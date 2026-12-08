#pragma once

#include "games/crown/TopDownCharacter.h"

class CrownGame;

// 搶蝸牛殼的玩家：沿用四向動畫與滑牆移動，另外記錄「有沒有持殼」與「累積持有秒數」，
// 能從障礙物中脫困，並在建構時依角色裝上技能（slot 0 加速、slot 1 大招）。
class CrownPlayer : public TopDownCharacter {
public:
    static constexpr int BOOST_SLOT = 0;
    static constexpr int ULT_SLOT = 1;

    CrownPlayer(int playerIndex, CharacterId id, InputManager& input, ResourceManager& resources,
                CrownGame& game, const Vec2& spawn);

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

    // ---- 給技能用的移動工具（技能只透過這些函式動玩家）----
    bool canStandAt(const Vec2& feet) const;   // 這個腳底位置有沒有被牆（含木牆）擋住
    bool tryStep(const Vec2& delta);           // 整步可站才移動，回傳是否成功（Mystery 衝刺）
    void pushBy(const Vec2& delta);            // 一般移動：撞牆那一軸取消（Roachy 吸人）
    void setPulled(bool pulled);               // 被 Roachy 吸附中：不能用方向鍵
    void setSkillMoving(bool moving);          // 自己的技能在移動自己（衝刺、回程）：不能用方向鍵
    void setPassingThroughWalls(bool passing); // Mystery 回程中：穿牆，跳過卡牆保險
    bool isPassingThroughWalls() const;

    // Bob 隱形：身上有 Invisible 效果、且正處於 0.5 秒交替的「隱形」那一半
    bool isInHiddenPhase() const;

protected:
    void updateControl(double dt) override;   // 移動 + 技能按鍵
    bool canMoveByInput() const override;
    double headDecorationHeight() const override;

private:
    Vec2 spawn;
    bool holdingShell = false;
    double heldSeconds = 0;
    bool pulled = false;
    bool skillMoving = false;
    bool passingThroughWalls = false;
};
