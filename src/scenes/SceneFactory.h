#pragma once

#include "core/GameSession.h"
#include "core/Scene.h"

#include <memory>
#include <string>

class Game;

// 建立場景的集中處：截圖模式用名稱建立、大廳／重玩／故事模式建立小遊戲
class SceneFactory {
public:
    // 名稱：title menu about settings leaderboard mode lobby charselect crown result；不認得回傳 nullptr
    static std::unique_ptr<Scene> createByName(const std::string& name, Game& game);

    // 建立小遊戲；還沒做好的回傳「製作中」佔位畫面
    static std::unique_ptr<Scene> createMiniGame(GameId id, Game& game);

    // 小遊戲是否已經可以玩（大廳只讀這個函式決定按鈕能不能按）
    static bool isAvailable(GameId id);
    static std::string gameName(GameId id);

    // 設定與排行榜（計畫 013 由組員 A 完成），backToLobby = 返回時回大廳，否則回主選單
    static std::unique_ptr<Scene> createSettings(Game& game);
    static std::unique_ptr<Scene> createLeaderboard(Game& game, bool backToLobby);
};
