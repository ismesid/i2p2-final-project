#include "games/fighting/RoachyCutIn.h"

#include "core/Game.h"
#include "games/fighting/FightingAssets.h"
#include "games/fighting/FightingConfig.h"

#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <cmath>

namespace {
// 插畫裡 Roachy 兩隻眼睛的位置（1280×720 插畫上量的）：黑暗中的橘眼要飛到這裡，燈亮時剛好接上
const float EYE_L_X = 458;
const float EYE_R_X = 580;
const float EYE_Y = 390;

ALLEGRO_COLOR eyeColor() { return al_map_rgb(255, 140, 30); }
}  // namespace

RoachyCutIn::RoachyCutIn(ResourceManager& res, bool flip) : UltimateCutIn(res, FightingAssets::ULT_ROACHY, flip) {}

double RoachyCutIn::windupTime() const { return FightingConfig::ULT_WINDUP_ROACHY; }
double RoachyCutIn::sceneTime() const { return FightingConfig::ULT_SCENE_ROACHY; }

void RoachyCutIn::drawWindupFx(double t, const Vec2& feet, int facing) {
    const float x = static_cast<float>(feet.x);
    const float y = static_cast<float>(feet.y);
    if (t >= 0.117 && t < 0.25) {
        // 燈亮：一束淡黃三角形燈光從上方罩住＋「喀！」＋汗珠飛出去
        al_draw_filled_triangle(x, y - 250, x - 60, y, x + 60, y, fade(al_map_rgb(255, 240, 160), 0.35f));
        drawSmallText("喀!", x, y - 262, 20, al_map_rgb(255, 245, 200));
        double p = progress(t, 0.117, 0.25);
        for (int i = 0; i < 2; ++i) {
            float dx = static_cast<float>((i == 0 ? -1 : 1) * (10 + 24 * p));
            float dy = static_cast<float>(-95 - 20 * std::sin(p * ALLEGRO_PI));
            al_draw_filled_rectangle(x + dx - 2, y + dy - 3, x + dx + 2, y + dy + 3, al_map_rgb(150, 210, 255));
        }
    } else if (t >= 0.25) {
        // 燈滅：整個畫面幾乎全黑，只剩兩點橘眼
        fillScreen(fade(al_map_rgb(0, 0, 0), 0.88f));
        const float ey = y - 64;
        for (int i = 0; i < 2; ++i) {
            float ex = x + facing * (4 + i * 10);
            al_draw_filled_rectangle(ex - 2, ey - 2, ex + 3, ey + 3, eyeColor());
        }
    }
}

void RoachyCutIn::drawScene(double t) {
    const float w = Game::SCREEN_W;
    const float h = Game::SCREEN_H;

    if (t < 0.12) {
        // 1. 全黑：一對橘眼從遠處（小、靠近）飛到插畫眼睛的位置（大、分開）
        fillScreen(al_map_rgb(0, 0, 0));
        double p = easeOut(progress(t, 0, 0.12));
        float size = static_cast<float>(5 + 20 * p);
        float cx = (EYE_L_X + EYE_R_X) / 2;
        float half = static_cast<float>(14 + (EYE_R_X - EYE_L_X) / 2 * p);
        for (int i = 0; i < 2; ++i) {
            float ex = sx(cx + (i == 0 ? -half : half));
            float ey = static_cast<float>(EYE_Y + 30 * (1 - p));
            al_draw_filled_rectangle(ex - size / 2, ey - size / 2, ex + size / 2, ey + size / 2, eyeColor());
        }
        // 遠方的門縫光
        if (t > 0.06) fillRect(980, 0, 992, h, fade(al_map_rgb(255, 220, 140), 0.8f));
        return;
    }

    // 2. 燈亮：琥珀色背景＋放射光線；後半段背景慢慢變透明，露出戰場
    float bgAlpha = static_cast<float>(1 - progress(t, 0.55, sceneTime()));
    fillScreen(fade(al_map_rgb(235, 165, 70), bgAlpha));
    const float cx = sx((EYE_L_X + EYE_R_X) / 2);
    for (int i = 0; i < 16; ++i) {
        float ang = i * ALLEGRO_PI / 8;
        al_draw_line(cx, EYE_Y, cx + std::cos(ang) * 1500, EYE_Y + std::sin(ang) * 1500,
                     fade(al_map_rgb(255, 215, 130), 0.6f * bgAlpha), 26);
    }

    // 3. 特寫猛然彈出：140% → 105%，再慢慢推到 115%；最後往後縮小拉走
    double scale;
    float alpha = 1;
    if (t < 0.15) scale = 1.4;
    else if (t < 0.18) scale = 1.4 - 0.35 * progress(t, 0.15, 0.18);
    else scale = 1.05 + 0.10 * progress(t, 0.18, 0.52);
    if (t > 0.52) {
        scale = 1.15 - 0.65 * easeOut(progress(t, 0.52, sceneTime()));
        alpha = static_cast<float>(1 - progress(t, 0.55, sceneTime()));
    }
    drawArt(scale, 0, 0, alpha);
    // 燈亮瞬間白閃
    if (t < 0.14) fillScreen(fade(al_map_rgb(255, 255, 255), static_cast<float>(1 - progress(t, 0.12, 0.14))));

    // 4. 歪斜的「誰開燈的」＋晚一點才跳出的「！」
    if (t > 0.22) {
        float s = static_cast<float>(1 + 0.6 * (1 - easeOut(progress(t, 0.22, 0.27))));
        drawTitle("誰開燈的", 1000, 70, 96, al_map_rgb(255, 250, 235), al_map_rgb(90, 45, 20), alpha,
                  ALLEGRO_ALIGN_CENTRE, s, -8);
    }
    if (t > 0.28) {
        // 「！」永遠接在字的右邊（閱讀順序），不跟著翻轉：先算出標題在畫面上的中心，往右 215 px，
        // 再用 sx 換回 drawTitle 要的座標（sx 鏡射兩次＝原位）
        float bangX = sx(sx(1000) + 215);
        drawTitle("！", bangX, 40, 130, eyeColor(), al_map_rgb(90, 45, 20), alpha, ALLEGRO_ALIGN_CENTRE, 1, 12);
    }

    // 5. 收尾：棕橘色速度線往畫面一側拉
    if (t > 0.52) {
        double p = progress(t, 0.52, sceneTime());
        for (int i = 0; i < 14; ++i) {
            float y = 30.0f + i * 50;
            float len = static_cast<float>(300 + 200 * std::sin(i * 1.7));
            float x0 = static_cast<float>(w - p * (w + len) - (i % 3) * 80);
            fillRect(x0, y, x0 + len, y + 6, fade(al_map_rgb(150, 85, 35), 0.8f));
        }
    }
}
