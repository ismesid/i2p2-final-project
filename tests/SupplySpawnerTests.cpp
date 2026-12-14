#include "games/supply_game/SupplyGameConfig.h"
#include "games/supply_game/SupplySpawner.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {
using Config = SupplyGameConfig;
using Stock = SupplySpawner::Stock;
const Vec2 bases[] = {{220, 220}, {2660, 1940}};
const std::array<Vec2, 8> sites{{
    {260, 1030}, {1430, 210}, {920, 1050}, {340, 1450},
    {2320, 320}, {769, 568}, {1950, 150}, {1760, 620}
}};
const std::array<Vec2, 9> offsets{{
    {0, 0}, {60, 0}, {-60, 0}, {0, 60}, {0, -60},
    {60, 60}, {-60, 60}, {60, -60}, {-60, -60}
}};

bool smallScoring(const SupplyCarryItem& item) {
    return item.points() > 0 && item.requiredWorkers() == 1;
}

std::vector<SupplyCarryItem> newMatch(SupplySpawner& spawner, unsigned seed) {
    std::vector<SupplyCarryItem> items;
    spawner.selectLayout(seed, items);
    spawner.replenish(items);
    return items;
}

void remove(SupplySpawner& spawner, std::vector<SupplyCarryItem>& items, int spawnId) {
    auto it = std::find_if(items.begin(), items.end(), [spawnId](const auto& item) {
        return item.spawnId() == spawnId;
    });
    assert(it != items.end());
    assert(spawner.release(*it));
    items.erase(it);
}

void clear(SupplySpawner& spawner, std::vector<SupplyCarryItem>& items) {
    for (const auto& item : items) assert(spawner.release(item));
    items.clear();
}

double outlineDistance(const SupplyCarryItem& item, const Vec2& base) {
    const auto delta = item.position() - base;
    if (item.workerReward() > 0) {
        return delta.length() - (item.requiredWorkers() == 1 ? 13.5 : 19.5);
    }
    return std::hypot(std::max(std::abs(delta.x) - 19.5, 0.0),
                      std::max(std::abs(delta.y) - 19.5, 0.0));
}

void verifyLayouts() {
    const std::array<Vec2, 3> oldSmallSites{{{950, 190}, {260, 1030}, {1430, 210}}};
    const Vec2 retired = *std::min_element(oldSmallSites.begin(), oldSmallSites.end(),
                                          [](const Vec2& a, const Vec2& b) {
        return (a - bases[0]).length() < (b - bases[0]).length();
    });
    std::set<std::pair<std::string, std::string>> smallOrders;
    std::set<std::string> largeSides;
    for (unsigned seed = 0; seed < 256; ++seed) {
        SupplySpawner spawner;
        const auto items = newMatch(spawner, seed);
        assert(items.size() == 17);
        assert(spawner.scoringTypes().size() == 7);
        assert(spawner.scoringTypes(Stock::ExcludeSmallScoring).size() == 5);
        std::map<int, int> counts;
        std::set<std::string> smallTypes;
        for (std::size_t i = 0; i < items.size(); ++i) {
            const auto& item = items[i];
            const auto pos = item.position();
            assert(item.spawnId() == static_cast<int>(i + 1));
            ++counts[item.workerReward() > 0 ? -item.requiredWorkers() : item.requiredWorkers()];
            assert(std::min({pos.x, 2880 - pos.x, pos.y, 2160 - pos.y}) >= 140);
            assert(outlineDistance(item, bases[0]) >= 600 && outlineDistance(item, bases[1]) >= 600);
            assert((pos - retired).length() > 0);
            assert((pos - Vec2(2880 - retired.x, 2160 - retired.y)).length() > 0);
            if (i == 16) {
                assert(pos.x == 1440 && pos.y == 1080);
            } else {
                const auto nominal = sites[i / 2];
                const auto expected = i % 2 ? Vec2(2880 - nominal.x, 2160 - nominal.y) : nominal;
                assert((pos - expected).length() == 0);
                const auto& mirror = items[i ^ 1];
                assert(item.requiredWorkers() == mirror.requiredWorkers());
                assert(item.maxWorkersPerPlayer() == mirror.maxWorkersPerPlayer());
                assert(item.carrySpeedMultiplier() == mirror.carrySpeedMultiplier());
                assert(item.points() == mirror.points() && item.workerReward() == mirror.workerReward());
                if (item.requiredWorkers() == 10) {
                    assert(item.maxWorkersPerPlayer() == 25);
                    assert(item.carrySpeedMultiplier() == .85 && item.points() == 60);
                    assert((item.name() == "Textbook" && mirror.name() == "Backpack") ||
                           (item.name() == "Backpack" && mirror.name() == "Textbook"));
                } else {
                    assert(item.name() == mirror.name());
                }
            }
            if (smallScoring(item)) smallTypes.insert(item.name());
            for (std::size_t j = 0; j < i; ++j) {
                assert((pos - items[j].position()).length() >= (i == 16 ? 500 : 400));
            }
        }
        assert((counts == std::map<int, int>{{-5, 2}, {-1, 4}, {1, 4}, {5, 4}, {10, 2}, {20, 1}}));
        assert(smallTypes.size() == 2 && items[0].name() != items[2].name());
        smallOrders.emplace(items[0].name(), items[2].name());
        largeSides.insert(items[8].name());
        for (int side = 0; side < 2; ++side) {
            const double homeSeedDistance = (items[10 + side].position() - bases[side]).length();
            assert(homeSeedDistance >= 650 && homeSeedDistance <= 800);
        }
        SupplySpawner repeat;
        const auto sameSeed = newMatch(repeat, seed);
        for (std::size_t i = 0; i < items.size(); ++i) assert(sameSeed[i].name() == items[i].name());
    }
    assert(smallOrders.size() == 6 && largeSides.size() == 2);
}

