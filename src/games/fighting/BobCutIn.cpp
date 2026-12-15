#include "games/fighting/BobCutIn.h"

#include "core/Game.h"
#include "games/fighting/FightingAssets.h"
#include "games/fighting/FightingConfig.h"

#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <cmath>

namespace {
// 插畫裡鉛筆的高度與筆尖位置（1280×720 插畫上量的）
const float PENCIL_Y = 394;
const float TIP_X = 1095;

// 四芒星：上下左右四個細長三角形
void drawFourStar(float x, float y, float r, ALLEGRO_COLOR c) {
    float k = r * 0.18f;
    al_draw_filled_triangle(x - k, y, x + k, y, x, y - r, c);
    al_draw_filled_triangle(x - k, y, x + k, y, x, y + r, c);
    al_draw_filled_triangle(x, y - k, x, y + k, x - r, y, c);
    al_draw_filled_triangle(x, y - k, x, y + k, x + r, y, c);
}
}  // namespace

BobCutIn::BobCutIn(ResourceManager& res, bool flip) : UltimateCutIn(res, FightingAssets::ULT_BOB, flip) {}

double BobCutIn::windupTime() const { return FightingConfig::ULT_WINDUP_BOB; }
double BobCutIn::sceneTime() const { return FightingConfig::ULT_SCENE_BOB; }

void BobCutIn::drawWindupFx(double t, const Vec2& feet, int facing) {
    const float x = static_cast<float>(feet.x);
    const float y = static_cast<float>(feet.y);
    const float by = y - 116;
    if (t < 0.15) {
        // 「HB ×」：這支不行
        drawBubble(x, by, 52, 24);
        drawSmallText("HB", x - 8, by - 10, 18, al_map_rgb(200, 40, 50));
        al_draw_line(x + 10, by - 6, x + 20, by + 6, al_map_rgb(200, 40, 50), 3);
        al_draw_line(x + 10, by + 6, x + 20, by - 6, al_map_rgb(200, 40, 50), 3);
    } else if (t < 0.27) {
        // 丟掉的短鉛筆：往身後轉著飛走
        double p = progress(t, 0.15, 0.27);
        float px = static_cast<float>(x - facing * (10 + 70 * p));
        float py = static_cast<float>(y - 60 - 45 * std::sin(p * ALLEGRO_PI));
        float ang = static_cast<float>(p * 4 * ALLEGRO_PI);
        float dx = std::cos(ang) * 8;
        float dy = std::sin(ang) * 8;
        al_draw_line(px - dx, py - dy, px + dx, py + dy, al_map_rgb(240, 200, 60), 4);
        al_draw_filled_circle(px + dx, py + dy, 2, al_map_rgb(60, 50, 40));
    } else {
        // 「2B ✓」＋長鉛筆的筆尖閃光
        drawBubble(x, by, 52, 24);
        drawSmallText("2B", x - 8, by - 10, 18, al_map_rgb(200, 150, 20));
        al_draw_line(x + 9, by, x + 13, by + 5, al_map_rgb(60, 160, 70), 3);
        al_draw_line(x + 13, by + 5, x + 21, by - 6, al_map_rgb(60, 160, 70), 3);
        if (t > 0.36) {
            float r = static_cast<float>(4 + 8 * std::sin(progress(t, 0.36, windupTime()) * ALLEGRO_PI));
            drawFourStar(x + facing * 44, y - 46, r, al_map_rgb(220, 240, 255));
        }
    }
}

