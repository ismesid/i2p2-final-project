#pragma once

#include "utils/Vec2.h"

// 軸對齊矩形（AABB）：(x, y) 是左上角
struct Rect {
    double x = 0;
    double y = 0;
    double w = 0;
    double h = 0;

    Rect() = default;
    Rect(double x, double y, double w, double h);

    double right() const;
    double bottom() const;
    Vec2 center() const;

    // 兩個矩形是否重疊（只碰到邊不算）
    bool overlaps(const Rect& other) const;
    // 點是否在矩形內
    bool contains(double px, double py) const;
    // 四邊各往外擴大 d（d 為負時縮小）
    Rect inflated(double d) const;
};
