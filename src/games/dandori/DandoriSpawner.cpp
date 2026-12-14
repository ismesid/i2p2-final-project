#include "games/dandori/DandoriSpawner.h"

#include "games/dandori/DandoriConfig.h"

#include <algorithm>
#include <random>

namespace {
using Config = DandoriConfig;
constexpr double CLEARANCE = Config::SPAWN_CLEARANCE;
constexpr double ITEM_DRAW_WIDTH = 2 * Config::ITEM_HALF_SIZE + Config::ITEM_OUTLINE_WIDTH;
static_assert(CLEARANCE * CLEARANCE >= 2 * ITEM_DRAW_WIDTH * ITEM_DRAW_WIDTH,
              "Dandori spawn clearance must cover the full item outline");
constexpr double OFFSET = Config::SPAWN_OFFSET;
constexpr double WORLD_MARGIN = Config::SPAWN_WORLD_MARGIN;

const Vec2 offsets[] = {
    {0, 0}, {OFFSET, 0}, {-OFFSET, 0}, {0, OFFSET}, {0, -OFFSET},
    {OFFSET, OFFSET}, {-OFFSET, OFFSET}, {OFFSET, -OFFSET}, {-OFFSET, -OFFSET}
};

constexpr auto SPAWN_LAYOUT = [] {
    std::array<Config::SpawnPair, Config::SPAWN_COUNT> layout{};
    std::size_t index = 0;
    for (const auto& pair : Config::SPAWN_PAIRS) {
        layout[index++] = pair;
        layout[index++] = {pair.supply, Config::WORLD_W - pair.x, Config::WORLD_H - pair.y};
    }
    layout.back() = {Config::MATTRESS, Config::WORLD_W / 2, Config::WORLD_H / 2};
    return layout;
}();

constexpr bool validSpawnLayout() {
    for (const auto& point : Config::SPAWN_PAIRS) {
        if (point.x * Config::WORLD_H + point.y * Config::WORLD_W >=
            Config::WORLD_W * Config::WORLD_H) return false;
    }

    for (std::size_t i = 0; i < SPAWN_LAYOUT.size(); ++i) {
        const auto& point = SPAWN_LAYOUT[i];
        const auto& carry = point.supply.carry;
        if (carry.requiredWorkers <= 0 || carry.maxWorkersPerPlayer < carry.requiredWorkers ||
            carry.speedMultiplier <= 0) return false;
        if (point.x < Config::SPAWN_EDGE_MARGIN || point.x > Config::WORLD_W - Config::SPAWN_EDGE_MARGIN ||
            point.y < Config::SPAWN_EDGE_MARGIN || point.y > Config::WORLD_H - Config::SPAWN_EDGE_MARGIN) {
            return false;
        }
        const double baseDx[] = {point.x - Config::P1_BASE_X, point.x - Config::P2_BASE_X};
        const double baseDy[] = {point.y - Config::P1_BASE_Y, point.y - Config::P2_BASE_Y};
        for (int team = 0; team < 2; ++team) {
            if (baseDx[team] * baseDx[team] + baseDy[team] * baseDy[team] <
                Config::SPAWN_BASE_CLEARANCE * Config::SPAWN_BASE_CLEARANCE) return false;
        }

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

static_assert(validSpawnLayout(), "Dandori spawn layout violates placement or supply constraints");

bool canSpawn(const Vec2& pos, const std::vector<DandoriCarryItem>& items) {
    if (pos.x < WORLD_MARGIN || pos.x > Config::WORLD_W - WORLD_MARGIN ||
        pos.y < WORLD_MARGIN || pos.y > Config::WORLD_H - WORLD_MARGIN) return false;

    return std::none_of(items.begin(), items.end(), [&pos](const DandoriCarryItem& item) {
        const Vec2 offset = item.position() - pos;
        return offset.x * offset.x + offset.y * offset.y < CLEARANCE * CLEARANCE;
    });
}
}

DandoriSpawner::DandoriSpawner() {
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto& spawn = SPAWN_LAYOUT[i];
        points[i] = {spawn.supply, {spawn.x, spawn.y}};
    }
}

void DandoriSpawner::selectGiant(unsigned matchSeed, std::vector<DandoriCarryItem>& items) {
    // Use a separate generator, so choosing the layout never advances the featured sequence.
    std::mt19937 layoutRandom(matchSeed);
    const auto giantIndex = static_cast<int>(points.size() - 1);
    auto& supply = points.back().supply;
    supply = (layoutRandom() & 1u) != 0 ? Config::SUITCASE : Config::MATTRESS;
    for (auto& item : items) {
        if (item.spawnPointIndex == giantIndex) item.itemName = supply.name;
    }
}

void DandoriSpawner::replenish(std::vector<DandoriCarryItem>& items) {
    for (std::size_t index = 0; index < points.size(); ++index) {
        SpawnPoint& point = points[index];
        const auto active = std::find_if(items.begin(), items.end(), [this, index](const auto& item) {
            return item.spawnPointIndex == static_cast<int>(index) && owns(item);
        });
        point.activeItemId = active == items.end() ? 0 : active->id();
        if (point.activeItemId != 0) continue;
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

bool DandoriSpawner::owns(const DandoriCarryItem& item) const {
    return item.id() != 0 && item.id() < nextItemId && item.spawnPointIndex >= 0 &&
           static_cast<std::size_t>(item.spawnPointIndex) < points.size();
}

bool DandoriSpawner::cacheMatches(const DandoriCarryItem& item) const {
    return owns(item) && points[item.spawnPointIndex].activeItemId == item.id();
}

bool DandoriSpawner::release(const DandoriCarryItem& item) {
    if (!owns(item)) return false;

    // The live item's source is authoritative. A stale refresh cache must not block delivery.
    points[item.spawnPointIndex].activeItemId = 0;
    return true;
}
