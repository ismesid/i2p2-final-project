#pragma once

#include "core/SaveManager.h"
#include "core/Scene.h"
#include "ui/NameInput.h"

#include <vector>

class NameEntryScene : public Scene {
public:
    explicit NameEntryScene(Game& game);
    void update(double dt) override;
    void draw() override;

private:
    struct Pending {
        LeaderboardEntry entry;
        int player;
        int rank;
    };

    void commitRecords();
    std::vector<Pending> entries;
    bool ask[2]{};
    std::string names[2];
    int player = 0;
    GameId firstTab = GameId::Crown;
    NameInput nameInput;
};
