#pragma once

#include "core/Scene.h"

#include <memory>

// 管理目前的場景與切換（淡出 → 換場景 → 淡入）
// changeScene() 只「記下」下一個場景，等目前這一幀的 update() 跑完才真正換掉，
// 避免場景在自己的 update() 裡被刪除
class SceneManager {
public:
    static constexpr double FADE_SECONDS = 0.3;

    // 直接開始第一個場景（不淡入）
    void start(std::unique_ptr<Scene> first);
    void changeScene(std::unique_ptr<Scene> next);

    void update(double dt);
    void draw();

    // true = 不做淡入淡出（截圖模式）
    void setInstant(bool instant);
    Scene* current();
    // 程式結束前呼叫：刪除所有場景（要在 Allegro 關閉前做）
    void shutdown();

private:
    enum class Phase { None, FadeOut, FadeIn };

    void swapToNext();

    std::unique_ptr<Scene> currentScene;
    std::unique_ptr<Scene> nextScene;
    Phase phase = Phase::None;
    double fadeTimer = 0;
    bool instant = false;
};
