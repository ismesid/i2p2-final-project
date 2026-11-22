#pragma once

// 2D 向量：位置、方向、速度都用它表示
struct Vec2 {
    double x = 0;
    double y = 0;

    Vec2() = default;
    Vec2(double x, double y);

    Vec2 operator+(const Vec2& other) const;
    Vec2 operator-(const Vec2& other) const;
    Vec2 operator*(double scale) const;
    Vec2& operator+=(const Vec2& other);

    double length() const;
    // 回傳同方向、長度 1 的向量；長度為 0 時回傳 (0,0)
    Vec2 normalized() const;
};
