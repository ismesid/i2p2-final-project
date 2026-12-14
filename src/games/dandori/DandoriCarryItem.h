#pragma once

#include "utils/Vec2.h"

#include <cstdint>
#include <string>
#include <vector>

class DandoriCarryItem {
public:
    DandoriCarryItem(std::uint32_t id, const std::string& name, int requiredWorkers,
                     const Vec2& position);

    std::uint32_t id() const;
    const std::string& name() const;
    int requiredWorkers() const;
    Vec2 position() const;
    void setPosition(const Vec2& position);

    bool reserve(int team, int& stationIndex);
    void markAttached(int team, int stationIndex);
    void release(int team, int stationIndex);
    bool canReserve(int team) const;
    int reservedCount(int team) const;
    int attachedCount(int team) const;

    Vec2 stationPosition(int team, int stationIndex) const;
    void draw() const;

private:
    std::uint32_t itemId;
    std::string itemName;
    int required;
    Vec2 pos;
    std::vector<int> reservedStations[2];
    std::vector<int> attachedStations[2];
};
