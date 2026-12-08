#pragma once

#include "core/MiniGame.h"
#include "games/crown/CrownCamera.h"
#include "games/crown/CrownMap.h"
#include "games/crown/CrownPlayer.h"
#include "games/crown/TopDownWorld.h"

#include <array>

struct ALLEGRO_BITMAP;

class CrownGame : public MiniGame, public TopDownWorld {
public:
    explicit CrownGame(Game& game);

    void onEnter() override;
    bool isBlocked(const Rect& feet, const TopDownCharacter& who) const override;
    void applyDebugOption(const std::string& key, const std::string& value) override;

protected:
    void updateGame(double dt) override;
    void drawGame() override;

private:
    void endWithWinner(int player);
    void drawWorld(const std::array<CrownPlayer*, 2>& drawOrder);
    void drawViewLabels();

    CrownMap map;
    std::array<CrownPlayer, 2> players;
    std::array<CrownCamera, 2> cameras;
    CrownCamera overviewCamera;
    bool showOverview = false;
    double zoom;
    double elapsed = 0;
    ALLEGRO_BITMAP* shellImage = nullptr;
};
