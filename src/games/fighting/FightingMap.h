#pragma once

#include "utils/Rect.h"
#include "utils/Vec2.h"

#include <allegro5/allegro.h>

#include <string>
#include <vector>

class ResourceManager;

// 對打地圖的座標一律是「世界座標」（FightingConfig::WORLD_W × WORLD_H = 1506×847）；
// 只有背景圖是螢幕座標（1280×720），見 drawBackground / drawPlatforms 的分工。

// 一塊平台
// passThrough = true：單向平台，只能從上面踩上去，從下面跳可以穿過，也可以按 下＋跳 往下穿
// passThrough = false：實心地面，四面都會擋
// speedX ≠ 0：左右移動平台，在 minX～maxX（平台左緣）之間來回
// speedY ≠ 0：上下浮動平台，在 minY～maxY（平台頂端）之間來回
struct Platform {
    Rect box;
    bool passThrough;
    double speedX = 0;
    double minX = 0;
    double maxX = 0;
    double startX = 0;    // 每回合回到這裡
    double deltaX = 0;    // 這一幀移動了多少（站在上面的人要跟著移動）
    double speedY = 0;
    double minY = 0;
    double maxY = 0;
    double startY = 0;
    double deltaY = 0;

    // 外觀（計畫 013 M6）：一張整張繪製的像素圖，水平置中在碰撞框上
    // imageTopOffset：「平台頂面」在圖中離圖片上緣幾個世界像素；畫圖時圖片上緣 = box.y − imageTopOffset，
    //   頂面才會剛好對齊碰撞線（水塔塔身、涼亭柱子、木樁這些延伸到碰撞線下方的部分不影響判定）
    // image = nullptr 或檔案不存在 → 退回舊的圖塊畫法
    const char* image = nullptr;
    double imageTopOffset = 0;
    bool flipX = false;           // 右半邊用左半邊的圖水平翻轉
    bool cables = false;          // 吊索從畫面上緣垂下來接到平台兩端（擦窗吊籃）
    ALLEGRO_BITMAP* bitmap = nullptr;   // loadArt() 解析出來的圖（沒有圖就是 nullptr）
};

// 不參與碰撞的裝飾物件：畫在平台後面、角色後面
struct Decoration {
    const char* image;
    Rect drawRect;    // 世界座標，圖會縮放到這個大小
    bool flipX = false;
    ALLEGRO_BITMAP* bitmap = nullptr;
};

// 一條繩子（晾衣繩）：兩端的世界座標
struct Rope {
    Vec2 from;
    Vec2 to;
};

// 支撐（程式畫的粗線）：讓懸空的平台看起來有東西撐著（天線台的鐵柱、冷氣機架的支架、柳枝的樹幹）
// 只是裝飾，不參與碰撞（計畫 013 M6 程式審查 🟡1）
struct Support {
    enum class Kind { Steel, Wood };
    Vec2 from;
    Vec2 to;
    float thickness;
    Kind kind;
};

// 對打地圖：平台、出局邊界、出生點，以及背景繪製
// 地圖只是「資料」，角色怎麼和平台碰撞寫在 PlatformCharacter
class FightingMap {
public:
    enum class Theme { Lakeside, Rooftop };

    // 成功湖畔：湖心島主地面、木棧板、涼亭屋頂、柳枝，兩側各一艘上下浮動的小船（左右對稱）
    static FightingMap lakeside();
    // 宿舍頂樓：左右兩棟樓，中間是左右移動的清潔吊籃，水塔、晾衣架、冷氣機架、天線台（左右對稱）
    static FightingMap rooftop();

    const std::string& name() const;
    const std::vector<Platform>& platforms() const;
    Vec2 spawnPoint(int playerIndex) const;   // playerIndex = 1 或 2

    // 角色位置（腳底中心）超出出局邊界 → 場外
    bool isOutOfBounds(const Vec2& feet) const;

    void update(double dt);   // 移動平台前進，記下 deltaX / deltaY
    void reset();             // 移動平台回到起點（每回合開始）

    // 把每塊平台與裝飾的圖載入一次（檔案不存在就留 nullptr）；地圖建好之後呼叫一次
    void loadArt(ResourceManager& res);

    // 繪製分兩段（因為世界會縮放、背景不會）：
    // drawBackground：螢幕座標，背景圖填滿 1280×720；呼叫端用「螢幕」轉換畫
    void drawBackground(ResourceManager& res) const;
    // drawPlatforms：世界座標，吊索、裝飾、平台；呼叫端要先套好世界縮放轉換
    void drawPlatforms(ResourceManager& res) const;

private:
    static void drawTiled(ALLEGRO_BITMAP* tile, const Rect& box);   // 圖塊重複貼滿碰撞框（缺圖時的退回畫法）
    void drawFallback(ResourceManager& res, const Platform& p) const;
    static void drawRope(const Vec2& from, const Vec2& to, ALLEGRO_COLOR outline, ALLEGRO_COLOR fill, double sag,
                         float thickness);

    Theme theme = Theme::Lakeside;
    std::string mapName;
    std::vector<Platform> platformList;
    std::vector<Decoration> decorations;
    std::vector<Rope> ropes;
    std::vector<Support> supports;
    Vec2 spawns[2];
    Rect safeArea;    // 在這個範圍內就不算場外
};
