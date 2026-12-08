#include "games/crown/ItemBox.h"

#include "games/crown/CrownConfig.h"

#include <allegro5/allegro.h>

#include <cmath>

ItemBox::ItemBox(ALLEGRO_BITMAP* image, const Vec2& ground, std::unique_ptr<ItemEffect> effect)
    : image(image), effect(std::move(effect)) {
    pos = ground;
}

void ItemBox::update(double dt) { age += dt; }

bool ItemBox::canPickUp() const { return age >= CrownConfig::ITEM_ARM_SECONDS; }

std::unique_ptr<ItemEffect> ItemBox::takeEffect() { return std::move(effect); }

void ItemBox::draw() {
    // 底部對齊 pos；還不能撿的 0.5 秒內畫半透明，並輕輕上下浮動讓玩家注意到
    const float scale = static_cast<float>(CrownConfig::ITEM_BOX_DRAW_SCALE);
    const float w = al_get_bitmap_width(image) * scale;
    const float h = al_get_bitmap_height(image) * scale;
    const float bob = static_cast<float>(std::sin(age * 4) * 3);
    const float a = canPickUp() ? 1.0f : 0.5f;
    al_draw_tinted_scaled_bitmap(image, al_map_rgba_f(a, a, a, a), 0, 0, al_get_bitmap_width(image),
                                 al_get_bitmap_height(image), static_cast<float>(pos.x) - w / 2,
                                 static_cast<float>(pos.y) - h + bob, w, h, 0);
}
