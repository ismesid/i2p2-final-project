#include "games/dandori/DandoriWorker.h"

#include "games/dandori/DandoriConfig.h"
#include "utils/Vec2.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

DandoriWorker::DandoriWorker(std::uint32_t id, int ownerIndex, const Vec2& spawn)
    : workerId(id), owner(ownerIndex), formationTarget(spawn) {
    setPosition(spawn);
}

void DandoriWorker::setFormationTarget(const Vec2& target) {
    formationTarget = target;
}

void DandoriWorker::update(double dt) {
    const Vec2 delta = formationTarget - pos;
    const double distance = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    if (distance <= DandoriConfig::WORKER_ARRIVE_DISTANCE) return;

    const double step = DandoriConfig::WORKER_FOLLOW_SPEED * dt;
    if (step >= distance) {
        setPosition(formationTarget);
        return;
    }

    Vec2 next = pos;
    next.x += delta.x / distance * step;
    next.y += delta.y / distance * step;
    next.x = std::clamp(next.x, DandoriConfig::WORKER_RADIUS,
                        DandoriConfig::WORLD_W - DandoriConfig::WORKER_RADIUS);
    next.y = std::clamp(next.y, DandoriConfig::WORKER_RADIUS,
                        DandoriConfig::WORLD_H - DandoriConfig::WORKER_RADIUS);
    setPosition(next);
}

void DandoriWorker::draw() {
    ALLEGRO_COLOR fill = owner == 1 ? al_map_rgb(150, 210, 255)
                                    : al_map_rgb(255, 170, 170);
    al_draw_filled_circle(static_cast<float>(pos.x), static_cast<float>(pos.y),
                          DandoriConfig::WORKER_RADIUS, fill);
    al_draw_circle(static_cast<float>(pos.x), static_cast<float>(pos.y),
                   DandoriConfig::WORKER_RADIUS, al_map_rgb(30, 30, 40), 2);
}

std::uint32_t DandoriWorker::id() const { return workerId; }
int DandoriWorker::ownerIndex() const { return owner; }
DandoriWorkerState DandoriWorker::state() const { return workerState; }
