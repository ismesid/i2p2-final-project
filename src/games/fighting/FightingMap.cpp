#include "games/fighting/FightingMap.h"

#include "core/Game.h"
#include "core/ResourceManager.h"
#include "games/fighting/FightingAssets.h"
#include "games/fighting/FightingConfig.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>

using namespace FightingConfig;

namespace {
// 出局邊界：左右超出世界 100 px、或掉到世界下方 100 px（上方不設限，被打高還會掉回來）
Rect standardSafeArea() { return Rect(-100, -100000, WORLD_W + 200, 100000 + WORLD_H + 100); }

// 左右對稱：左半邊的 (x, 寬 w) 鏡射到右半邊 → 世界中線（x = 753）的另一側
double mirrorX(double x, double w) { return WORLD_W - x - w; }

// 有外觀的平台。imageTopOffset＝平台頂面在圖中的 y（世界像素），數字由 reference/013-art/proc_maps.py 算出
Platform makePlatform(const Rect& box, bool passThrough, const char* image, double imageTopOffset, bool flipX = false) {
    Platform p{box, passThrough};
    p.image = image;
    p.imageTopOffset = imageTopOffset;
    p.flipX = flipX;
    return p;
}

ALLEGRO_BITMAP* loadIfExists(ResourceManager& res, const char* path) {
    return (path && al_filename_exists(path)) ? res.bitmap(path) : nullptr;
}
}  // namespace

// ───────────────────────── 成功湖畔 v2（計畫 013 §3.10，世界座標 1506×847）─────────────────────────
// 左右對稱（中線 x = 753）：兩人的出生點和可用地形完全一樣。浮空平台全部可下穿。
FightingMap FightingMap::lakeside() {
    FightingMap m;
    m.theme = Theme::Lakeside;
    m.mapName = "成功湖畔";

    // 湖心島主地面（實心）：寬 900、頂面 y=727，一路到世界底；兩側是湖，掉下去出局
    m.platformList.push_back(makePlatform(Rect(303, 727, 900, WORLD_H - 727), false, FightingAssets::LAKE_GROUND, 8));

    // 木棧板：比地面高 120（一段跳約 180 跳得上去）
    m.platformList.push_back(makePlatform(Rect(373, 607, 180, 16), true, FightingAssets::LAKE_DOCK, 0));
    m.platformList.push_back(makePlatform(Rect(mirrorX(373, 180), 607, 180, 16), true, FightingAssets::LAKE_DOCK, 0, true));

    // 涼亭屋頂：寬 200 剛好是涼亭屋脊那一段平的部分（兩側翹起的飛簷不能站）；柱子和基座是圖的一部分，沒有碰撞
    m.platformList.push_back(makePlatform(Rect(653, 527, 200, 16), true, FightingAssets::LAKE_PAVILION, 0));

    // 柳樹粗枝（樹幹在外側）：從木棧板水平空隙 13、高低差 120
    m.platformList.push_back(makePlatform(Rect(200, 487, 160, 16), true, FightingAssets::LAKE_WILLOW, 6));
    m.platformList.push_back(makePlatform(Rect(mirrorX(200, 160), 487, 160, 16), true, FightingAssets::LAKE_WILLOW, 6, true));
    // 柳枝的樹幹：從枝幹外側的斷口斜斜往下插進湖裡，看起來是長在湖邊的柳樹，不是飄在空中
    m.supports.push_back({Vec2(209, 492), Vec2(190, WORLD_H), 14, Support::Kind::Wood});
    m.supports.push_back({Vec2(mirrorX(209, 0), 492), Vec2(mirrorX(190, 0), WORLD_H), 14, Support::Kind::Wood});

    // 小船：在 y 697～737 之間上下浮動（左右兩艘同相位）；被打飛到場邊時可以踩它救回
    for (int side = 0; side < 2; ++side) {
        Platform boat = makePlatform(Rect(side == 0 ? 150 : mirrorX(150, 130), 717, 130, 16), true,
                                     FightingAssets::LAKE_BOAT, 0, side == 1);
        boat.speedY = BOAT_SPEED;
        boat.minY = 697;
        boat.maxY = 737;
        boat.startY = 717;
        m.platformList.push_back(boat);
    }

    // 裝飾（不參與碰撞，畫在平台和角色後面）：路燈、岸邊石塊、水邊蘆葦
    m.decorations.push_back({FightingAssets::DECO_LAMP, Rect(338, 557, 28, 174)});
    m.decorations.push_back({FightingAssets::DECO_LAMP, Rect(mirrorX(338, 28), 557, 28, 174), true});
    m.decorations.push_back({FightingAssets::DECO_ROCK, Rect(395, 697, 76, 38)});
    m.decorations.push_back({FightingAssets::DECO_ROCK, Rect(mirrorX(395, 76), 697, 76, 38), true});
    m.decorations.push_back({FightingAssets::DECO_REED, Rect(252, 655, 64, 90)});
    m.decorations.push_back({FightingAssets::DECO_REED, Rect(mirrorX(252, 64), 655, 64, 90), true});

    m.spawns[0] = Vec2(513, 727);
    m.spawns[1] = Vec2(mirrorX(513, 0), 727);   // 993
    m.safeArea = standardSafeArea();
    return m;
}

