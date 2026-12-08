#include "games/fighting/FightingMap.h"

#include "core/Game.h"
#include "core/ResourceManager.h"
#include "games/fighting/FightingAssets.h"
#include "games/fighting/FightingConfig.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>

namespace {
// 出局邊界：左右超出畫面 100 px、或掉到畫面下方 100 px（上方不設限，被打高還會掉回來）
Rect standardSafeArea() { return Rect(-100, -100000, Game::SCREEN_W + 200, 100000 + Game::SCREEN_H + 100); }
}  // namespace

FightingMap FightingMap::lakeside() {
    FightingMap m;
    m.theme = Theme::Lakeside;
    m.mapName = "成功湖畔";

    // 地面：寬 900 置中，從 y=600 一路到畫面底部（兩側是湖）
    const double groundW = 900;
    const double groundX = (Game::SCREEN_W - groundW) / 2;
    m.platformList.push_back({Rect(groundX, 600, groundW, Game::SCREEN_H - 600), false});

    // 3 個可下穿平台：左、右比地面高 130 px（一段跳約 180 px 跳得上去），中間再高 130 px
    m.platformList.push_back({Rect(250, 470, 200, 16), true});
    m.platformList.push_back({Rect(540, 340, 200, 16), true});
    m.platformList.push_back({Rect(830, 470, 200, 16), true});

    m.spawns[0] = Vec2(440, 600);
    m.spawns[1] = Vec2(840, 600);
    m.safeArea = standardSafeArea();
    return m;
}

FightingMap FightingMap::rooftop() {
    FightingMap m;
    m.theme = Theme::Rooftop;
    m.mapName = "宿舍頂樓";

    // 左屋頂（低）x 80～460，頂端 y=570；右屋頂（高）x 840～1200，頂端 y=440
    // 高差 130 px（一段跳約 180 px 跳得上去）；中間缺口 380 px（單跳水平約 230 px 跳不過，要二段跳或搭吊籃）
    m.platformList.push_back({Rect(80, 570, 380, Game::SCREEN_H - 570), false});
    m.platformList.push_back({Rect(840, 440, 360, Game::SCREEN_H - 440), false});

    // 外牆清潔吊籃：可下穿，左緣在 460～680 之間來回 → 涵蓋整個缺口（460～840）
    Platform gondola{Rect(460, 520, 160, 16), true};
    gondola.speedX = FightingConfig::GONDOLA_SPEED;
    gondola.minX = 460;
    gondola.maxX = 840 - 160;
    gondola.startX = 460;
    m.platformList.push_back(gondola);

    // 兩個小平台：左邊的晾衣架、右邊的水塔頂
    m.platformList.push_back({Rect(170, 440, 170, 16), true});
    m.platformList.push_back({Rect(950, 310, 160, 16), true});

    m.spawns[0] = Vec2(300, 570);
    m.spawns[1] = Vec2(1000, 440);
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
        if (p.speedX == 0) continue;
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
}

void FightingMap::reset() {
    for (Platform& p : platformList) {
        if (p.speedX == 0) continue;
        p.box.x = p.startX;
        if (p.speedX < 0) p.speedX = -p.speedX;   // 每回合都從起點往右開始
        p.deltaX = 0;
    }
}

void FightingMap::drawEdgeWarning(double x, double y) {
    // 紅白斜線（細一點，畫在圖塊上方）：提醒「再過去就會掉下去」
    const double w = FightingConfig::EDGE_WARNING_W;
    const double h = 8;
    al_draw_filled_rectangle(x, y, x + w, y + h, al_map_rgba(205, 60, 50, 220));
    for (double k = 0; k + 6 <= w; k += 8) {
        al_draw_line(x + k, y + h, x + k + 6, y, al_map_rgb(245, 235, 225), 2);
    }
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

// ───────────────────────── 繪製（計畫 007：背景圖＋圖塊） ─────────────────────────

void FightingMap::draw(ResourceManager& res) const {
    // 背景圖（1280×720，畫滿畫面）；不用 al_clear_to_color：選地圖畫面會把整張地圖縮小畫在卡片裡
    ALLEGRO_BITMAP* bg = res.bitmap(theme == Theme::Lakeside ? FightingAssets::BG_LAKESIDE : FightingAssets::BG_ROOFTOP);
    al_draw_scaled_bitmap(bg, 0, 0, al_get_bitmap_width(bg), al_get_bitmap_height(bg), 0, 0, Game::SCREEN_W,
                          Game::SCREEN_H, 0);

    for (const Platform& p : platformList) {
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
        } else {
            if (theme == Theme::Lakeside) {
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
            drawEdgeWarning(b.x, b.y);
            drawEdgeWarning(b.right() - FightingConfig::EDGE_WARNING_W, b.y);
        }
    }
}
