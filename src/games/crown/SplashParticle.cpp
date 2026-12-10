#include "games/crown/SplashParticle.h"

#include "games/crown/CrownConfig.h"

#include <allegro5/allegro.h>

#include <algorithm>

SplashParticle::SplashParticle(ALLEGRO_BITMAP* image, const Vec2& start, const Vec2& velocity, double life,
                               int ownerIndex)
    : image(image), velocity(velocity), life(life), owner(ownerIndex) {
    pos = start;
}

int SplashParticle::ownerIndex() const { return owner; }

void SplashParticle::update(double dt) {
    // 簡單的拋體運動：重力讓 y 速度變大（往下），再用速度更新位置
    velocity.y += CrownConfig::SPLASH_GRAVITY * dt;
    pos += velocity * dt;
    age += dt;
    if (age >= life) kill();
}

void SplashParticle::draw() {
    if (!image) return;
    const double left = std::max(0.0, 1.0 - age / life);   // 剩餘壽命比例 1 → 0
    // 越來越小：圖寬 15 px，從 1.2 倍（約 18 px）縮到 0.35 倍（約 5 px），同舊作粒子的起始／結束大小
    const float scale = static_cast<float>(0.35 + 0.85 * left);
    const float a = static_cast<float>(left);                   // 越來越透明
    const float w = static_cast<float>(al_get_bitmap_width(image));
    const float h = static_cast<float>(al_get_bitmap_height(image));
    // 以 pos 為中心縮放繪製（tint 用預乘 alpha）
    al_draw_tinted_scaled_bitmap(image, al_map_rgba_f(a, a, a, a), 0, 0, w, h,
                                 static_cast<float>(pos.x) - w * scale / 2, static_cast<float>(pos.y) - h * scale / 2,
                                 w * scale, h * scale, 0);
}