void verifyRefreshPolicy() {
    SupplySpawner spawner;
    auto items = newMatch(spawner, 104);
    const auto originals = items;
    clear(spawner, items);
    spawner.replenish(items);
    assert(items.size() == 17);
    for (std::size_t i = 0; i < items.size(); ++i) {
        assert(items[i].name() == originals[i].name());
        assert(items[i].spawnId() == originals[i].spawnId() && items[i].id() != originals[i].id());
    }
    clear(spawner, items);
    spawner.replenish(items, Stock::ExcludeSmallScoring);
    assert(items.size() == 13);
    assert(std::none_of(items.begin(), items.end(), smallScoring));
    assert(std::count_if(items.begin(), items.end(), [](const auto& item) {
        return item.workerReward() > 0;
    }) == 6);

    SupplySpawner survivors;
    items = newMatch(survivors, 104);
    for (int spawnId = 17; spawnId >= 2; --spawnId) remove(survivors, items, spawnId);
    items.front().applyPosition({660, 220});
    items.front().assignOne(1);
    const auto original = items.front();
    survivors.replenish(items, Stock::ExcludeSmallScoring);
    assert(items.size() == 14 && items.front().id() == original.id() && survivors.cacheMatches(items.front()));
    assert(items.front().assignedWorkers(1) == 1 && (items.front().position() - original.position()).length() == 0);
    remove(survivors, items, original.spawnId());
    survivors.replenish(items, Stock::ExcludeSmallScoring);
    assert(items.size() == 13);
}

void verifyDelayedAndUnsafeOffsets() {
    for (int homeSeed : {11, 12}) {
        SupplySpawner spawner;
        auto items = newMatch(spawner, 104);
        const auto nominal = items[homeSeed - 1].position();
        remove(spawner, items, homeSeed);
        const double direction = homeSeed == 11 ? 1 : -1;
        const Vec2 inward = nominal + Vec2(-60 * direction, 0);
        const double radius = (inward - bases[homeSeed - 11]).length();
        assert(radius > 600 && radius - 13.5 < 600);
        items[0].applyPosition(nominal);
        items[1].applyPosition(nominal + Vec2(60 * direction, 0));
        spawner.replenish(items);
        const Vec2 expected = nominal + Vec2(0, 60 * direction);
        assert(items.size() == 17 && items.back().spawnId() == homeSeed);
        assert((items.back().position() - expected).length() == 0);
    }

    for (int homeSeed : {11, 12}) {
        SupplySpawner spawner;
        auto items = newMatch(spawner, 104);
        const auto seed = items[homeSeed - 1];
        const auto nominal = seed.position();
        remove(spawner, items, homeSeed);
        const auto originals = items;
        const double direction = homeSeed == 11 ? 1 : -1;
        for (std::size_t i = 0; i + 1 < offsets.size(); ++i) {
            items[i].applyPosition(nominal + offsets[i] * direction);
        }
        const auto unsafe = nominal + offsets.back() * direction;
        assert((unsafe - bases[homeSeed - 11]).length() < 600);
        for (const auto& item : items) assert((item.position() - unsafe).length() > 56);
        spawner.replenish(items);
        assert(items.size() == 16);
        items = originals;
        spawner.replenish(items, Stock::ExcludeSmallScoring);
        assert(items.size() == 17 && items.back().spawnId() == homeSeed && items.back().id() != seed.id());
        assert(outlineDistance(items.back(), bases[homeSeed - 11]) >= 600);
    }

    SupplySpawner spawner;
    auto items = newMatch(spawner, 104);
    const auto nominal = items.front().position();
    remove(spawner, items, 1);
    const auto originals = items;
    for (std::size_t i = 0; i < offsets.size(); ++i) items[i].applyPosition(nominal + offsets[i]);
    spawner.replenish(items);
    assert(items.size() == 16);
    items = originals;
    spawner.replenish(items, Stock::ExcludeSmallScoring);
    assert(items.size() == 16);
    assert(std::none_of(items.begin(), items.end(), [](const auto& item) {
        return item.spawnId() == 1;
    }));
}
}

int main() {
    verifyLayouts();
    verifyRefreshPolicy();
    verifyDelayedAndUnsafeOffsets();
    std::puts("SupplySpawner: 256 seeded layouts, both refresh policies and delayed offsets passed.");
}
