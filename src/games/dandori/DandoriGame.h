#pragma once

#include "core/MiniGame.h"
#include "games/dandori/DandoriCamera.h"
#include "games/dandori/DandoriCaptain.h"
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

    Rect world;
    std::array<DandoriCaptain, 2> captains;
    std::array<DandoriCamera, 2> cameras;
    std::vector<DandoriWorker> workers;
    int workersPerTeam = DandoriConfig::DEFAULT_WORKERS_PER_TEAM;
    std::uint32_t nextWorkerId = 1;
    double lastUpdateDt = 0;
};
