#pragma once

#include "entities/Skill.h"

class CrownGame;
class CrownPlayer;

// Roachy 大招：蓄力 1 秒（畫黃色範圍圈、自己加速）→ 檢查半徑 250 內的對手：
//   對手沒持殼 → 暈眩 2 秒；對手持殼 → 把他吸過來，吸到 80 px 內直接搶走殼。
// 蓄力中被暈眩 → 技能中斷。冷卻 10 秒從按下就開始。
class RoachPullSkill : public Skill {
public:
    RoachPullSkill(CrownPlayer& owner, CrownGame& game);

    void update(double dt) override;
    void draw() override;             // 蓄力時的黃色範圍圈
    void onOwnerStunned() override;   // 蓄力或吸附中被暈 → 中斷
    bool isActive() const override;

protected:
    // 只有閒置時才能發動：Demo 模式（計畫 014）會每幀清冷卻，吸附途中再按會重設狀態、對手永遠不能動
    bool canActivate() const override;
    bool activate() override;

private:
    enum class State { Idle, Charging, Pulling };

    void finishCharge();      // 蓄力結束：決定暈眩或吸附
    void updatePull(double dt);
    void stopPull();

    CrownPlayer& player;
    CrownGame& game;
    State state = State::Idle;
    double chargeTimer = 0;
    double stuckTimer = 0;    // 吸附時被牆擋住多久了
};
