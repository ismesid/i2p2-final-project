#include "games/fighting/SwingArc.h"

#include "core/ResourceManager.h"
#include "entities/CharacterInfo.h"
#include "games/fighting/FightingAssets.h"
#include "games/fighting/PlatformCharacter.h"

#include <string>

SwingArc::SwingArc(ResourceManager& res, const PlatformCharacter& owner, bool heavy)
    : owner(owner), facing(owner.facingSign()), life(heavy ? 0.22 : 0.14) {
    Rect box = owner.attackHitbox();
    Vec2 feet = owner.position();
    offset = Rect(box.x - feet.x, box.y - feet.y, box.w, box.h);

    // 檔名：fx_<角色>_light_0.png / fx_<角色>_heavy_1.png …
    std::string base = std::string(FightingAssets::FX_PREFIX) + CharacterInfo::get(owner.characterId()).key() +
                       (heavy ? "_heavy_" : "_light_");
    for (int i = 0; i < 2; ++i) frames[i] = res.bitmap(base + std::to_string(i) + ".png");
}

void SwingArc::update(double dt) {
    timer += dt;
    if (timer >= life) kill();
}

void SwingArc::draw() {
    double t = timer / life;   // 0 → 1
    ALLEGRO_BITMAP* bmp = frames[t < 0.5 ? 0 : 1];
    if (!bmp) return;   // 防呆：ResourceManager 缺圖時其實會給洋紅色替代圖，不會是 nullptr

    // 判定框跟著出招者移動；圖片縮放到剛好等於判定框（預設最近鄰縮放，像素不會糊）
    Vec2 feet = owner.position();
    Rect box(feet.x + offset.x, feet.y + offset.y, offset.w, offset.h);
    float a = (t < 0.5) ? 1.0f : static_cast<float>(1 - (t - 0.5) / 0.5 * 0.7);   // 第 1 格慢慢淡出
    al_draw_tinted_scaled_bitmap(bmp, al_map_rgba_f(a, a, a, a), 0, 0, al_get_bitmap_width(bmp),
                                 al_get_bitmap_height(bmp), box.x, box.y, box.w, box.h,
                                 facing < 0 ? ALLEGRO_FLIP_HORIZONTAL : 0);   // 圖朝右畫，朝左時翻轉
}