// ───────────────────────── 宿舍頂樓 v2（劇情模式固定用這張）─────────────────────────
// 左右對稱：P1 站左、P2 站右，起點條件完全相同。兩棟樓中間空隙 360 px，掉下去就出局。
// 過去的走法：搭吊籃（最快）、從水塔跳到中央晾衣架、或冒險二段跳。
FightingMap FightingMap::rooftop() {
    FightingMap m;
    m.theme = Theme::Rooftop;
    m.mapName = "宿舍頂樓";

    // 兩棟樓（實心）：樓頂 y=687，一路到世界底（圖片是樓身，外牆磚和窗）
    m.platformList.push_back(makePlatform(Rect(173, 687, 400, WORLD_H - 687), false, FightingAssets::ROOF_LEFT, 18));
    m.platformList.push_back(makePlatform(Rect(mirrorX(173, 400), 687, 400, WORLD_H - 687), false, FightingAssets::ROOF_RIGHT, 18));

    // 外牆清潔吊籃：可下穿；左緣在 573～773 之間來回，涵蓋整個缺口，每回合從正中間（673）開始
    Platform gondola = makePlatform(Rect(673, 627, 160, 16), true, FightingAssets::GONDOLA, 40);
    gondola.speedX = GONDOLA_SPEED;
    gondola.minX = 573;
    gondola.maxX = 773;
    gondola.startX = 673;
    gondola.cables = true;
    m.platformList.push_back(gondola);

    // 水塔頂：站在塔頂（塔身和支架畫在樓頂上，沒有碰撞）
    m.platformList.push_back(makePlatform(Rect(283, 557, 160, 16), true, FightingAssets::ROOF_WATER_TANK, 22));
    m.platformList.push_back(makePlatform(Rect(mirrorX(283, 160), 557, 160, 16), true, FightingAssets::ROOF_WATER_TANK, 22, true));

    // 中央晾衣架：要二段跳，或從水塔頂跳上去（水平空隙 210、高低差 100）
    m.platformList.push_back(makePlatform(Rect(653, 457, 200, 16), true, FightingAssets::ROOF_LAUNDRY, 2));

    // 外側冷氣機架：被打飛到樓外時可以踩它救回（與樓頂水平空隙 13、高低差 70）
    m.platformList.push_back(makePlatform(Rect(50, 617, 110, 16), true, FightingAssets::ROOF_AC_RACK, 0));
    m.platformList.push_back(makePlatform(Rect(mirrorX(50, 110), 617, 110, 16), true, FightingAssets::ROOF_AC_RACK, 0, true));

    // 高處天線台：從水塔頂水平空隙 33、高低差 120；整張地圖最高的平台（螢幕 y ≈ 371，在 HUD 之下）
    m.platformList.push_back(makePlatform(Rect(120, 437, 130, 16), true, FightingAssets::ROOF_ANTENNA_DECK, 168));
    m.platformList.push_back(makePlatform(Rect(mirrorX(120, 130), 437, 130, 16), true, FightingAssets::ROOF_ANTENNA_DECK, 168, true));

    // 支撐：天線台用兩根鐵柱加一根斜撐立在樓頂上（天線台 x 120～250 和樓頂 173～573 有重疊）；
    // 冷氣機架用一根橫桿加一根斜撐鎖在樓的外牆（x = 173）。右半邊鏡像
    const Support leftSupports[] = {
        {Vec2(185, 452), Vec2(185, 690), 4, Support::Kind::Steel},
        {Vec2(238, 452), Vec2(238, 690), 4, Support::Kind::Steel},
        {Vec2(185, 560), Vec2(238, 640), 2, Support::Kind::Steel},
        {Vec2(150, 622), Vec2(176, 622), 4, Support::Kind::Steel},
        {Vec2(140, 648), Vec2(176, 676), 3, Support::Kind::Steel},
    };
    for (const Support& s : leftSupports) {
        m.supports.push_back(s);
        m.supports.push_back({Vec2(mirrorX(s.from.x, 0), s.from.y), Vec2(mirrorX(s.to.x, 0), s.to.y), s.thickness,
                              s.kind});
    }

    // 晾衣繩：從兩邊水塔頂拉到晾衣架兩端，讓晾衣架不是憑空懸著（畫在平台後面，水塔會蓋住繩子的端點）
    m.ropes.push_back({Vec2(655, 461), Vec2(425, 560)});
    m.ropes.push_back({Vec2(851, 461), Vec2(mirrorX(425, 0), 560)});

    // 裝飾（不參與碰撞）：樓頂上的冷氣室外機、欄杆；底部藏在樓頂帶子後面，看起來是擺在樓頂
    m.decorations.push_back({FightingAssets::DECO_AC_UNIT, Rect(215, 638, 64, 52)});
    m.decorations.push_back({FightingAssets::DECO_AC_UNIT, Rect(mirrorX(215, 64), 638, 64, 52), true});
    m.decorations.push_back({FightingAssets::DECO_RAILING, Rect(451, 668, 120, 22)});
    m.decorations.push_back({FightingAssets::DECO_RAILING, Rect(mirrorX(451, 120), 668, 120, 22), true});

    m.spawns[0] = Vec2(373, 687);
    m.spawns[1] = Vec2(mirrorX(373, 0), 687);   // 1133
    m.safeArea = standardSafeArea();
    return m;
}

