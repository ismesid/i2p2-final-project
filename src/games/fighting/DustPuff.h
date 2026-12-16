#pragma once

#include "entities/GameObject.h"

// 起跳／落地的灰塵（計畫 011 U2）：腳邊冒出一小團淡色像素雲，往外飄、變大、淡出，0.3 秒後自己 kill()
// 一次產生兩團（左右各一，direction = -1 / +1）
class DustPuff : public GameObject {
public:
    DustPuff(const Vec2& feet, int direction, bool big);

    void update(double dt) override;
    void draw() override;

private:
    int dir;
    double size;    // 起始大小（落地比起跳大）
    double timer = 0;
};
