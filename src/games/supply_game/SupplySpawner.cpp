#include "games/supply_game/SupplySpawner.h"

#include "games/supply_game/SupplyGameConfig.h"

#include <algorithm>
#include <array>
#include <random>

namespace {
using Config = SupplyGameConfig;
constexpr double CLEARANCE = Config::SPAWN_CLEARANCE;
constexpr double ITEM_DRAW_WIDTH = 2 * Config::ITEM_HALF_SIZE + Config::ITEM_OUTLINE_WIDTH;
static_assert(CLEARANCE * CLEARANCE >= 2 * ITEM_DRAW_WIDTH * ITEM_DRAW_WIDTH,
              "Supply game spawn clearance must cover the full item outline");
constexpr double OFFSET = Config::SPAWN_OFFSET;
constexpr double WORLD_MARGIN = Config::SPAWN_WORLD_MARGIN;
// Half the separation distance encloses any item, including its outline.
constexpr double BASE_CLEARANCE = Config::SPAWN_BASE_CLEARANCE + CLEARANCE / 2;

constexpr bool clearsBases(double x, double y) {
    const double dx1 = x - Config::P1_BASE_X;
    const double dy1 = y - Config::P1_BASE_Y;
    const double dx2 = x - Config::P2_BASE_X;
    const double dy2 = y - Config::P2_BASE_Y;
    return dx1 * dx1 + dy1 * dy1 >= BASE_CLEARANCE * BASE_CLEARANCE &&
           dx2 * dx2 + dy2 * dy2 >= BASE_CLEARANCE * BASE_CLEARANCE;
}

const Vec2 offsets[] = {
    {0, 0}, {OFFSET, 0}, {-OFFSET, 0}, {0, OFFSET}, {0, -OFFSET},
    {OFFSET, OFFSET}, {-OFFSET, OFFSET}, {OFFSET, -OFFSET}, {-OFFSET, -OFFSET}
};

constexpr auto SPAWN_LAYOUT = [] {
    std::array<Config::SpawnPair, Config::SPAWN_COUNT> layout{};
    std::size_t index = 0;
    for (const auto& pair : Config::SPAWN_PAIRS) {
        layout[index++] = pair;
        layout[index++] = {pair.supply, Config::WORLD_W - pair.x, Config::WORLD_H - pair.y, pair.alternate};
    }
    layout.back() = {Config::MATTRESS, Config::WORLD_W / 2, Config::WORLD_H / 2, nullptr};
    return layout;
}();

constexpr bool validSpawnLayout() {
    const double seedX = Config::HOME_SMALL_SEED.x - Config::P1_BASE_X;
    const double seedY = Config::HOME_SMALL_SEED.y - Config::P1_BASE_Y;
    const double seedDistanceSquared = seedX * seedX + seedY * seedY;
    constexpr double seedMin = Config::SMALL_SEED_TARGET_MIN_DISTANCE;
    constexpr double seedMax = Config::SMALL_SEED_TARGET_MAX_DISTANCE;
    if (seedDistanceSquared < seedMin * seedMin || seedDistanceSquared > seedMax * seedMax) return false;

    int smallScoringPairs = 0;
    for (const auto& point : Config::SPAWN_PAIRS) {
        if (Config::isSmallScoring(point.supply)) ++smallScoringPairs;
        if (point.x * Config::WORLD_H + point.y * Config::WORLD_W >=
            Config::WORLD_W * Config::WORLD_H) return false;
    }

    if (smallScoringPairs != 2) return false;

    for (std::size_t i = 0; i < SPAWN_LAYOUT.size(); ++i) {
        const auto& point = SPAWN_LAYOUT[i];
        const auto& carry = point.supply.carry;
        if (carry.requiredWorkers <= 0 || carry.maxWorkersPerPlayer < carry.requiredWorkers ||
            carry.speedMultiplier <= 0) return false;
        if (point.x < Config::SPAWN_EDGE_MARGIN || point.x > Config::WORLD_W - Config::SPAWN_EDGE_MARGIN ||
            point.y < Config::SPAWN_EDGE_MARGIN || point.y > Config::WORLD_H - Config::SPAWN_EDGE_MARGIN) {
            return false;
        }
        if (!clearsBases(point.x, point.y)) return false;

        const double spacing = i == SPAWN_LAYOUT.size() - 1 ?
                               Config::GIANT_ITEM_MIN_SPACING : Config::SPAWN_MIN_SPACING;
        for (std::size_t j = 0; j < i; ++j) {
            const double dx = point.x - SPAWN_LAYOUT[j].x;
            const double dy = point.y - SPAWN_LAYOUT[j].y;
            if (dx * dx + dy * dy < spacing * spacing) return false;
        }
    }
    return true;
}

static_assert(validSpawnLayout(), "Supply game spawn layout violates placement or supply constraints");

bool includes(const Config::Supply& supply, SupplySpawner::Stock stock) {
    return stock == SupplySpawner::Stock::All || !Config::isSmallScoring(supply);
}

bool canSpawn(const Vec2& pos, const std::vector<SupplyCarryItem>& items) {
    if (pos.x < WORLD_MARGIN || pos.x > Config::WORLD_W - WORLD_MARGIN ||
        pos.y < WORLD_MARGIN || pos.y > Config::WORLD_H - WORLD_MARGIN ||
        !clearsBases(pos.x, pos.y)) return false;

    return std::none_of(items.begin(), items.end(), [&pos](const SupplyCarryItem& item) {
        const Vec2 offset = item.position() - pos;
        return offset.x * offset.x + offset.y * offset.y < CLEARANCE * CLEARANCE;
    });
}
}

