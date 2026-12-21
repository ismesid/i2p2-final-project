#pragma once

#include "core/GameSession.h"
#include "core/Scene.h"
#include "ui/Button.h"
#include "utils/Rect.h"

// 本地排行榜（proposal §6，計畫 013）：三個分頁，左右鍵切換，每頁列出前 5 名
// 資料由 SaveManager 讀寫；這個畫面只負責顯示
class LeaderboardScene : public Scene {
public:
    // backToLobby = true：返回時回大廳（從大廳進來），否則回主選單
    LeaderboardScene(Game& game, bool backToLobby);

    void setTab(GameId id);
    void update(double dt) override;
    void draw() override;
    void applyDebugOption(const std::string& key, const std::string& value) override;

private:
    static constexpr int TAB_COUNT = 3;
    static GameId tabGame(int tab);
    Rect tabRect(int tab) const;
    void goBack();

    bool backToLobby;
    int tab = 0;
    Button backButton;
    bool leaving = false;
};
