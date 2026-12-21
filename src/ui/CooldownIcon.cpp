#include "ui/CooldownIcon.h"

#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
constexpr float PADDING = 4;             // 技能圖和外框的距離
constexpr float SECONDS_SCALE = 1.6f;    // 剩餘秒數放大倍率：秒數要比按鍵提示大很多，一眼分得出來
constexpr float KEY_BADGE_PADDING = 2;   // 按鍵提示小方塊的內距
constexpr int SLOT_CORNER = 6;           // frame_slot.png 角的大小（原圖像素）
constexpr float SLOT_SCALE = 2;
constexpr float FLASH_BOUNCE = 0.15f;    // 冷卻剛好時彈一下：最多放大 15%
ALLEGRO_BITMAP* slotFrame = nullptr;
}

void CooldownIcon::setSlotFrame(ALLEGRO_BITMAP* frame) { slotFrame = frame; }

CooldownIcon::CooldownIcon(float size) : iconSize(size) {}

float CooldownIcon::size() const { return iconSize; }

void CooldownIcon::draw(ALLEGRO_BITMAP* icon, float x, float y, double cooldownRatio, double remainingSeconds,
                        bool isActive, const std::string& keyLabel, ALLEGRO_FONT* font, bool dimmed,
                        double flashProgress) const {
    const float s = iconSize;
    const float cx = x + s / 2;
    const float cy = y + s / 2;
    const bool cooling = cooldownRatio > 0;
    const bool flashing = flashProgress > 0 && flashProgress < 1;

    // 0. 冷卻剛好：以圖示中心放大一下再縮回（sin 曲線），整個圖示一起彈
    const ALLEGRO_TRANSFORM before = *al_get_current_transform();
    if (flashing) {
        const float bounce = 1 + FLASH_BOUNCE * static_cast<float>(std::sin(flashProgress * ALLEGRO_PI));
        ALLEGRO_TRANSFORM pop;
        al_identity_transform(&pop);
        al_translate_transform(&pop, -cx, -cy);
        al_scale_transform(&pop, bounce, bounce);
        al_translate_transform(&pop, cx, cy);
        al_compose_transform(&pop, &before);
        al_use_transform(&pop);
    }

    // 1. 底框與技能圖（能量不足時圖示變暗）
    al_draw_filled_rectangle(x + 2, y + 2, x + s - 2, y + s - 2, al_premul_rgba(20, 16, 24, 210));
    if (icon) {
        ALLEGRO_COLOR tint = dimmed ? al_map_rgb(95, 95, 105) : al_map_rgb(255, 255, 255);
        UiDraw::fitImage(icon, cx, cy, s - PADDING * 2, s - PADDING * 2, tint);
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
        const float sweep = static_cast<float>(cooldownRatio) * 2 * ALLEGRO_PI;
        al_draw_filled_pieslice(cx, cy, s, -ALLEGRO_PI / 2, sweep, al_premul_rgba(0, 0, 0, 170));
        al_set_clipping_rectangle(oldX, oldY, oldW, oldH);

        // 剩餘秒數（取整數往上，例如 5.2 → 6；減一點點避免 5.0000001 這種誤差變成 6）
        // 用縮放矩陣把同一個字型放大 1.6 倍畫在正中央，白字；按鍵提示則是角落的小字（見第 4 步）
        char text[8];
        // 至少顯示 1：剩不到 0.001 秒時 ceil 會算出 0，畫面會閃一下「0」
        std::snprintf(text, sizeof(text), "%d", std::max(1, static_cast<int>(std::ceil(remainingSeconds - 0.001))));
        const ALLEGRO_TRANSFORM old = *al_get_current_transform();
        ALLEGRO_TRANSFORM big;
        al_identity_transform(&big);
        al_scale_transform(&big, SECONDS_SCALE, SECONDS_SCALE);
        al_translate_transform(&big, cx, cy);
        al_compose_transform(&big, &old);
        al_use_transform(&big);
        UiDraw::outlinedText(font, al_map_rgb(255, 255, 255), al_map_rgb(10, 10, 10), 0,
                             -al_get_font_line_height(font) / 2.0f, ALLEGRO_ALIGN_CENTRE, text, 2);
        al_use_transform(&old);
    }

    // 3. 外框：像素風底框（沒有素材時退回淡色圓角框）；使用中再加一圈亮黃色粗框
    if (slotFrame) {
        UiDraw::nineSlice(slotFrame, x - 2, y - 2, s + 4, s + 4, SLOT_CORNER, SLOT_SCALE, al_map_rgb(255, 255, 255));
    } else if (!isActive) {
        al_draw_rounded_rectangle(x, y, x + s, y + s, 6, 6, al_map_rgb(200, 190, 175), 2);
    }
    if (isActive) {
        al_draw_rounded_rectangle(x - 3, y - 3, x + s + 3, y + s + 3, 7, 7, al_map_rgb(255, 225, 80), 4);
    }
    // 冷卻剛好：蓋一層漸漸變淡的白色
    if (flashing) {
        const float a = static_cast<float>(1 - flashProgress) * 0.7f;
        al_draw_filled_rectangle(x, y, x + s, y + s, al_map_rgba_f(a, a, a, a));
    }

    // 4. 右下角的按鍵提示：深色小方塊 + 黃字，貼在圖示外框的角上，和中央的白色大秒數明顯不同
    if (!keyLabel.empty()) {
        const float lineH = static_cast<float>(al_get_font_line_height(font));
        const float textW = static_cast<float>(al_get_text_width(font, keyLabel.c_str()));
        const float badgeW = std::max(textW, lineH * 0.6f) + KEY_BADGE_PADDING * 2;
        const float badgeH = lineH + KEY_BADGE_PADDING;
        const float right = x + s + 4;
        const float bottom = y + s + 4;
        al_draw_filled_rounded_rectangle(right - badgeW, bottom - badgeH, right, bottom, 3, 3,
                                         al_map_rgb(25, 22, 35));
        al_draw_rounded_rectangle(right - badgeW, bottom - badgeH, right, bottom, 3, 3, al_map_rgb(255, 210, 80), 1);
        al_draw_text(font, al_map_rgb(255, 220, 110), right - badgeW / 2, bottom - badgeH + 1, ALLEGRO_ALIGN_CENTRE,
                     keyLabel.c_str());
    }
    if (flashing) al_use_transform(&before);
}
