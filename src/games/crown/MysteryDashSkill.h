#pragma once

#include "entities/Skill.h"
#include "utils/Vec2.h"

class CrownGame;
class CrownPlayer;

// Mystery 大招（照舊作）：往面向衝刺 300 px（0.5 秒，撞牆即停），原點留下標記 5 秒。
//   標記期間再按大招 → 以 1500 px/s 直線回到原點（回程穿牆、不可中斷）。
//   5 秒內沒按 → 標記消失，人留在原地。
// 冷卻 10 秒：開始回程時開始；沒回程則在標記到期時開始。衝刺中、回程中再按大招無效。
class MysteryDashSkill : public Skill {
public:
    MysteryDashSkill(CrownPlayer& owner, CrownGame& game);

    void update(double dt) override;
    void draw() override;             // 原點標記
    void onOwnerStunned() override;   // 衝刺中被暈 → 停在原地（標記保留、照常倒數）
    bool isActive() const override;

protected:
    bool activate() override;

private:
    enum class State { Idle, Dashing, Marked, Returning };

    void updateDash(double dt);
    void updateReturn(double dt);
    void endDash();      // 衝刺結束（跑完、撞牆或被暈）→ 標記開始倒數
    void clearMark();

    CrownPlayer& player;
    CrownGame& game;   // 衝刺起點、回程抵達時放光效，回程播音效
    State state = State::Idle;
    Vec2 origin;          // 衝刺起點（標記位置）
    Vec2 dashDir;
    double dashTimer = 0;
    double markTimer = 0;
    static constexpr float MARK_W = 110;   // 地上問號畫出來的寬度
    double pulseTimer = 0;   // 地上問號的脈動
};
