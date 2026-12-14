#pragma once

#include "core/MiniGame.h"
#include "games/dandori/DandoriCamera.h"
#include "games/dandori/DandoriCaptain.h"
#include "games/dandori/DandoriCarryItem.h"
#include "games/dandori/DandoriConfig.h"
#include "games/dandori/DandoriWorker.h"
#include "utils/Rect.h"

#include <array>
#include <cstdint>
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
    void rebuildWorkers(int count);
    void updateFormation();
    void updateLocks();
    void dispatch(int team);
    void recall(int team);
    void syncAttachedWorkers();
    DandoriCarryItem* findItem(std::uint32_t itemId);
    DandoriCarryItem* findNearestItem(int team);

    Rect world;
    std::array<DandoriCaptain, 2> captains;
    std::array<DandoriCamera, 2> cameras;
    std::vector<DandoriWorker> workers;
    std::vector<DandoriCarryItem> items;
    std::uint32_t lockedItemIds[3] = {0, 0, 0};
    int workersPerTeam = DandoriConfig::DEFAULT_WORKERS_PER_TEAM;
    std::uint32_t nextWorkerId = 1;
    std::uint32_t nextItemId = 1;
    double lastUpdateDt = 0;
};
