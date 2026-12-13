#pragma once

#include "utils/Rect.h"

class DandoriCamera {
public:
    explicit DandoriCamera(const Rect& view);
    void apply(const Vec2& target, const Rect& world, double zoom) const;

private:
    Rect view;
};
