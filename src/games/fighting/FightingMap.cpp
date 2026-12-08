#include "games/fighting/FightingMap.h"

#include "core/Game.h"
#include "games/fighting/FightingConfig.h"

#include <allegro5/allegro_primitives.h>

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
    m.waterY = 630;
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
    const double w = FightingConfig::EDGE_WARNING_W;
    const double h = 14;
    al_draw_filled_rectangle(x, y, x + w, y + h, al_map_rgb(205, 60, 50));
    for (double k = 0; k + 8 <= w; k += 10) {
        al_draw_line(x + k, y + h, x + k + 8, y, al_map_rgb(245, 235, 225), 3);
    }
}

// ───────────────────────── 繪製（F3：簡單圖形，計畫 007 換背景圖） ─────────────────────────

void FightingMap::draw() const {
    // 不用 al_clear_to_color：選地圖畫面會把整張地圖縮小畫在卡片裡
    if (theme == Theme::Lakeside) drawLakesideBackground();
    else drawRooftopBackground();

    for (const Platform& p : platformList) {
        const Rect& b = p.box;
        if (p.speedX != 0) {
            // 吊籃：平台＋兩條吊索
            al_draw_line(b.x + 12, 0, b.x + 12, b.y, al_map_rgb(70, 70, 80), 2);
            al_draw_line(b.right() - 12, 0, b.right() - 12, b.y, al_map_rgb(70, 70, 80), 2);
            al_draw_filled_rectangle(b.x, b.y, b.right(), b.y + 30, al_map_rgb(200, 170, 60));
            al_draw_rectangle(b.x, b.y, b.right(), b.y + 30, al_map_rgb(60, 55, 40), 2);
        } else if (p.passThrough) {
            // 木板平台
            al_draw_filled_rectangle(b.x, b.y, b.right(), b.bottom(), al_map_rgb(150, 105, 70));
            al_draw_line(b.x, b.y + 2, b.right(), b.y + 2, al_map_rgb(190, 145, 100), 3);
        } else {
            if (theme == Theme::Lakeside) {
                // 地面：草皮 + 泥土
                al_draw_filled_rectangle(b.x, b.y, b.right(), b.bottom(), al_map_rgb(120, 95, 70));
                al_draw_filled_rectangle(b.x, b.y, b.right(), b.y + 14, al_map_rgb(95, 150, 80));
            } else {
                // 屋頂：水泥 + 女兒牆 + 窗戶
                al_draw_filled_rectangle(b.x, b.y, b.right(), b.bottom(), al_map_rgb(95, 95, 110));
                al_draw_filled_rectangle(b.x, b.y, b.right(), b.y + 14, al_map_rgb(150, 150, 160));
                for (double wy = b.y + 50; wy + 34 < b.bottom(); wy += 70) {
                    for (double wx = b.x + 30; wx + 40 < b.right(); wx += 80) {
                        al_draw_filled_rectangle(wx, wy, wx + 40, wy + 34, al_map_rgb(230, 200, 120));
                    }
                }
            }
            // 兩端邊緣：紅白警示斜線，提醒「再過去就會掉下去」
            drawEdgeWarning(b.x, b.y);
            drawEdgeWarning(b.right() - FightingConfig::EDGE_WARNING_W, b.y);
        }
    }
}

void FightingMap::drawLakesideBackground() const {
    const float W = Game::SCREEN_W;
    const float H = Game::SCREEN_H;
    // 天空（低彩度，不搶角色焦點）
    al_draw_filled_rectangle(0, 0, W, H, al_map_rgb(176, 196, 214));
    // 遠方樹林
    al_draw_filled_rectangle(0, 520, W, waterY, al_map_rgb(120, 150, 125));
    // 湖
    al_draw_filled_rectangle(0, waterY, W, H, al_map_rgb(92, 130, 170));
    for (int i = 0; i < 6; ++i) {   // 水波紋
        double y = waterY + 18 + i * 16;
        al_draw_line(0, y, W, y, al_map_rgb(110, 150, 190), 2);
    }
}

void FightingMap::drawRooftopBackground() const {
    const float W = Game::SCREEN_W;
    const float H = Game::SCREEN_H;
    // 夜空
    al_draw_filled_rectangle(0, 0, W, H, al_map_rgb(48, 50, 88));
    // 遠方山與城市燈光
    al_draw_filled_rectangle(0, 470, W, H, al_map_rgb(40, 42, 70));
    for (int i = 0; i < 16; ++i) {
        float x = 30 + i * 80.0f;
        al_draw_filled_rectangle(x, 485 + (i % 3) * 10, x + 6, 491 + (i % 3) * 10, al_map_rgb(230, 200, 120));
    }
}
