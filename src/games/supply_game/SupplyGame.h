#pragma once

#include "core/MiniGame.h"
#include "games/supply_game/SupplyCamera.h"
#include "games/supply_game/SupplyCaptain.h"
#include "games/supply_game/SupplyCarryItem.h"
#include "games/supply_game/SupplyGameConfig.h"
#include "games/supply_game/SupplySpawner.h"
#include "utils/Random.h"
#include "utils/Rect.h"

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

struct ALLEGRO_FONT;

class SupplyGame : public MiniGame {
public:
    explicit SupplyGame(Game& game);

    void onEnter() override;
    void onExit() override;
    void applyDebugOption(const std::string& key, const std::string& value) override;

protected:
    ControlsSheet controlsSheet() const override;
    void updateGame(double dt) override;
    void drawGame() override;
    // Demo 模式（計畫 014，組員 A 追加）：按 0 切換；開啟後按 1／2 讓 P1／P2 直接獲勝
    bool supportsDemoMode() const override { return true; }

private:
    void drawOpening() const;
    int openingFrame = 0;
    int demoWinner = 0;   // Demo 模式按 1／2 指定的勝方（0 = 照分數判定）
    void drawWorld(int viewer);
    void drawAvailableCounts(ALLEGRO_FONT* font, int viewer, const Rect& view) const;
    void drawHud() const;
    void drawSelectedItemHint(const SupplyCarryItem& item, int team) const;
    Rect minimapBounds(int viewer) const;
    int drawMinimap(int viewer) const;
    void recordDebugFrame(const std::array<int, 2>& markers);
    void finishMatch();
    void drawCarryDebug(ALLEGRO_FONT* font) const;
    int conservationTotal(int team) const;
    void updateLocks();
    SupplyCarryItem* findNearestItem(int team);
    SupplyCarryItem* findItem(std::uint32_t itemId);
    void dispatch(int team);
    void recall(int team);
    bool fitsSeedReward(int team, int reward, int reserved = 0) const;
    using ItemIterator = std::vector<SupplyCarryItem>::iterator;
    const char* settleDelivery(const SupplyCarryItem& item, int team);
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
                         const SupplyCarryItem* item = nullptr, int team = 0, bool eligible = false,
                         bool completed = false, const char* reason = nullptr, bool repairedCache = false,
                         int actingTeam = 0) const;
    void logDelivery(const SupplyCarryItem& item, int team, double time, const char* event,
                     bool eligible, bool completed, const char* reason = nullptr, bool repairedCache = false,
                     const MatchSnapshot* before = nullptr);
    void logApproach(const SupplyCarryItem& item, double time);
    void collectStoredWorkers(double time);
    void handleCarryInput();
    void advanceWorld(double dt, bool readCarryInput);
    void advanceItems(double dt, bool atBoundary, bool atDeadline);
    void selectFeatured(SupplySpawner::Stock stock = SupplySpawner::Stock::All);
    bool isFeatured(const SupplyCarryItem& item) const;

    ALLEGRO_BITMAP* courtyardArt = nullptr;
    ALLEGRO_BITMAP* supplyIcons = nullptr;
    Rect world;
    std::array<SupplyCaptain, 2> captains;
    std::array<SupplyCamera, 2> cameras;
    std::vector<SupplyCarryItem> items;
    std::unordered_map<std::uint32_t, DeliveryLogState> lastDeliveryEvents;
    SupplySpawner spawner;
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
    std::array<bool, 5> loggedDebugFrames{};
    std::string debugFramePrefix;
};
