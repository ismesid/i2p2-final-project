#include "games/crown/WoodWall.h"

#include "games/crown/CrownConfig.h"

#include <allegro5/allegro.h>

WoodWall::WoodWall(ALLEGRO_BITMAP* image, const Vec2& center, const CrownPlayer& owner)
    : image(image),
      collision(center.x - CrownConfig::WALL_W / 2, center.y - CrownConfig::WALL_H / 2, CrownConfig::WALL_W,
                CrownConfig::WALL_H),
      placedBy(owner) {
    pos = center;
}

void WoodWall::update(double /*dt*/) {}

void WoodWall::draw() {
    // 圖片 300×85，底部對齊碰撞框底部：上面 25 px 是木頭的「立面」，只看得到不擋路
    const float w = static_cast<float>(al_get_bitmap_width(image));
    const float h = static_cast<float>(al_get_bitmap_height(image));
    al_draw_scaled_bitmap(image, 0, 0, w, h, static_cast<float>(collision.x),
                          static_cast<float>(collision.bottom() - h), static_cast<float>(collision.w), h, 0);
}

double WoodWall::sortY() const { return collision.bottom(); }

const Rect& WoodWall::box() const { return collision; }
const CrownPlayer& WoodWall::owner() const { return placedBy; }

bool WoodWall::hasStunnedOpponent() const { return stunnedOpponent; }
void WoodWall::markStunnedOpponent() { stunnedOpponent = true; }
