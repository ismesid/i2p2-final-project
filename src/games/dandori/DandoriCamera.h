#pragma once

#include "utils/Rect.h"

class DandoriCamera {
public:
    explicit DandoriCamera(const Rect& view);
    Rect worldView(const Vec2& target, const Rect& world, double zoom) const;
    void apply(const Vec2& target, const Rect& world, double zoom) const;

private:
    Rect view;
};
