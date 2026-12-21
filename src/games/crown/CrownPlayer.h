#pragma once

#include "games/crown/TopDownCharacter.h"

#include <vector>

class CrownGame;

// 搶蝸牛殼的玩家：沿用四向動畫與滑牆移動，另外記錄「有沒有持殼」與「累積持有秒數」，
// 能從障礙物中脫困，並在建構時依角色裝上技能（slot 0 加速、slot 1 大招）。
// M6：腳步聲、加速殘影、嘲諷表情（計畫 008 移除了跳下高台）。
class CrownPlayer : public TopDownCharacter {
public:
    static constexpr int BOOST_SLOT = 0;
    static constexpr int ULT_SLOT = 1;

    CrownPlayer(int playerIndex, CharacterId id, InputManager& input, ResourceManager& resources,
                CrownGame& game, const Vec2& spawn);

    void update(double dt) override;   // Character 的更新 + 殘影、嘲諷計時
    void clearCooldownsForDemo();      // Demo 模式（計畫 014）：所有技能與嘲諷的冷卻歸零
    void draw() override;              // 殘影 → 角色 → 嘲諷表情

    void resolveStuck();

    // 持殼狀態由 SnailShell::giveTo() 設定，玩家自己不會改
    void setHoldingShell(bool holding);
    bool isHoldingShell() const;

    double holdTime() const;
    void addHoldTime(double seconds);
    void setHoldTime(double seconds);   // 除錯用（--set p1time=）

    // 能不能撿殼／搶殼：暈眩中不行
    bool canTouchShell() const;

    // 持殼時 ×0.85，而且道具減速不生效（同舊作 handleMovement）；沒持殼踩在水坑裡 ×0.5（計畫 008）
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
    // 腳底附近有沒有踩在水坑裡（計畫 008）
    bool isInPuddle() const;

protected:
    void updateControl(double dt) override;   // 移動、技能、嘲諷
    bool canMoveByInput() const override;

private:
    void updateFootsteps(double dt);
    void updateSplash(double dt);   // 在水坑裡走動時定時濺水花
    void updateGhosts(double dt);
    void drawTaunt(float headTop);

    // 加速殘影：記下當時的位置與影格，0.3 秒淡出
    struct Ghost {
        Vec2 feet;
        ALLEGRO_BITMAP* frame;
        double age;
    };

    CrownGame& game;
    Vec2 spawn;
    bool holdingShell = false;
    double heldSeconds = 0;
    bool pulled = false;
    bool skillMoving = false;
    bool passingThroughWalls = false;

    double splashTimer = 0;   // 距離下一次濺水花還有幾秒；0 = 一踏進水坑就濺
    double footstepTimer = 0;
    std::vector<Ghost> ghosts;
    double ghostTimer = 0;
    double tauntTimer = 0;        // > 0：頭上正顯示嘲諷表情
    double tauntCooldown = 0;
};
