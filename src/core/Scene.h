#pragma once

#include <string>

class Game;

// 所有畫面（主選單、選角、小遊戲…）的抽象父類別
// SceneManager 只認得 Scene 指標，呼叫 update/draw 時會執行到子類別的版本（多型）
class Scene {
public:
    explicit Scene(Game& game);
    virtual ~Scene() = default;

    virtual void onEnter() {}            // 切換進來時（播 BGM 等）；不要在這裡重設遊戲狀態
    virtual void onExit() {}
    virtual void update(double dt) = 0;
    virtual void draw() = 0;

    // 截圖除錯模式的 --set key=value，預設不處理
    virtual void applyDebugOption(const std::string& /*key*/, const std::string& /*value*/) {}

protected:
    Game& game;
};
