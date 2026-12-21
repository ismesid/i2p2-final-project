#include "games/crown/DogFootprint.h"

#include <allegro5/allegro.h>

DogFootprint::DogFootprint(const Vec2& position, double angle) : position(position), angle(angle) {}

void DogFootprint::update(double dt) { remaining -= dt; }

bool DogFootprint::isDone() const { return remaining <= 0; }

void DogFootprint::draw(ALLEGRO_BITMAP* image) const {
    if (!image || isDone()) return;
    const float a = static_cast<float>(remaining / LIFE) * 0.8f;   // 越舊越淡
    const float w = static_cast<float>(al_get_bitmap_width(image));
    const float h = static_cast<float>(al_get_bitmap_height(image));
    // 原圖腳趾朝左（-x），所以多轉半圈，讓腳趾朝向移動方向
    al_draw_tinted_rotated_bitmap(image, al_map_rgba_f(a, a, a, a), w / 2, h / 2, static_cast<float>(position.x),
                                  static_cast<float>(position.y), static_cast<float>(angle + ALLEGRO_PI), 0);
}
