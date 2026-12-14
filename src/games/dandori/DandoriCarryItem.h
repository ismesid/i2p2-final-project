#pragma once

#include "utils/Vec2.h"

#include <cstdint>
#include <string>

class DandoriCarryItem {
public:
    DandoriCarryItem(std::uint32_t id, const std::string& name, int requiredWorkers,
                     const Vec2& position);

    std::uint32_t id() const;
    const std::string& name() const;
    int requiredWorkers() const;
    Vec2 position() const;

    int assignedWorkers(int team) const;
    bool canAssign(int team) const;
    void assignOne(int team);
    void recall(int team);

    void draw() const;

private:
    std::uint32_t itemId;
    std::string itemName;
    int required;
    Vec2 pos;
    int assigned[2] = {0, 0};
};
