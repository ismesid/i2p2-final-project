#include "games/fighting/StudentCutIn.h"

#include "core/Game.h"
#include "games/fighting/FightingAssets.h"
#include "games/fighting/FightingConfig.h"

#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <cmath>

namespace {
ALLEGRO_COLOR paperColor() { return al_map_rgb(245, 236, 215); }
ALLEGRO_COLOR coverColor() { return al_map_rgb(110, 20, 30); }   // 原文書封面的暗紅
ALLEGRO_COLOR goldColor() { return al_map_rgb(210, 170, 80); }
}  // namespace

StudentCutIn::StudentCutIn(ResourceManager& res, bool flip) : UltimateCutIn(res, FightingAssets::ULT_STUDENT, flip) {}

double StudentCutIn::windupTime() const { return FightingConfig::ULT_WINDUP_STUDENT; }
double StudentCutIn::sceneTime() const { return FightingConfig::ULT_SCENE_STUDENT; }

void StudentCutIn::drawWindupFx(double t, const Vec2& feet, int facing) {
    const float bx = static_cast<float>(feet.x + facing * 18);
    const float by = static_cast<float>(feet.y - 118);
    if (t > 0.04 && t < 0.15) {
        // 「…」：三個小黑點（不靠字型，像素風）
        drawBubble(bx, by, 34, 20);
        for (int i = 0; i < 3; ++i) {
            float x = bx - 9 + i * 9;
            al_draw_filled_rectangle(x - 2, by - 2, x + 2, by + 2, al_map_rgb(40, 30, 50));
        }
    } else if (t > 0.17 && t < 0.30) {
        drawBubble(bx, by, 44, 24);
        drawSmallText("???", bx, by - 10, 18, al_map_rgb(200, 40, 50));
    } else if (t >= 0.30) {
        // 闔書瞬間：三張紙片從書那裡往上噴
        double p = progress(t, 0.30, windupTime());
        const float ox = static_cast<float>(feet.x + facing * 20);
        const float oy = static_cast<float>(feet.y - 48);
        for (int i = 0; i < 3; ++i) {
            float x = static_cast<float>(ox + facing * (8 + i * 10) * p);
            float y = static_cast<float>(oy - (40 + i * 18) * p);
            al_draw_filled_rectangle(x - 3, y - 4, x + 3, y + 4, paperColor());
        }
    }
}

void StudentCutIn::drawPaper(float rightEdge) const {
    if (rightEdge <= 0) return;
    const float h = Game::SCREEN_H;
    fillRect(0, 0, rightEdge, h, paperColor());
    // 橫線筆記紙：淡藍橫線＋左邊紅色邊線
    for (float y = 70; y < h; y += 48) fillRect(0, y, rightEdge, y + 2, al_map_rgb(185, 200, 220));
    if (rightEdge > 112) fillRect(108, 0, 112, h, al_map_rgb(215, 110, 110));
    // 書頁邊緣的陰影（翻頁中才看得到）
    if (rightEdge < Game::SCREEN_W) fillRect(rightEdge - 10, 0, rightEdge, h, al_map_rgb(205, 190, 160));
    // 淡淡的算式（ASCII，字型一定有）
    const char* formulas[] = {"dy/dx = 0", "x^2 + 1 = y", "lim f(x)", "QED", "S = 1/2 at^2"};
    const float fx[] = {170, 560, 300, 820, 640};
    const float fy[] = {120, 220, 455, 600, 650};
    for (int i = 0; i < 5; ++i) {
        if (fx[i] + 120 > rightEdge) continue;
        drawTitle(formulas[i], fx[i], fy[i], 26, al_map_rgb(150, 150, 165), paperColor(), 0.8f, ALLEGRO_ALIGN_LEFT);
    }
}

void StudentCutIn::drawScene(double t) {
    const float w = Game::SCREEN_W;
    const float h = Game::SCREEN_H;

    if (t < 0.64) {
        // 1. 壓暗＋幾張書頁從下方飛起
        fillScreen(fade(al_map_rgb(30, 12, 24), static_cast<float>(0.9 * progress(t, 0, 0.05))));
        if (t < 0.12) {
            double p = progress(t, 0, 0.12);
            for (int i = 0; i < 6; ++i) {
                float x = 120 + i * 190;
                float y = static_cast<float>(h + 20 - p * (420 + i * 40));
                fillRect(x, y, x + 34, y + 46, paperColor());
            }
        }
        // 2. 一大張書頁從左往右翻過，蓋滿畫面
        if (t > 0.03) drawPaper(static_cast<float>(easeOut(progress(t, 0.03, 0.15)) * (w + 20)));
        // 3. 特寫從左滑入，之後慢慢推近
        if (t > 0.12) {
            double dx = -260 * (1 - easeOut(progress(t, 0.12, 0.24)));
            drawArt(1.0 + 0.06 * progress(t, 0.12, 0.58), dx, 0, static_cast<float>(progress(t, 0.12, 0.16)));
        }
        // 4. 「證明從略」砸下（從 2.2 倍縮回 1 倍）＋紅色底線劃過
        if (t > 0.26) {
            float s = static_cast<float>(1 + 1.2 * (1 - easeOut(progress(t, 0.26, 0.31))));
            drawTitle("證明從略", 1010, 80, 104, al_map_rgb(250, 240, 220), coverColor(),
                      static_cast<float>(progress(t, 0.26, 0.28)), ALLEGRO_ALIGN_CENTRE, s);
            float lw = static_cast<float>(440 * progress(t, 0.31, 0.37));
            fillRect(790, 214, 790 + lw, 224, al_map_rgb(200, 30, 40));
        }
    }

    // 5. 暗紅書封從右邊掃進來蓋滿，再往左掃出去，露出（凍結中的）戰場
    if (t >= 0.58 && t < 0.64) {
        float x = static_cast<float>(w - w * easeOut(progress(t, 0.58, 0.64)));
        fillRect(x, 0, w, h, coverColor());
        fillRect(x, 0, x + 14, h, goldColor());
    } else if (t >= 0.64) {
        float right = static_cast<float>(w * (1 - easeOut(progress(t, 0.64, sceneTime()))));
        fillRect(0, 0, right, h, coverColor());
        fillRect(right - 14, 0, right, h, goldColor());
    }
}