SupplySpawner::SupplySpawner() {
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto& spawn = SPAWN_LAYOUT[i];
        points[i] = {spawn.supply, {spawn.x, spawn.y}};
    }
}

void SupplySpawner::selectLayout(unsigned matchSeed, std::vector<SupplyCarryItem>& items) {
    // Keep the giant's original draw and leave the featured generator untouched.
    std::mt19937 layoutRandom(matchSeed);
    points.back().supply = (layoutRandom() & 1u) != 0 ? Config::SUITCASE : Config::MATTRESS;
    for (std::size_t pairIndex = 0; pairIndex < Config::SPAWN_PAIRS.size(); ++pairIndex) {
        const auto& pair = Config::SPAWN_PAIRS[pairIndex];
        const bool swapped = pair.alternate && (layoutRandom() & 1u) != 0;
        const auto& first = swapped ? *pair.alternate : pair.supply;
        points[2 * pairIndex].supply = first;
        if (pair.alternate && pair.supply.carry.requiredWorkers == Config::LARGE.requiredWorkers) {
            points[2 * pairIndex + 1].supply = swapped ? pair.supply : *pair.alternate;
        } else {
            points[2 * pairIndex + 1].supply = first;
        }
    }

    // Sample without replacement after the existing giant and variant draws.
    std::array<Config::Supply, 3> smallTypes{Config::ERASER, Config::KEY, Config::HANGER};
    std::shuffle(smallTypes.begin(), smallTypes.end(), layoutRandom);
    std::size_t smallIndex = 0;
    for (std::size_t pairIndex = 0; pairIndex < Config::SPAWN_PAIRS.size(); ++pairIndex) {
        if (!Config::isSmallScoring(Config::SPAWN_PAIRS[pairIndex].supply)) continue;
        const auto& selected = smallTypes[smallIndex++];
        points[2 * pairIndex].supply = selected;
        points[2 * pairIndex + 1].supply = selected;
    }

    // The debug seed can change before the first update. Variants share the same stats.
    for (auto& item : items) {
        if (!owns(item)) continue;
        item.itemName = points[item.spawnPointIndex].supply.name;
    }
}

std::vector<std::string> SupplySpawner::scoringTypes(Stock stock) const {
    std::vector<std::string> names;
    for (const auto& point : points) {
        const auto& supply = point.supply;
        if (supply.points > 0 && includes(supply, stock) &&
            std::find(names.begin(), names.end(), supply.name) == names.end()) {
            names.emplace_back(supply.name);
        }
    }
    return names;
}

void SupplySpawner::replenish(std::vector<SupplyCarryItem>& items, Stock stock) {
    for (std::size_t index = 0; index < points.size(); ++index) {
        SpawnPoint& point = points[index];
        const auto active = std::find_if(items.begin(), items.end(), [this, index](const auto& item) {
            return item.spawnPointIndex == static_cast<int>(index) && owns(item);
        });
        point.activeItemId = active == items.end() ? 0 : active->id();
        if (point.activeItemId != 0 || !includes(point.supply, stock)) continue;
        for (const Vec2& offset : offsets) {
            const Vec2 pos = point.position + offset;
            if (!canSpawn(pos, items)) continue;

            items.emplace_back(nextItemId, point.supply, pos);
            items.back().spawnPointIndex = static_cast<int>(index);
            point.activeItemId = nextItemId++;
            break;
        }
    }
}

bool SupplySpawner::owns(const SupplyCarryItem& item) const {
    return item.id() != 0 && item.id() < nextItemId && item.spawnPointIndex >= 0 &&
           static_cast<std::size_t>(item.spawnPointIndex) < points.size();
}

bool SupplySpawner::cacheMatches(const SupplyCarryItem& item) const {
    return owns(item) && points[item.spawnPointIndex].activeItemId == item.id();
}

bool SupplySpawner::release(const SupplyCarryItem& item) {
    if (!owns(item)) return false;

    // The live item's source is authoritative. A stale refresh cache must not block delivery.
    points[item.spawnPointIndex].activeItemId = 0;
    return true;
}
