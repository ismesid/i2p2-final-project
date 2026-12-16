#include "games/fighting/DustPuff.h"

#include <allegro5/allegro_primitives.h>

namespace {
const double LIFE = 0.3;
const double SPEED = 90;   // 往外飄的速度（px/s）
}  // namespace

DustPuff::DustPuff(const Vec2& feet, int direction, bool big) : dir(direction), size(big ? 7 : 5) {
    pos = Vec2(feet.x + direction * 10, feet.y - 4);
}

void DustPuff::update(double dt) {
    timer += dt;
    pos.x += dir * SPEED * (1 - timer / LIFE) * dt;   // 越飄越慢
    pos.y -= 20 * dt;                                 // 稍微往上飄
    if (timer >= LIFE) kill();
}

void DustPuff::draw() {
    double t = timer / LIFE;   // 0 → 1
    float a = static_cast<float>(0.75 * (1 - t));
    float s = static_cast<float>(size * (1 + t));   // 慢慢變大
    ALLEGRO_COLOR c = al_map_rgba_f(0.92f * a, 0.88f * a, 0.80f * a, a);   // 米白色（預乘 alpha）
    // 三個方塊疊成一團像素雲：中間大、兩側小
    float x = static_cast<float>(pos.x);
    float y = static_cast<float>(pos.y);
    al_draw_filled_rectangle(x - s, y - s, x + s, y + s, c);
    al_draw_filled_rectangle(x - s * 1.8f, y - s * 0.3f, x - s * 0.6f, y + s * 0.9f, c);
    al_draw_filled_rectangle(x + s * 0.4f, y - s * 1.5f, x + s * 1.4f, y - s * 0.5f, c);
}
