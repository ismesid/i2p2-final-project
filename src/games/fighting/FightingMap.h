#pragma once

#include "utils/Rect.h"
#include "utils/Vec2.h"

#include <allegro5/allegro.h>

#include <string>
#include <vector>

class ResourceManager;

// 一塊平台
// passThrough = true：單向平台，只能從上面踩上去，從下面跳可以穿過，也可以按 下＋跳 往下穿
// passThrough = false：實心地面，四面都會擋
// speedX ≠ 0：移動平台，在 minX～maxX（平台左緣）之間左右來回
struct Platform {
    Rect box;
    bool passThrough;
    double speedX = 0;
    double minX = 0;
    double maxX = 0;
    double startX = 0;    // 每回合回到這裡
    double deltaX = 0;    // 這一幀移動了多少（站在上面的人要跟著移動）
};

// 對打地圖：平台、出局邊界、出生點，以及背景繪製
// 地圖只是「資料」，角色怎麼和平台碰撞寫在 PlatformCharacter
class FightingMap {
public:
    enum class Theme { Lakeside, Rooftop };

    // 成功湖畔：中間一塊地面，兩側是湖，上方 3 個可下穿平台
    static FightingMap lakeside();
    // 宿舍頂樓：左低右高兩塊屋頂，中間缺口有左右移動的清潔吊籃
    static FightingMap rooftop();

    const std::string& name() const;
    const std::vector<Platform>& platforms() const;
    Vec2 spawnPoint(int playerIndex) const;   // playerIndex = 1 或 2

    // 角色位置（腳底中心）超出出局邊界 → 場外
    bool isOutOfBounds(const Vec2& feet) const;

    void update(double dt);   // 移動平台前進，記下 deltaX
    void reset();             // 移動平台回到起點（每回合開始）

    void draw(ResourceManager& res) const;   // 背景圖＋平台圖塊

private:
    static void drawEdgeWarning(double x, double y);   // 實心地面邊緣的紅白斜線
    static void drawTiled(ALLEGRO_BITMAP* tile, const Rect& box);   // 圖塊重複貼滿碰撞框

    Theme theme = Theme::Lakeside;
    std::string mapName;
    std::vector<Platform> platformList;
    Vec2 spawns[2];
    Rect safeArea;    // 在這個範圍內就不算場外
};
