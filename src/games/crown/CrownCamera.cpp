#include "games/crown/CrownCamera.h"

#include <allegro5/allegro.h>

#include <algorithm>

namespace {

double cameraCenter(double target, double start, double size, double halfVisible) {
    if (halfVisible * 2 >= size) return start + size / 2;
    return std::clamp(target, start + halfVisible, start + size - halfVisible);
}

}  // namespace

CrownCamera::CrownCamera(const Rect& view) : view(view) {}

void CrownCamera::apply(const Vec2& target, const Rect& world, double zoom) const {
    // 用視窗尺寸反推能看到的世界範圍，再限制鏡頭中心。
    const double x = cameraCenter(target.x, world.x, world.w, view.w / (2 * zoom));
    const double y = cameraCenter(target.y, world.y, world.h, view.h / (2 * zoom));
    const Vec2 center = view.center();
    ALLEGRO_TRANSFORM transform;
    al_build_transform(&transform, center.x - x * zoom, center.y - y * zoom, zoom, zoom, 0);
    al_set_clipping_rectangle(view.x, view.y, view.w, view.h);
    al_use_transform(&transform);
}
