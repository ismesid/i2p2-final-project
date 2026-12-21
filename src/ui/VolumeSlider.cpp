#include "ui/VolumeSlider.h"

#include "core/AssetPaths.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

namespace {
const double REPEAT_DELAY = 0.35;   // 按住多久之後開始連續移動
const double REPEAT_EVERY = 0.06;   // 連續移動時每隔多久動一格
const float TRACK_H = 12;   // 填滿條的高度（= 像素圖軌道內部 6 像素 × ART_SCALE）
const float KNOB_R = 13;    // 退回程式畫法時把手的半徑；也用來放寬滑鼠可點的範圍
const float ART_SCALE = 2;  // 像素圖 1 像素 = 畫面 2 像素

// 像素風拉桿素材（計畫 013 M3）：三張都在才用，缺任何一張就用程式畫的圓角拉桿
bool hasSliderArt() {
    static const bool ok = al_filename_exists(AssetPaths::SLIDER_TRACK) &&
                           al_filename_exists(AssetPaths::SLIDER_FILL) &&
                           al_filename_exists(AssetPaths::SLIDER_KNOB);
    return ok;
}
}  // namespace

VolumeSlider::VolumeSlider(const std::string& label) : label(label) {}

void VolumeSlider::setRect(const Rect& r) { row = r; }
const Rect& VolumeSlider::rect() const { return row; }
bool VolumeSlider::isDragging() const { return dragging; }

Rect VolumeSlider::trackRect() const {
    // 左邊 40% 放標籤、右邊 90 px 放百分比，中間是軌道
    double left = row.x + row.w * 0.42;
    double right = row.right() - 100;
    return Rect(left, row.y + row.h / 2 - TRACK_H / 2, right - left, TRACK_H);
}

double VolumeSlider::snap(double value) { return std::clamp(std::round(value / STEP) * STEP, 0.0, 1.0); }

double VolumeSlider::valueAtMouse(int mouseX) const {
    Rect t = trackRect();
    return snap((mouseX - t.x) / t.w);
}

double VolumeSlider::update(const InputManager& input, double dt, bool selected, double value) {
    double result = value;

    // 1. 鍵盤：按下立刻動一格；按住 0.35 秒後每 0.06 秒再動一格。P1、P2 的左右鍵都可以
    if (selected) {
        int held = 0;
        if (input.isDown(1, Action::Left) || input.isDown(2, Action::Left)) held = -1;
        if (input.isDown(1, Action::Right) || input.isDown(2, Action::Right)) held = 1;

        if (input.menuLeft() || input.menuRight()) {
            result = snap(result + (input.menuLeft() ? -STEP : STEP));
            repeatTimer = REPEAT_DELAY;
        } else if (held != 0) {
            repeatTimer -= dt;
            if (repeatTimer <= 0) {
                result = snap(result + held * STEP);
                repeatTimer += REPEAT_EVERY;
            }
        }
    }

    // 2. 滑鼠：點軌道（範圍放寬一點，比較好點）就開始拖曳，拖曳中把手跟著滑鼠走
    Rect hit(trackRect().x - KNOB_R, row.y, trackRect().w + KNOB_R * 2, row.h);
    if (input.mouseClicked() && hit.contains(input.mouseX(), input.mouseY())) dragging = true;
    if (dragging) {
        if (input.mouseHeld() && input.mouseX() >= 0) {
            result = valueAtMouse(input.mouseX());
        } else {
            dragging = false;   // 放開左鍵（或滑鼠移出畫布）就停止拖曳
        }
    }
    return result;
}

void VolumeSlider::draw(ResourceManager& resources, double value, bool selected) const {
    ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_NUMBER, 24);
    ALLEGRO_COLOR white = al_map_rgb(255, 245, 225);
    ALLEGRO_COLOR gold = al_map_rgb(255, 210, 90);
    ALLEGRO_COLOR dark = al_map_rgb(30, 15, 10);
    ALLEGRO_COLOR textColor = selected ? gold : white;
    float textY = static_cast<float>(row.y + row.h / 2) - al_get_font_line_height(font) / 2.0f;

    UiDraw::outlinedText(font, textColor, dark, static_cast<float>(row.x) + 20, textY, ALLEGRO_ALIGN_LEFT, label);

    // 軌道（深色凹槽）→ 填滿條（金色）→ 把手（紅色圓鈕）
    Rect t = trackRect();
    float x0 = static_cast<float>(t.x);
    float y0 = static_cast<float>(t.y);
    float x1 = static_cast<float>(t.right());
    float y1 = static_cast<float>(t.bottom());
    float knobX = x0 + static_cast<float>(t.w * value);
    float cy = (y0 + y1) / 2;
    if (hasSliderArt()) {
        // 像素圖：slider_track 133x11，內部（放填滿條的地方）是 x3~130、y3~8，所以外框往外多 3 像素
        // 軌道和填滿條都用九宮格，左右圓角不會被拉長變形
        const float s = ART_SCALE;
        ALLEGRO_COLOR plain = al_map_rgb(255, 255, 255);
        UiDraw::nineSlice(resources.bitmap(AssetPaths::SLIDER_TRACK), x0 - 3 * s, y0 - 3 * s, (x1 - x0) + 5 * s,
                          11 * s, 4, s, plain);
        // slider_fill 128x7，最上面一列是透明的，所以往上多畫 1 像素
        if (value > 0) {
            UiDraw::nineSlice(resources.bitmap(AssetPaths::SLIDER_FILL), x0, y0 - s, knobX - x0, 7 * s, 2, s, plain);
        }
        // 把手：選到時原色，沒選到時稍微暗一點
        ALLEGRO_BITMAP* knob = resources.bitmap(AssetPaths::SLIDER_KNOB);
        float kw = al_get_bitmap_width(knob) * s;
        float kh = al_get_bitmap_height(knob) * s;
        ALLEGRO_COLOR knobTint = selected ? plain : al_map_rgb(200, 190, 190);
        al_draw_tinted_scaled_bitmap(knob, knobTint, 0, 0, al_get_bitmap_width(knob), al_get_bitmap_height(knob),
                                     knobX - kw / 2, cy - kh / 2, kw, kh, 0);
    } else {
        al_draw_filled_rounded_rectangle(x0 - 3, y0 - 3, x1 + 3, y1 + 3, 6, 6, dark);
        al_draw_filled_rounded_rectangle(x0, y0, x1, y1, 4, 4, al_map_rgb(70, 48, 40));
        if (value > 0) al_draw_filled_rounded_rectangle(x0, y0, knobX, y1, 4, 4, gold);
        al_draw_filled_circle(knobX, cy, KNOB_R + 2, dark);
        al_draw_filled_circle(knobX, cy, KNOB_R, selected ? al_map_rgb(235, 80, 60) : al_map_rgb(190, 60, 50));
        al_draw_filled_circle(knobX - 4, cy - 4, 3, al_map_rgba(255, 255, 255, 200));
    }

    std::string percent = std::to_string(static_cast<int>(std::round(value * 100))) + "%";
    UiDraw::outlinedText(font, textColor, dark, static_cast<float>(row.right()) - 20, textY, ALLEGRO_ALIGN_RIGHT,
                         percent);
}
