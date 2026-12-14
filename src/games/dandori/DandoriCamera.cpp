#include "games/dandori/DandoriCamera.h"

#include "utils/Vec2.h"

#include <allegro5/allegro.h>

#include <algorithm>

namespace {

double cameraCenter(double target, double start, double size, double halfVisible) {
    if (halfVisible * 2 >= size) return start + size / 2;
    return std::clamp(target, start + halfVisible, start + size - halfVisible);
}

}

DandoriCamera::DandoriCamera(const Rect& view) : view(view) {}

Rect DandoriCamera::worldView(const Vec2& target, const Rect& world, double zoom) const {
    const double halfWidth = view.w / (2 * zoom);
    const double halfHeight = view.h / (2 * zoom);
    const double x = cameraCenter(target.x, world.x, world.w, halfWidth);
    const double y = cameraCenter(target.y, world.y, world.h, halfHeight);
    return {x - halfWidth, y - halfHeight, 2 * halfWidth, 2 * halfHeight};
}

void DandoriCamera::apply(const Vec2& target, const Rect& world, double zoom) const {
    const Rect visible = worldView(target, world, zoom);

    ALLEGRO_TRANSFORM transform;
    al_build_transform(&transform, view.x - visible.x * zoom, view.y - visible.y * zoom, zoom, zoom, 0);
    al_set_clipping_rectangle(view.x, view.y, view.w, view.h);
    al_use_transform(&transform);
}
