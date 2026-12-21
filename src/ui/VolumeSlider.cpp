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
const float TRACK_H = 14;
const float KNOB_R = 13;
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
    al_draw_filled_rounded_rectangle(x0 - 3, y0 - 3, x1 + 3, y1 + 3, 6, 6, dark);
    al_draw_filled_rounded_rectangle(x0, y0, x1, y1, 4, 4, al_map_rgb(70, 48, 40));
    if (value > 0) al_draw_filled_rounded_rectangle(x0, y0, knobX, y1, 4, 4, gold);
    al_draw_filled_circle(knobX, cy, KNOB_R + 2, dark);
    al_draw_filled_circle(knobX, cy, KNOB_R, selected ? al_map_rgb(235, 80, 60) : al_map_rgb(190, 60, 50));
    al_draw_filled_circle(knobX - 4, cy - 4, 3, al_map_rgba(255, 255, 255, 200));

    std::string percent = std::to_string(static_cast<int>(std::round(value * 100))) + "%";
    UiDraw::outlinedText(font, textColor, dark, static_cast<float>(row.right()) - 20, textY, ALLEGRO_ALIGN_RIGHT,
                         percent);
}
