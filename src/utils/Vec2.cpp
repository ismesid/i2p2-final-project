#include "utils/Vec2.h"

#include <cmath>

Vec2::Vec2(double x, double y) : x(x), y(y) {}

Vec2 Vec2::operator+(const Vec2& other) const { return Vec2(x + other.x, y + other.y); }
Vec2 Vec2::operator-(const Vec2& other) const { return Vec2(x - other.x, y - other.y); }
Vec2 Vec2::operator*(double scale) const { return Vec2(x * scale, y * scale); }

Vec2& Vec2::operator+=(const Vec2& other) {
    x += other.x;
    y += other.y;
    return *this;
}

double Vec2::length() const { return std::sqrt(x * x + y * y); }

Vec2 Vec2::normalized() const {
    double len = length();
    if (len == 0) return Vec2(0, 0);
    return Vec2(x / len, y / len);
}
