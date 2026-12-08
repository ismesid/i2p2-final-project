#pragma once

#include "utils/Rect.h"

// 一個鏡頭擁有一半畫面，也可用相同方式繪製全圖除錯畫面。
class CrownCamera {
public:
    explicit CrownCamera(const Rect& view);

    void apply(const Vec2& target, const Rect& world, double zoom) const;

private:
    Rect view;
};
