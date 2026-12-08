#pragma once

#include "entities/Animation.h"
#include "games/crown/WanderingNpc.h"

class ResourceManager;

// 流浪狗（舊作 Dog.ts）：在地圖上亂跑，每 10 秒換方向；撞牆換方向，連續卡住 4 次就在邊緣重生。
// 被玩家碰到 → 附近掉出道具箱、消失 5 秒後在地圖邊緣重生。
class Dog : public WanderingNpc {
public:
    // index 0 = Dog1、1 = Dog2（兩隻狗用不同的圖）
    Dog(CrownGame& game, ResourceManager& resources, int index);

    void update(double dt) override;   // 消失中：倒數重生；在場上：照基底亂跑 + 動畫
    void draw() override;
    bool isPresent() const override;
    void onTouchPlayer(CrownPlayer& player) override;

    void appearAt(const Vec2& feet);   // 立刻出現在指定位置（首次出現、重生、--set dogpos=）
    bool hasAppeared() const;          // 開局到現在出現過沒有（首次出現由 CrownGame 安排）

protected:
    void think(double dt) override;
    void onBlocked() override;

private:
    Animation run;
    bool present = false;
    bool appearedOnce = false;
    double respawnTimer = 0;   // > 0：消失中，倒數到 0 就在邊緣重生
    double turnTimer = 0;      // 倒數到 0 就隨機換方向
    int stuckCount = 0;        // 連續撞牆幾次
};
