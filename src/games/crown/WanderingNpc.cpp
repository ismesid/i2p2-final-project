#include "games/crown/WanderingNpc.h"

#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "utils/Random.h"

#include <allegro5/allegro.h>

#include <cmath>

WanderingNpc::WanderingNpc(CrownGame& game, double speed, double feetW, double feetH)
    : game(game), speed(speed), feetW(feetW), feetH(feetH) {}

void WanderingNpc::update(double dt) {
    if (!isPresent()) return;
    think(dt);
    if (moveStep(dt)) onBlocked();
}

void WanderingNpc::onBlocked() { chooseFreeDirection(); }

Rect WanderingNpc::feetRect() const { return feetRectAt(pos); }

Rect WanderingNpc::feetRectAt(const Vec2& feet) const {
    return Rect(feet.x - feetW / 2, feet.y - feetH, feetW, feetH);
}

bool WanderingNpc::canStandAt(const Vec2& feet) const { return !game.isAreaBlocked(feetRectAt(feet)); }

bool WanderingNpc::moveStep(double dt) {
    const Vec2 target = pos + direction * (speed * dt);
    if (!canStandAt(target)) return true;
    pos = target;
    return false;
}

void WanderingNpc::setRandomDirection() {
    const double angle = game.random().real(0, 2 * ALLEGRO_PI);
    direction = Vec2(std::cos(angle), std::sin(angle));
}

bool WanderingNpc::chooseFreeDirection() {
    for (int i = 0; i < CrownConfig::NPC_TURN_TRIES; ++i) {
        const double angle = game.random().real(0, 2 * ALLEGRO_PI);
        const Vec2 candidate(std::cos(angle), std::sin(angle));
        if (canStandAt(pos + candidate * CrownConfig::NPC_CHECK_NEAR) &&
            canStandAt(pos + candidate * CrownConfig::NPC_CHECK_FAR)) {
            direction = candidate;
            return true;
        }
    }
    direction = direction * -1;   // 四面都不好走：先掉頭
    return false;
}
