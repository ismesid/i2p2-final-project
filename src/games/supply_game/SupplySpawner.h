#pragma once

#include "games/supply_game/SupplyCarryItem.h"
#include "games/supply_game/SupplyGameConfig.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

class SupplySpawner {
public:
    enum class Stock { All, ExcludeSmallScoring };

    SupplySpawner();
    std::size_t spawnPointCount() const { return points.size(); }
    void selectLayout(unsigned matchSeed, std::vector<SupplyCarryItem>& items);
    std::vector<std::string> scoringTypes(Stock stock = Stock::All) const;
    void replenish(std::vector<SupplyCarryItem>& items, Stock stock = Stock::All);
    bool owns(const SupplyCarryItem& item) const;
    bool cacheMatches(const SupplyCarryItem& item) const;
    bool release(const SupplyCarryItem& item);

private:
    struct SpawnPoint {
        SupplyGameConfig::Supply supply{};
        Vec2 position;
        std::uint32_t activeItemId = 0;
    };

    std::array<SpawnPoint, SupplyGameConfig::SPAWN_COUNT> points;
    std::uint32_t nextItemId = 1;
};
