#include "games/crown/EffectSprite.h"

#include "games/crown/CrownConfig.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>

EffectSprite::EffectSprite(const Vec2& ground, ALLEGRO_COLOR color, int ownerIndex, bool secret)
    : color(color), owner(ownerIndex), secret(secret) {
    pos = ground;
}

int EffectSprite::ownerIndex() const { return owner; }
bool EffectSprite::isSecret() const { return secret; }

void EffectSprite::update(double dt) {
    age += dt;
    if (age >= CrownConfig::EFFECT_FLASH_SECONDS) kill();
}

void EffectSprite::draw() {
    const double t = std::min(age / CrownConfig::EFFECT_FLASH_SECONDS, 1.0);   // 0 → 1
    const float a = static_cast<float>(1.0 - t);                                // 越來越淡
    const float radius = static_cast<float>(CrownConfig::EFFECT_FLASH_RADIUS * (0.4 + 0.6 * t));
    const float x = static_cast<float>(pos.x);
    const float y = static_cast<float>(pos.y) - 40;   // 光圈中心在角色身體高度
    float r, g, b;
    al_unmap_rgb_f(color, &r, &g, &b);

    // 中間一團白光 + 外圈彩色光環 + 地上的橢圓光暈（預乘 alpha：顏色都要乘上 a）
    al_draw_filled_circle(x, y, radius * 0.6f, al_map_rgba_f(a * 0.8f, a * 0.8f, a * 0.8f, a * 0.8f));
    al_draw_circle(x, y, radius, al_map_rgba_f(r * a, g * a, b * a, a), 6);
    al_draw_filled_ellipse(x, static_cast<float>(pos.y), radius, radius * 0.35f,
                           al_map_rgba_f(r * a * 0.5f, g * a * 0.5f, b * a * 0.5f, a * 0.5f));
}
