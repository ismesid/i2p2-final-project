#include "games/fighting/HitSpark.h"

#include "core/ResourceManager.h"
#include "games/fighting/FightingAssets.h"

#include <string>

HitSpark::HitSpark(ResourceManager& res, const Vec2& where, bool big) : duration(0.18), scale(big ? 1.5 : 1.0) {
    pos = where;
    for (int i = 0; i < 3; ++i) frames.push_back(res.bitmap(FightingAssets::SPARK_HIT + std::to_string(i) + ".png"));
}

void HitSpark::update(double dt) {
    timer += dt;
    if (timer >= duration) kill();
}

void HitSpark::draw() {
    if (frames.empty()) return;
    // 依經過時間選格（和技能動畫一樣用時間比例）
    int index = static_cast<int>(timer / duration * frames.size());
    if (index >= static_cast<int>(frames.size())) index = static_cast<int>(frames.size()) - 1;
    ALLEGRO_BITMAP* bmp = frames[index];
    float w = al_get_bitmap_width(bmp) * scale;
    float h = al_get_bitmap_height(bmp) * scale;
    al_draw_scaled_bitmap(bmp, 0, 0, al_get_bitmap_width(bmp), al_get_bitmap_height(bmp), pos.x - w / 2,
                          pos.y - h / 2, w, h, 0);
}
