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
    void update(double dt) override;
    void draw() override;

    std::uint32_t id() const;
    int ownerIndex() const;
    DandoriWorkerState state() const;

private:
    std::uint32_t workerId;
    int owner;
    DandoriWorkerState workerState = DandoriWorkerState::Following;
    Vec2 formationTarget;
};
