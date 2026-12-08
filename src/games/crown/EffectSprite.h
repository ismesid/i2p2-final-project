#pragma once

#include "entities/GameObject.h"

#include <allegro5/allegro.h>

// 一次性的地面光效（瞬移光、衝刺起點）：一圈光從小擴大並淡出，時間到自己 kill()。
// pos 是光圈中心的腳底位置（世界座標）；ownerIndex 是誰造成的（1、2），Bob 隱形時對手那側不畫。
// 舊作的 teleport.png 其實是「傳送板」圖案，不適合當光效，所以這裡用圖形函式畫光圈。
class EffectSprite : public GameObject {
public:
    EffectSprite(const Vec2& ground, ALLEGRO_COLOR color, int ownerIndex);

    void update(double dt) override;
    void draw() override;
    int ownerIndex() const;

private:
    ALLEGRO_COLOR color;
    double age = 0;
    int owner;
};
