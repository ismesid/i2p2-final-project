#pragma once

#include "utils/Rect.h"
#include "utils/Vec2.h"

#include <string>
#include <vector>

// 一塊平台
// passThrough = true：單向平台，只能從上面踩上去，從下面跳可以穿過，也可以按 下＋跳 往下穿
// passThrough = false：實心地面，四面都會擋
struct Platform {
    Rect box;
    bool passThrough;
};

// 對打地圖：平台、出局邊界、出生點，以及背景繪製
// 地圖只是「資料」，角色怎麼和平台碰撞寫在 PlatformCharacter
class FightingMap {
public:
    // 成功湖畔：中間一塊地面，兩側是湖，上方 3 個可下穿平台
    static FightingMap lakeside();

    const std::string& name() const;
    const std::vector<Platform>& platforms() const;
    Vec2 spawnPoint(int playerIndex) const;   // playerIndex = 1 或 2

    // 角色位置（腳底中心）超出出局邊界 → 場外
    bool isOutOfBounds(const Vec2& feet) const;

    void draw() const;

private:
    static void drawEdgeWarning(double x, double y);   // 地面邊緣的紅白斜線

    std::string mapName;
    std::vector<Platform> platformList;
    Vec2 spawns[2];
    Rect safeArea;    // 在這個範圍內就不算場外
    double waterY;    // 湖面高度（只用來畫背景）
};
