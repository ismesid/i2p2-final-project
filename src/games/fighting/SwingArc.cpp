#include "games/fighting/SwingArc.h"

#include "games/fighting/PlatformCharacter.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

namespace {
const double PI = 3.14159265358979;
const int SEGMENTS = 14;   // 月牙切成幾段來畫

// 預乘 alpha 的半透明顏色
ALLEGRO_COLOR withAlpha(ALLEGRO_COLOR c, float a) { return al_map_rgba_f(c.r * a, c.g * a, c.b * a, a); }
}  // namespace

SwingArc::SwingArc(const PlatformCharacter& owner, bool heavy, ALLEGRO_COLOR color)
    : owner(owner), facing(owner.facingSign()), heavy(heavy), color(color), life(heavy ? 0.22 : 0.14) {
    Rect box = owner.attackHitbox();
    Vec2 feet = owner.position();
    offset = Rect(box.x - feet.x, box.y - feet.y, box.w, box.h);
}

void SwingArc::update(double dt) {
    timer += dt;
    if (timer >= life) kill();
}

void SwingArc::draw() {
    // 判定框跟著出招者移動
    Vec2 feet = owner.position();
    Rect box(feet.x + offset.x, feet.y + offset.y, offset.w, offset.h);

    // 月牙的圓心在「身體前緣、判定框垂直中心」，往前的半徑＝判定框寬度，上下半徑＝判定框半高
    // → 月牙最外圈剛好碰到判定框的前緣、上緣、下緣
    double cx = (facing > 0) ? box.x : box.right();
    double cy = box.y + box.h / 2;
    double rx = box.w;
    double ry = box.h / 2 + 6;

    double t = timer / life;                                   // 0 → 1
    double sweep = std::min(1.0, t / 0.4);                     // 前 40% 時間由上往下揮出去
    float alpha = static_cast<float>(t < 0.4 ? 0.85 : 0.85 * (1 - (t - 0.4) / 0.6));   // 之後淡出
    float thick = heavy ? 0.45f : 0.32f;                       // 月牙厚度（佔半徑的比例）

    // 角度從 -90°（正上方）揮到 +90°（正下方）；每一段畫兩個三角形（外圈→內圈）
    for (int i = 0; i < SEGMENTS; ++i) {
        double k0 = static_cast<double>(i) / SEGMENTS;
        double k1 = static_cast<double>(i + 1) / SEGMENTS;
        if (k1 > sweep) break;
        double a0 = -PI / 2 + PI * k0;
        double a1 = -PI / 2 + PI * k1;
        // 兩端細、中間粗
        double w0 = thick * std::sin(PI * k0);
        double w1 = thick * std::sin(PI * k1);
        float ox0 = static_cast<float>(cx + facing * rx * std::cos(a0));
        float oy0 = static_cast<float>(cy + ry * std::sin(a0));
        float ox1 = static_cast<float>(cx + facing * rx * std::cos(a1));
        float oy1 = static_cast<float>(cy + ry * std::sin(a1));
        float ix0 = static_cast<float>(cx + facing * rx * (1 - w0) * std::cos(a0));
        float iy0 = static_cast<float>(cy + ry * (1 - w0) * std::sin(a0));
        float ix1 = static_cast<float>(cx + facing * rx * (1 - w1) * std::cos(a1));
        float iy1 = static_cast<float>(cy + ry * (1 - w1) * std::sin(a1));
        ALLEGRO_COLOR body = withAlpha(color, alpha * 0.55f);
        al_draw_filled_triangle(ox0, oy0, ox1, oy1, ix0, iy0, body);
        al_draw_filled_triangle(ox1, oy1, ix1, iy1, ix0, iy0, body);
        // 最外圈畫一條亮邊（重攻擊用金色）＝攻擊範圍的邊界
        ALLEGRO_COLOR edge = heavy ? al_map_rgb(255, 220, 110) : al_map_rgb(255, 255, 255);
        al_draw_line(ox0, oy0, ox1, oy1, withAlpha(edge, alpha), heavy ? 4.0f : 3.0f);
    }
}
