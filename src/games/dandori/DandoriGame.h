#pragma once

#include "core/MiniGame.h"
#include "games/dandori/DandoriCamera.h"
#include "games/dandori/DandoriCaptain.h"
#include "games/dandori/DandoriCarryItem.h"
#include "games/dandori/DandoriConfig.h"
#include "games/dandori/DandoriSpawner.h"
#include "utils/Random.h"
#include "utils/Rect.h"

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class DandoriGame : public MiniGame {
public:
    explicit DandoriGame(Game& game);

    void onEnter() override;
    void applyDebugOption(const std::string& key, const std::string& value) override;

protected:
    void updateGame(double dt) override;
    void drawGame() override;

private:
    void drawWorld(int viewer);
    void drawAvailableCounts(ALLEGRO_FONT* font, int viewer) const;
    void drawHud() const;
    Rect minimapBounds(int viewer) const;
    void drawMinimap(int viewer) const;
    void finishMatch();
    void drawCarryDebug(ALLEGRO_FONT* font) const;
    int conservationTotal(int team) const;
    void updateLocks();
    DandoriCarryItem* findNearestItem(int team);
    DandoriCarryItem* findItem(std::uint32_t itemId);
    void dispatch(int team);
    void recall(int team);
    bool fitsSeedReward(int team, int reward, int reserved = 0) const;
    using ItemIterator = std::vector<DandoriCarryItem>::iterator;
    const char* settleDelivery(const DandoriCarryItem& item, int team);
    bool deliverAndErase(ItemIterator& item, int team, double time);
    struct TeamSnapshot {
        int score;
        int available;
        int stored;
        int seedReward;
        int delivered;
        int total;
    };
    using MatchSnapshot = std::array<TeamSnapshot, 2>;
    struct DeliveryLogState {
        std::string lastEvent;
        bool eligible = false;
    };

    MatchSnapshot snapshot() const;
    void writeDebugEvent(const char* event, double time, const MatchSnapshot& before,
                         const DandoriCarryItem* item = nullptr, int team = 0, bool eligible = false,
                         bool completed = false, const char* reason = nullptr, bool repairedCache = false,
                         int actingTeam = 0) const;
    void logDelivery(const DandoriCarryItem& item, int team, double time, const char* event,
                     bool eligible, bool completed, const char* reason = nullptr, bool repairedCache = false,
                     const MatchSnapshot* before = nullptr);
    void logApproach(const DandoriCarryItem& item, double time);
    void collectStoredWorkers(double time);
    void handleCarryInput();
    void advanceWorld(double dt, bool readCarryInput);
    void advanceItems(double dt, bool atBoundary, bool atDeadline);
    void selectFeatured();
    bool isFeatured(const DandoriCarryItem& item) const;

    Rect world;
    std::array<DandoriCaptain, 2> captains;
    std::array<DandoriCamera, 2> cameras;
    std::vector<DandoriCarryItem> items;
    std::unordered_map<std::uint32_t, DeliveryLogState> lastDeliveryEvents;
    DandoriSpawner spawner;
    unsigned matchSeed = 0;
    Random featuredRandom;
    std::string featuredName;
    std::vector<std::string> featuredHistory;
    double elapsed = 0;
    std::array<int, 2> scores{};
    std::array<int, 2> deliveredItems{};
    std::array<int, 2> seedWorkersEarned{};
    std::uint32_t lockedItemIds[3] = {0, 0, 0};
    double lastUpdateDt = 0;
    int lastRecallTeam = 0;
};
