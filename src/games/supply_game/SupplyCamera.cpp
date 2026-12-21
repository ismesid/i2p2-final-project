#include "games/supply_game/SupplyCamera.h"

#include "utils/Vec2.h"

#include <allegro5/allegro.h>

#include <algorithm>

namespace {

double cameraCenter(double target, double start, double size, double halfVisible) {
    if (halfVisible * 2 >= size) return start + size / 2;
    return std::clamp(target, start + halfVisible, start + size - halfVisible);
}

}

SupplyCamera::SupplyCamera(const Rect& view) : view(view) {}

Rect SupplyCamera::worldView(const Vec2& target, const Rect& world, double zoom) const {
    const double halfWidth = view.w / (2 * zoom);
    const double halfHeight = view.h / (2 * zoom);
    // The enlarged art extends above its feet. Allow the view to pan past
    // the courtyard border without moving the captain or changing the zoom.
    constexpr double sidePadding = 64;
    constexpr double topPadding = 276;
    constexpr double bottomPadding = 140;
    const double x = cameraCenter(target.x, world.x - sidePadding, world.w + 2 * sidePadding, halfWidth);
    const double y = cameraCenter(target.y, world.y - topPadding, world.h + topPadding + bottomPadding, halfHeight);
    return {x - halfWidth, y - halfHeight, 2 * halfWidth, 2 * halfHeight};
}

void SupplyCamera::apply(const Vec2& target, const Rect& world, double zoom) const {
    const Rect visible = worldView(target, world, zoom);

    ALLEGRO_TRANSFORM transform;
    al_build_transform(&transform, view.x - visible.x * zoom, view.y - visible.y * zoom, zoom, zoom, 0);
    al_set_clipping_rectangle(view.x, view.y, view.w, view.h);
    al_use_transform(&transform);
}