void BobCutIn::drawContent(double t) {
    const float w = Game::SCREEN_W;
    // 1. 背景轉成深紫藍（時間靜止）＋遠方夕陽
    fillScreen(fade(al_map_rgb(28, 22, 62), static_cast<float>(0.95 * progress(t, 0, 0.1))));
    float sunA = static_cast<float>(progress(t, 0.1, 0.3));
    al_draw_filled_circle(sx(1190), PENCIL_Y, 80, fade(al_map_rgb(255, 150, 90), 0.25f * sunA));
    al_draw_filled_circle(sx(1190), PENCIL_Y, 46, fade(al_map_rgb(255, 180, 90), sunA));
    // 2. 一條淺藍細線從左邊劃進來（像鉛筆在紙上畫線）
    float lineX = static_cast<float>(easeOut(progress(t, 0.06, 0.22)) * w);
    fillRect(0, PENCIL_Y - 2, lineX, PENCIL_Y + 2, al_map_rgb(170, 210, 255));
    // 3. 側臉特寫慢慢浮現
    if (t > 0.15) {
        double dx = -40 * (1 - easeOut(progress(t, 0.15, 0.4)));
        drawArt(1.0, dx, 0, static_cast<float>(progress(t, 0.15, 0.35)));
    }
    // 4. 筆尖四芒星
    if (t > 0.42 && t < 0.58) {
        float r = static_cast<float>(10 + 40 * std::sin(progress(t, 0.42, 0.58) * ALLEGRO_PI));
        drawFourStar(sx(TIP_X), PENCIL_Y, r, al_map_rgb(240, 248, 255));
    }
    // 5. 「限用 2B」＋答案卡：A B C D，B 被塗滿
    if (t > 0.32) {
        float a = static_cast<float>(progress(t, 0.32, 0.38));
        drawTitle("限用 2B", 1240, 500, 80, al_map_rgb(225, 238, 255), al_map_rgb(20, 30, 70), a, ALLEGRO_ALIGN_RIGHT);
        const char* letters[] = {"A", "B", "C", "D"};
        for (int i = 0; i < 4; ++i) {
            float cx = 1240 - 16 - (3 - i) * 58;
            drawTitle(letters[i], cx, 598, 26, al_map_rgb(225, 238, 255), al_map_rgb(20, 30, 70), a,
                      ALLEGRO_ALIGN_CENTRE);
            ALLEGRO_COLOR c = fade(al_map_rgb(225, 238, 255), a);
            if (i == 1) al_draw_filled_ellipse(sx(cx), 648, 12, 16, c);
            else al_draw_ellipse(sx(cx), 648, 12, 16, c, 3);
        }
    }
}

void BobCutIn::drawScene(double t) {
    const float w = Game::SCREEN_W;
    const float h = Game::SCREEN_H;
    if (t < 0.63) {
        drawContent(t);
        // 白色筆跡沿著鉛筆的高度越來越粗
        if (t > 0.60) {
            float k = static_cast<float>(1 + 5 * progress(t, 0.60, 0.63));
            fillRect(0, PENCIL_Y - k, w, PENCIL_Y + k, al_map_rgb(245, 250, 255));
        }
        return;
    }

    // 上下兩半分開：整個畫面畫兩次，一次往上移、一次往下移，再用裁切區域只留下各自那一半
    //   上半塊：原本 0～splitY，往上移 off → 畫面上只保留 0～(splitY - off)
    //   下半塊：原本 splitY～h，往下移 off → 畫面上只保留 (splitY + off)～h
    // 中間 2×off 的縫隙沒有畫東西 → 露出底下（凍結中的）戰場
    const int off = static_cast<int>(420 * easeOut(progress(t, 0.63, sceneTime())));
    const int splitY = static_cast<int>(PENCIL_Y);
    ALLEGRO_TRANSFORM old, moved;
    al_copy_transform(&old, al_get_current_transform());
    for (int half = 0; half < 2; ++half) {
        if (half == 0) {
            if (splitY - off <= 0) continue;
            al_set_clipping_rectangle(0, 0, static_cast<int>(w), splitY - off);
        } else {
            if (splitY + off >= h) continue;
            al_set_clipping_rectangle(0, splitY + off, static_cast<int>(w), static_cast<int>(h) - splitY - off);
        }
        al_copy_transform(&moved, &old);
        al_translate_transform(&moved, 0, static_cast<float>(half == 0 ? -off : off));
        al_use_transform(&moved);
        drawContent(t);
        al_use_transform(&old);
    }
    al_reset_clipping_rectangle();
}
