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

void DandoriWorker::setApproaching(std::uint32_t itemId, int stationIndex, const Vec2& stationTarget) {
    workerState = DandoriWorkerState::Approaching;
    targetItem = itemId;
    workerStationIndex = stationIndex;
    missionTarget = stationTarget;
}

void DandoriWorker::setAttached() {
    if (workerState == DandoriWorkerState::Approaching) workerState = DandoriWorkerState::Attached;
}

void DandoriWorker::setReturning(const Vec2& captainTarget) {
    workerState = DandoriWorkerState::Returning;
    targetItem = 0;
    workerStationIndex = -1;
    missionTarget = captainTarget;
}

void DandoriWorker::setReturningTarget(const Vec2& captainTarget) {
    if (workerState == DandoriWorkerState::Returning) missionTarget = captainTarget;
}

void DandoriWorker::setFollowing(const Vec2& target) {
    workerState = DandoriWorkerState::Following;
    targetItem = 0;
    workerStationIndex = -1;
    formationTarget = target;
    setPosition(target);
}

void DandoriWorker::update(double dt) {
    if (workerState == DandoriWorkerState::Following) {
        setPosition(formationTarget);
        return;
    }

    if (workerState == DandoriWorkerState::Approaching) {
        const Vec2 delta = missionTarget - pos;
        const double distance = delta.length();
        const double step = DandoriConfig::APPROACH_SPEED * dt;
        if (distance <= step || distance <= 4.0) {
            setPosition(missionTarget);
            setAttached();
        } else {
            setPosition(pos + Vec2(delta.x / distance * step, delta.y / distance * step));
        }
        return;
    }

    if (workerState == DandoriWorkerState::Returning) {
        const Vec2 delta = missionTarget - pos;
        const double distance = delta.length();
        const double step = DandoriConfig::RETURN_SPEED * dt;
        if (distance <= step || distance <= 10.0) {
            setFollowing(missionTarget);
        } else {
            setPosition(pos + Vec2(delta.x / distance * step, delta.y / distance * step));
        }
    }
}

void DandoriWorker::draw() {
    ALLEGRO_COLOR fill;
    if (workerState == DandoriWorkerState::Attached) fill = al_map_rgb(120, 255, 150);
    else if (workerState == DandoriWorkerState::Approaching) fill = al_map_rgb(255, 220, 120);
    else if (workerState == DandoriWorkerState::Returning) fill = al_map_rgb(190, 190, 190);
    else fill = owner == 1 ? al_map_rgb(150, 210, 255) : al_map_rgb(255, 170, 170);
    al_draw_filled_circle(static_cast<float>(pos.x), static_cast<float>(pos.y),
                          DandoriConfig::WORKER_RADIUS, fill);
    al_draw_circle(static_cast<float>(pos.x), static_cast<float>(pos.y),
                   DandoriConfig::WORKER_RADIUS, al_map_rgb(30, 30, 40), 2);
}

std::uint32_t DandoriWorker::id() const { return workerId; }
int DandoriWorker::ownerIndex() const { return owner; }
DandoriWorkerState DandoriWorker::state() const { return workerState; }
std::uint32_t DandoriWorker::targetItemId() const { return targetItem; }
int DandoriWorker::stationIndex() const { return workerStationIndex; }
