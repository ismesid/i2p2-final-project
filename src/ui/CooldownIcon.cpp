#include "ui/CooldownIcon.h"

#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <cmath>
#include <cstdio>

namespace {
constexpr float PI = 3.14159265f;
constexpr float PADDING = 4;   // 技能圖和外框的距離
}

CooldownIcon::CooldownIcon(float size) : iconSize(size) {}

float CooldownIcon::size() const { return iconSize; }

void CooldownIcon::draw(ALLEGRO_BITMAP* icon, float x, float y, double cooldownRatio, double remainingSeconds,
                        bool isActive, const std::string& keyLabel, ALLEGRO_FONT* font) const {
    const float s = iconSize;
    const float cx = x + s / 2;
    const float cy = y + s / 2;
    const bool cooling = cooldownRatio > 0;

    // 1. 底框與技能圖
    al_draw_filled_rounded_rectangle(x, y, x + s, y + s, 6, 6, al_premul_rgba(20, 16, 24, 210));
    if (icon) {
        UiDraw::fitImage(icon, cx, cy, s - PADDING * 2, s - PADDING * 2, al_map_rgb(255, 255, 255));
    }

    // 2. 冷卻中：暗色扇形（12 點鐘開始、順時針，角度 = 剩餘比例 × 360°）
    //    扇形半徑比方框大，用裁切範圍把它限制在方框內，四個角也會變暗
    if (cooling) {
        int oldX, oldY, oldW, oldH;
        al_get_clipping_rectangle(&oldX, &oldY, &oldW, &oldH);
        // 裁切範圍用「目標圖片的像素座標」，所以先把 HUD 座標轉換過去
        float left = x, top = y, right = x + s, bottom = y + s;
        const ALLEGRO_TRANSFORM* transform = al_get_current_transform();
        al_transform_coordinates(transform, &left, &top);
        al_transform_coordinates(transform, &right, &bottom);
        al_set_clipping_rectangle(static_cast<int>(left), static_cast<int>(top),
                                  static_cast<int>(right - left), static_cast<int>(bottom - top));
        const float sweep = static_cast<float>(cooldownRatio) * 2 * PI;
        al_draw_filled_pieslice(cx, cy, s, -PI / 2, sweep, al_premul_rgba(0, 0, 0, 170));
        al_set_clipping_rectangle(oldX, oldY, oldW, oldH);

        // 剩餘秒數（取整數往上，例如 5.2 → 6；減一點點避免 5.0000001 這種誤差變成 6）
        char text[8];
        std::snprintf(text, sizeof(text), "%d", static_cast<int>(std::ceil(remainingSeconds - 0.001)));
        UiDraw::outlinedText(font, al_map_rgb(255, 255, 255), al_map_rgb(10, 10, 10), cx,
                             cy - al_get_font_line_height(font) / 2.0f, ALLEGRO_ALIGN_CENTRE, text, 2);
    }

    // 3. 外框：使用中亮黃色粗框，否則一般的淡色框
    if (isActive) {
        al_draw_rounded_rectangle(x - 2, y - 2, x + s + 2, y + s + 2, 7, 7, al_map_rgb(255, 225, 80), 4);
    } else {
        al_draw_rounded_rectangle(x, y, x + s, y + s, 6, 6, al_map_rgb(200, 190, 175), 2);
    }

    // 4. 右下角的按鍵提示
    if (!keyLabel.empty()) {
        UiDraw::outlinedText(font, al_map_rgb(255, 230, 120), al_map_rgb(10, 10, 10), x + s - 3,
                             y + s - al_get_font_line_height(font) + 2, ALLEGRO_ALIGN_RIGHT, keyLabel, 2);
    }
}
