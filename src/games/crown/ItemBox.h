#pragma once

#include "entities/GameObject.h"
#include "games/crown/ItemEffect.h"

#include <memory>

struct ALLEGRO_BITMAP;

// 地上的道具箱：外觀都一樣（同舊作，看不出是哪一種），裡面放一個 ItemEffect。
// 出現 0.5 秒後才能撿；pos 是箱子底部中心（和玩家腳底比距離）。
class ItemBox : public GameObject {
public:
    ItemBox(ALLEGRO_BITMAP* image, const Vec2& ground, std::unique_ptr<ItemEffect> effect);

    void update(double dt) override;   // 累計出現時間
    void draw() override;

    bool canPickUp() const;
    // 交出裡面的效果（撿起時用），箱子本身由 CrownGame 標記 kill() 後移除
    std::unique_ptr<ItemEffect> takeEffect();

private:
    ALLEGRO_BITMAP* image;
    std::unique_ptr<ItemEffect> effect;
    double age = 0;
};
