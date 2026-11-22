#include "core/SceneManager.h"

#include "core/Game.h"

#include <allegro5/allegro_primitives.h>

void SceneManager::start(std::unique_ptr<Scene> first) {
    nextScene = std::move(first);
    swapToNext();
    phase = Phase::None;
}

void SceneManager::changeScene(std::unique_ptr<Scene> next) {
    nextScene = std::move(next);
    if (!instant && phase != Phase::FadeOut) {
        phase = Phase::FadeOut;
        fadeTimer = 0;
    }
}

void SceneManager::update(double dt) {
    if (phase == Phase::FadeOut) {
        // 淡出中：場景不更新，時間到就換場景並開始淡入
        fadeTimer += dt;
        if (fadeTimer >= FADE_SECONDS) {
            swapToNext();
            phase = Phase::FadeIn;
            fadeTimer = 0;
        }
        return;
    }
    if (phase == Phase::FadeIn) {
        fadeTimer += dt;
        if (fadeTimer >= FADE_SECONDS) phase = Phase::None;
        return;
    }

    if (currentScene) currentScene->update(dt);

    // 截圖模式不淡出：等 update 結束後立刻換
    if (instant && nextScene) swapToNext();
}

void SceneManager::draw() {
    if (currentScene) currentScene->draw();

    // 淡入淡出：在最上層畫一張半透明黑色矩形
    double alpha = 0;
    if (phase == Phase::FadeOut) alpha = fadeTimer / FADE_SECONDS;
    if (phase == Phase::FadeIn) alpha = 1.0 - fadeTimer / FADE_SECONDS;
    if (alpha > 0) {
        if (alpha > 1) alpha = 1;
        al_draw_filled_rectangle(0, 0, Game::SCREEN_W, Game::SCREEN_H,
                                 al_map_rgba_f(0, 0, 0, static_cast<float>(alpha)));
    }
}

void SceneManager::setInstant(bool value) { instant = value; }

Scene* SceneManager::current() { return currentScene.get(); }

void SceneManager::shutdown() {
    if (currentScene) currentScene->onExit();
    currentScene.reset();
    nextScene.reset();
}

void SceneManager::swapToNext() {
    if (!nextScene) return;
    if (currentScene) currentScene->onExit();
    currentScene = std::move(nextScene);
    currentScene->onEnter();
}