const std::string& FightingMap::name() const { return mapName; }
const std::vector<Platform>& FightingMap::platforms() const { return platformList; }
Vec2 FightingMap::spawnPoint(int playerIndex) const { return spawns[playerIndex == 1 ? 0 : 1]; }

bool FightingMap::isOutOfBounds(const Vec2& feet) const { return !safeArea.contains(feet.x, feet.y); }

void FightingMap::update(double dt) {
    for (Platform& p : platformList) {
        p.deltaX = 0;
        p.deltaY = 0;
        if (p.speedX != 0) {
            double oldX = p.box.x;
            p.box.x += p.speedX * dt;
            // 碰到範圍兩端就掉頭
            if (p.box.x > p.maxX) {
                p.box.x = p.maxX;
                p.speedX = -p.speedX;
            } else if (p.box.x < p.minX) {
                p.box.x = p.minX;
                p.speedX = -p.speedX;
            }
            p.deltaX = p.box.x - oldX;
        }
        if (p.speedY != 0) {
            double oldY = p.box.y;
            p.box.y += p.speedY * dt;
            if (p.box.y > p.maxY) {
                p.box.y = p.maxY;
                p.speedY = -p.speedY;
            } else if (p.box.y < p.minY) {
                p.box.y = p.minY;
                p.speedY = -p.speedY;
            }
            p.deltaY = p.box.y - oldY;
        }
    }
}

