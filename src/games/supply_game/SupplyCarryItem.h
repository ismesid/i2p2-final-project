#pragma once

#include "games/supply_game/SupplyGameConfig.h"
#include "utils/Vec2.h"

#include <cstdint>
#include <string>

class SupplyCarryItem {
public:
    SupplyCarryItem(std::uint32_t id, const SupplyGameConfig::Supply& supply, const Vec2& position);

    std::uint32_t id() const;
    int spawnId() const;
    const std::string& name() const;
    int requiredWorkers() const;
    int maxWorkersPerPlayer() const;
    double carrySpeedMultiplier() const;
    int points() const;
    int workerReward() const;
    Vec2 position() const;

    int assignedWorkers(int team) const;
    bool canAssign(int team) const;
    void assignOne(int team);
    void recall(int team);

    int carryingTeam() const;
    double carryingSpeed() const;
    struct CarryStep {
        Vec2 position;
        int arrivingTeam = 0;
        double arrivalTime = 0;
    };

    CarryStep planCarry(double dt, const Vec2& p1Base, const Vec2& p2Base,
                        double baseRadius, double timeTolerance) const;
    void applyPosition(const Vec2& position, bool trackMovement = true);

    bool movedLastUpdate() const;
    double artDiameter() const;
    void draw() const;

private:
    friend class SupplySpawner;
    int spawnPointIndex = -1;
    std::uint32_t itemId;
    std::string itemName;
    SupplyGameConfig::CarryRules rules;
    int pointValue;
    int rewardWorkers;
    Vec2 pos;
    int assigned[2] = {0, 0};
    bool moved = false;
};
