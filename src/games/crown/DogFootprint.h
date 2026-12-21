#pragma once

#include "utils/Vec2.h"

struct ALLEGRO_BITMAP;

// 狗走過留下的一個腳印（計畫 013）：記住位置、方向和剩餘時間，時間到就淡出消失
class DogFootprint {
public:
    static constexpr double LIFE = 1.5;   // 1.5 秒內淡出

    DogFootprint(const Vec2& position, double angle);

    void update(double dt);
    void draw(ALLEGRO_BITMAP* image) const;
    bool isDone() const;

private:
    Vec2 position;
    double angle;          // 狗的移動方向（弧度），腳趾朝前
    double remaining = LIFE;
};