void FightingMap::reset() {
    for (Platform& p : platformList) {
        p.deltaX = 0;
        p.deltaY = 0;
        if (p.speedX != 0) {
            p.box.x = p.startX;
            if (p.speedX < 0) p.speedX = -p.speedX;   // 每回合都從起點往右開始
        }
        if (p.speedY != 0) {
            p.box.y = p.startY;
            if (p.speedY < 0) p.speedY = -p.speedY;   // 每回合都從起點往下開始
        }
    }
}

void FightingMap::loadArt(ResourceManager& res) {
    // 圖片由 ResourceManager 持有；缺檔的平台 bitmap 留 nullptr → drawFallback，裝飾則直接不畫
    for (Platform& p : platformList) p.bitmap = loadIfExists(res, p.image);
    for (Decoration& d : decorations) d.bitmap = loadIfExists(res, d.image);
}

void FightingMap::drawTiled(ALLEGRO_BITMAP* tile, const Rect& box) {
    // 把圖塊橫向、直向重複貼滿碰撞框；最後一塊只畫剩下的部分（不超出碰撞框）
    if (!tile) return;
    const double tw = al_get_bitmap_width(tile);
    const double th = al_get_bitmap_height(tile);
    for (double y = box.y; y < box.bottom(); y += th) {
        double h = std::min(th, box.bottom() - y);
        for (double x = box.x; x < box.right(); x += tw) {
            double w = std::min(tw, box.right() - x);
            al_draw_bitmap_region(tile, 0, 0, w, h, x, y, 0);
        }
    }
}

void FightingMap::drawRope(const Vec2& from, const Vec2& to, ALLEGRO_COLOR outline, ALLEGRO_COLOR fill, double sag,
                           float thickness) {
    // 繩子中間可以稍微下垂（sag = 最低點下垂幾 px，拋物線），用 8 小段直線畫；
    // 先畫較粗的深色外框，再畫較細的本體
    const int segments = 8;
    for (int pass = 0; pass < 2; ++pass) {
        Vec2 prev = from;
        for (int i = 1; i <= segments; ++i) {
            double t = static_cast<double>(i) / segments;
            Vec2 cur(from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t + sag * 4 * t * (1 - t));
            al_draw_line(prev.x, prev.y, cur.x, cur.y, pass == 0 ? outline : fill, pass == 0 ? thickness + 2 : thickness);
            prev = cur;
        }
    }
}

// ───────────────────────── 繪製（計畫 013 M6：背景＋整張平台圖） ─────────────────────────

void FightingMap::drawBackground(ResourceManager& res) const {
    // 背景圖（1280×720，畫滿畫面）；不用 al_clear_to_color：選地圖畫面會把整張地圖縮小畫在卡片裡
    ALLEGRO_BITMAP* bg = res.bitmap(theme == Theme::Lakeside ? FightingAssets::BG_LAKESIDE : FightingAssets::BG_ROOFTOP);
    al_draw_scaled_bitmap(bg, 0, 0, al_get_bitmap_width(bg), al_get_bitmap_height(bg), 0, 0, Game::SCREEN_W,
                          Game::SCREEN_H, 0);
}

