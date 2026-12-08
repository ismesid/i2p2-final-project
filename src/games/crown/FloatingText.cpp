#include "games/crown/FloatingText.h"

#include "games/crown/CrownConfig.h"
#include "ui/UiDraw.h"

#include <algorithm>

FloatingText::FloatingText(ALLEGRO_FONT* font, const std::string& text, const Vec2& start, ALLEGRO_COLOR color,
                           int ownerIndex)
    : font(font), text(text), color(color), owner(ownerIndex) {
    pos = start;
}

int FloatingText::ownerIndex() const { return owner; }

void FloatingText::update(double dt) {
    age += dt;
    if (age >= CrownConfig::FLOAT_TEXT_SECONDS) kill();
}

void FloatingText::draw() {
    const double t = std::min(age / CrownConfig::FLOAT_TEXT_SECONDS, 1.0);   // 0 → 1
    const float y = static_cast<float>(pos.y - CrownConfig::FLOAT_TEXT_RISE * t);
    // 前半段完全不透明，後半段淡出
    const float a = static_cast<float>(t < 0.5 ? 1.0 : (1.0 - t) * 2);
    float r, g, b;
    al_unmap_rgb_f(color, &r, &g, &b);
    UiDraw::outlinedText(font, al_map_rgba_f(r * a, g * a, b * a, a), al_map_rgba_f(0, 0, 0, a),
                         static_cast<float>(pos.x), y, ALLEGRO_ALIGN_CENTRE, text, 2);
}
