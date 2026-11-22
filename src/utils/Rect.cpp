#include "utils/Rect.h"

Rect::Rect(double x, double y, double w, double h) : x(x), y(y), w(w), h(h) {}

double Rect::right() const { return x + w; }
double Rect::bottom() const { return y + h; }
Vec2 Rect::center() const { return Vec2(x + w / 2, y + h / 2); }

bool Rect::overlaps(const Rect& other) const {
    return x < other.right() && other.x < right() && y < other.bottom() && other.y < bottom();
}

bool Rect::contains(double px, double py) const {
    return px >= x && px < right() && py >= y && py < bottom();
}

Rect Rect::inflated(double d) const { return Rect(x - d, y - d, w + 2 * d, h + 2 * d); }