void FightingMap::drawPlatforms(ResourceManager& res) const {
    // 1. 繩子與吊索（最後面）
    const ALLEGRO_COLOR ropeOutline = al_map_rgb(48, 32, 44);
    const ALLEGRO_COLOR ropeFill = al_map_rgb(214, 172, 120);
    for (const Rope& r : ropes) drawRope(r.from, r.to, ropeOutline, ropeFill, 6, 1.5f);
    // 支撐（鐵柱、樹幹）：用同一個「深色外框＋本體」的畫法，顏色配合附近的圖（鐵件藍灰、柳樹深褐）
    for (const Support& s : supports) {
        const bool steel = (s.kind == Support::Kind::Steel);
        drawRope(s.from, s.to, steel ? al_map_rgb(24, 24, 44) : al_map_rgb(45, 26, 22),
                 steel ? al_map_rgb(118, 128, 168) : al_map_rgb(112, 70, 46), 0, s.thickness);
    }
    for (const Platform& p : platformList) {
        if (!p.cables || !p.bitmap) continue;
        // 吊籃的兩條吊索：從世界上緣再往上 20 px（畫面震動時上端不會露出空白）垂下來，接在圖上兩個吊環的位置（離左右邊約 10 px、圖上緣往下 6 px）
        const double attachY = p.box.y - p.imageTopOffset + 6;
        const ALLEGRO_COLOR cableOutline = al_map_rgb(24, 24, 44);
        const ALLEGRO_COLOR cableFill = al_map_rgb(150, 162, 206);
        drawRope(Vec2(p.box.x + 10, -20), Vec2(p.box.x + 10, attachY), cableOutline, cableFill, 0, 2);
        drawRope(Vec2(p.box.right() - 10, -20), Vec2(p.box.right() - 10, attachY), cableOutline, cableFill, 0, 2);
    }

    // 2. 裝飾物件（畫在平台後面）
    for (const Decoration& d : decorations) {
        if (!d.bitmap) continue;
        al_draw_scaled_bitmap(d.bitmap, 0, 0, al_get_bitmap_width(d.bitmap), al_get_bitmap_height(d.bitmap), d.drawRect.x,
                              d.drawRect.y, d.drawRect.w, d.drawRect.h, d.flipX ? ALLEGRO_FLIP_HORIZONTAL : 0);
    }

    // 3. 平台：整張圖水平置中在碰撞框上，圖片上緣 = 碰撞框頂端 − imageTopOffset → 頂面對齊碰撞線
    for (const Platform& p : platformList) {
        if (!p.bitmap) {
            drawFallback(res, p);
            continue;
        }
        const int bw = al_get_bitmap_width(p.bitmap);
        const int bh = al_get_bitmap_height(p.bitmap);
        const double w = bw * MAP_ART_SCALE;
        const double h = bh * MAP_ART_SCALE;
        al_draw_scaled_bitmap(p.bitmap, 0, 0, bw, bh, p.box.center().x - w / 2, p.box.y - p.imageTopOffset, w, h,
                              p.flipX ? ALLEGRO_FLIP_HORIZONTAL : 0);
    }
}

// 缺圖時的退回畫法（計畫 007 的舊圖塊；沒有警示條）：保證素材不齊也能玩
void FightingMap::drawFallback(ResourceManager& res, const Platform& p) const {
    const Rect& b = p.box;
    if (p.speedX != 0) {
        // 吊籃：兩條吊索＋吊籃圖
        al_draw_line(b.x + 12, 0, b.x + 12, b.y, al_map_rgb(40, 40, 50), 2);
        al_draw_line(b.right() - 12, 0, b.right() - 12, b.y, al_map_rgb(40, 40, 50), 2);
        ALLEGRO_BITMAP* g = res.bitmap(FightingAssets::TILE_GONDOLA);
        al_draw_scaled_bitmap(g, 0, 0, al_get_bitmap_width(g), al_get_bitmap_height(g), b.x, b.y, b.w,
                              al_get_bitmap_height(g), 0);
    } else if (p.passThrough) {
        drawTiled(res.bitmap(FightingAssets::TILE_PLANK), b);   // 木棧板浮台
    } else if (theme == Theme::Lakeside) {
        drawTiled(res.bitmap(FightingAssets::TILE_GROUND), b);
        // 兩端石塊邊緣（右端水平翻轉）
        ALLEGRO_BITMAP* e = res.bitmap(FightingAssets::TILE_GROUND_EDGE);
        al_draw_bitmap(e, b.x, b.y, 0);
        al_draw_bitmap(e, b.right() - al_get_bitmap_width(e), b.y, ALLEGRO_FLIP_HORIZONTAL);
    } else {
        drawTiled(res.bitmap(FightingAssets::TILE_ROOF), b);
        ALLEGRO_BITMAP* top = res.bitmap(FightingAssets::TILE_ROOF_TOP);
        drawTiled(top, Rect(b.x, b.y, b.w, std::min<double>(al_get_bitmap_height(top), b.h)));
    }
}
