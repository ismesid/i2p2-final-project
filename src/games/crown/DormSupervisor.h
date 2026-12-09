#pragma once

#include "entities/Animation.h"
#include "games/crown/WanderingNpc.h"

#include <array>

class ResourceManager;

// 舍監高維園（舊作 NpcController.ts）：只在地圖左上四分之一（npc_area，計畫 008）活動。
//   think()          追「最近、在 npc_area 內、不在忽略名單」的玩家；沒有目標就隨機遊走
//   onBlocked()      撞牆（或走到範圍邊界）→ 換方向，1 秒內不追人
//   onTouchPlayer()  玩家暈眩 2 秒（不掉殼）；自己 3 秒內不再觸發；該玩家 7 秒內不追、不碰
class DormSupervisor : public WanderingNpc {
public:
    DormSupervisor(CrownGame& game, ResourceManager& resources);

    void update(double dt) override;   // 計時器 → 基底（think、走一步、撞牆）→ 動畫
    void draw() override;
    void onTouchPlayer(CrownPlayer& player) override;

    // 現在能不能碰這位玩家（自己的 3 秒冷卻、7 秒忽略名單）
    bool canTouch(const CrownPlayer& player) const;
    void placeAt(const Vec2& feet);    // 除錯（--set npcpos=）與開局位置

protected:
    void think(double dt) override;
    void onBlocked() override;
    bool canStandAt(const Vec2& feet) const override;   // 還要在 npc_area 內

private:
    CrownPlayer* findTarget();         // 最近、在範圍內、不在忽略名單的玩家；沒有就 nullptr
    void updateFacing();               // 依方向選 4 方向動畫

    enum Dir { DIR_UP = 0, DIR_DOWN = 1, DIR_LEFT = 2, DIR_RIGHT = 3 };
    Animation walk[4];
    int dirIndex = DIR_DOWN;

    double wanderTimer = 0;            // 遊走時倒數到 0 就換方向
    double wallPause = 0;              // > 0：剛撞牆，不追人
    double touchCooldown = 0;          // > 0：剛碰過人，不觸發
    std::array<double, 2> ignoreTimers{0, 0};   // [0] = P1、[1] = P2，> 0 表示忽略中
};
