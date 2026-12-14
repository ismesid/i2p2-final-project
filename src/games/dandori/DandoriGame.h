#pragma once

#include "core/MiniGame.h"
#include "games/dandori/DandoriCamera.h"
#include "games/dandori/DandoriCaptain.h"
#include "games/dandori/DandoriCarryItem.h"
#include "games/dandori/DandoriConfig.h"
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
    int conservationTotal(int team) const;
    void updateLocks();
    DandoriCarryItem* findNearestItem(int team);
    DandoriCarryItem* findItem(std::uint32_t itemId);
    void dispatch(int team);
    void recall(int team);

    Rect world;
    std::array<DandoriCaptain, 2> captains;
    std::array<DandoriCamera, 2> cameras;
    std::vector<DandoriCarryItem> items;
    std::uint32_t lockedItemIds[3] = {0, 0, 0};
    std::uint32_t nextItemId = 1;
    double lastUpdateDt = 0;
    int lastRecallTeam = 0;
};
