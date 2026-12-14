#pragma once

#include "core/MiniGame.h"
#include "games/dandori/DandoriCamera.h"
#include "games/dandori/DandoriCaptain.h"
#include "games/dandori/DandoriConfig.h"
#include "utils/Rect.h"

#include <array>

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

    Rect world;
    std::array<DandoriCaptain, 2> captains;
    std::array<DandoriCamera, 2> cameras;
    double lastUpdateDt = 0;
};
