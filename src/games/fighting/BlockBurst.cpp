#include "games/fighting/BlockBurst.h"

#include <allegro5/allegro_primitives.h>

#include <cmath>

namespace {
const double DURATION = 0.22;

// 每個角色的碎片設定
struct BurstStyle {
    int count;
    float w, h;              // 碎片大小（px）
    double speed;            // 飛出速度
    double gravity;
    ALLEGRO_COLOR primary;      // 碎片主色
    ALLEGRO_COLOR alt;       // 碎片第二色（每隔一片用一次）
};
}  // namespace

BlockBurst::BlockBurst(CharacterId defender, const Vec2& where, int facing) {
    pos = where;
    BurstStyle style{};
    switch (defender) {
    case CharacterId::Student:   // 紙片：大、輕、往上飄
        shape = BurstShape::Star;
        centerColor = al_map_rgb(255, 255, 255);
        style = {5, 4, 6, 220, 350, al_map_rgb(245, 236, 215), al_map_rgb(225, 210, 185)};
        break;
    case CharacterId::Roachy:    // 甲殼碎光：小方塊、彈得快
        shape = BurstShape::Cross;
        centerColor = al_map_rgb(255, 190, 80);
        style = {6, 3, 3, 300, 700, al_map_rgb(205, 145, 55), al_map_rgb(150, 95, 40)};
        break;
    case CharacterId::Bob:       // 木屑（淺褐）與石墨（深藍）
        shape = BurstShape::FourPointStar;
        centerColor = al_map_rgb(200, 230, 255);
        style = {6, 3, 2, 260, 700, al_map_rgb(215, 175, 115), al_map_rgb(45, 55, 95)};
        break;
    case CharacterId::Mystery:   // 「!」碎成黃色小方塊
    default:
        shape = BurstShape::Exclaim;
        centerColor = al_map_rgb(250, 215, 60);
        style = {7, 4, 4, 240, 650, al_map_rgb(250, 215, 60), al_map_rgb(200, 160, 30)};
        break;
    }
    gravity = style.gravity;

    // 碎片均勻散成扇形：往防守方面前（攻擊者那一側）、偏上飛；不用亂數，每次都一樣好看
    for (int i = 0; i < style.count; ++i) {
        double spread = (style.count == 1) ? 0.5 : static_cast<double>(i) / (style.count - 1);
        double angle = (-100 + spread * 110) * ALLEGRO_PI / 180.0;   // -100°（幾乎正上）～ +10°（略往下）
        double speed = style.speed * (0.7 + 0.3 * std::sin(i * 2.3));  // 速度有快有慢
        Vec2 v(std::cos(angle) * speed, std::sin(angle) * speed);
        v.x = std::abs(v.x) * facing * (i % 3 == 0 ? -0.4 : 1.0);      // 少數碎片往後噴
        debris.push_back({Vec2(0, 0), v, style.w, style.h, (i % 2 == 0) ? style.primary : style.alt});
    }
}

void BlockBurst::update(double dt) {
    timer += dt;
    for (Debris& d : debris) {
        d.velocity.y += gravity * dt;
        d.offset.x += d.velocity.x * dt;
        d.offset.y += d.velocity.y * dt;
    }
    if (timer >= DURATION) kill();
}

void BlockBurst::draw() {
    float t = static_cast<float>(timer / DURATION);
    drawCenter(t);

    // 碎片：最後 40% 的時間慢慢變透明
    float alpha = (t < 0.6f) ? 1.0f : (1.0f - t) / 0.4f;
    for (const Debris& d : debris) {
        ALLEGRO_COLOR c = al_map_rgba_f(d.color.r * alpha, d.color.g * alpha, d.color.b * alpha, alpha);
        float x = static_cast<float>(pos.x + d.offset.x);
        float y = static_cast<float>(pos.y + d.offset.y);
        al_draw_filled_rectangle(x - d.w / 2, y - d.h / 2, x + d.w / 2, y + d.h / 2, c);
    }
}

void BlockBurst::drawCenter(float t) const {
    // 中心圖形只在前 45% 的時間出現：先放大、再淡掉
    if (t > 0.45f) return;
    float k = t / 0.45f;
    float a = 1.0f - k;
    float r = 6 + 10 * k;   // 半徑從 6 長到 16
    ALLEGRO_COLOR c = al_map_rgba_f(centerColor.r * a, centerColor.g * a, centerColor.b * a, a);
    float x = static_cast<float>(pos.x);
    float y = static_cast<float>(pos.y);

    switch (shape) {
    case BurstShape::Star:   // 撞擊星：八條放射線
        for (int i = 0; i < 8; ++i) {
            float ang = i * ALLEGRO_PI / 4;
            float len = (i % 2 == 0) ? r : r * 0.6f;
            al_draw_line(x, y, x + std::cos(ang) * len, y + std::sin(ang) * len, c, 2);
        }
        break;
    case BurstShape::Cross:  // 交叉前腳亮起的 X
        al_draw_line(x - r * 0.7f, y - r * 0.7f, x + r * 0.7f, y + r * 0.7f, c, 3);
        al_draw_line(x - r * 0.7f, y + r * 0.7f, x + r * 0.7f, y - r * 0.7f, c, 3);
        break;
    case BurstShape::FourPointStar:   // 四芒星：上下左右四個尖角
        al_draw_filled_triangle(x - 2, y, x + 2, y, x, y - r, c);
        al_draw_filled_triangle(x - 2, y, x + 2, y, x, y + r, c);
        al_draw_filled_triangle(x, y - 2, x, y + 2, x - r, y, c);
        al_draw_filled_triangle(x, y - 2, x, y + 2, x + r, y, c);
        break;
    case BurstShape::Exclaim:   // 黃色「!」：一條直線＋一個點（像素方塊）
        al_draw_filled_rectangle(x - 3, y - 14, x + 3, y + 2, c);
        al_draw_filled_rectangle(x - 3, y + 6, x + 3, y + 11, c);
        break;
    }
}
