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

void DandoriWorker::update(double /*dt*/) {
    if (workerState == DandoriWorkerState::Following) {
        setPosition(formationTarget);
    }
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
