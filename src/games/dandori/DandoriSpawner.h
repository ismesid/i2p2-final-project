#pragma once

#include "games/dandori/DandoriCarryItem.h"
#include "games/dandori/DandoriConfig.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

class DandoriSpawner {
public:
    DandoriSpawner();
    void selectLayout(unsigned matchSeed, std::vector<DandoriCarryItem>& items);
    std::vector<std::string> scoringTypes() const;
    void replenish(std::vector<DandoriCarryItem>& items);
    bool owns(const DandoriCarryItem& item) const;
    bool cacheMatches(const DandoriCarryItem& item) const;
    bool release(const DandoriCarryItem& item);

private:
    struct SpawnPoint {
        DandoriConfig::Supply supply{};
        Vec2 position;
        std::uint32_t activeItemId = 0;
    };

    std::array<SpawnPoint, DandoriConfig::SPAWN_COUNT> points;
    std::uint32_t nextItemId = 1;
};
