#pragma once

#include "entities/GameObject.h"

#include <cstdint>

enum class DandoriWorkerState {
    Following,
    Approaching,
    Attached,
    Returning,
    AtBase
};

class DandoriWorker : public GameObject {
public:
    DandoriWorker(std::uint32_t id, int ownerIndex, const Vec2& spawn);

    void setFormationTarget(const Vec2& target);
    void setApproaching(std::uint32_t itemId, int stationIndex, const Vec2& stationTarget);
    void setAttached();
    void setReturning(const Vec2& captainTarget);
    void setReturningTarget(const Vec2& captainTarget);
    void setFollowing(const Vec2& formationTarget);
    void update(double dt) override;
    void draw() override;

    std::uint32_t id() const;
    int ownerIndex() const;
    DandoriWorkerState state() const;
    std::uint32_t targetItemId() const;
    int stationIndex() const;

private:
    std::uint32_t workerId;
    int owner;
    DandoriWorkerState workerState = DandoriWorkerState::Following;
    Vec2 formationTarget;
    Vec2 missionTarget;
    std::uint32_t targetItem = 0;
    int workerStationIndex = -1;
};
