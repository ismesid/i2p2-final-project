#pragma once

#include "core/AudioManager.h"
#include "core/DebugOptions.h"
#include "core/GameSession.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "core/SaveManager.h"
#include "core/SceneManager.h"
#include "utils/Random.h"
#include "utils/Rect.h"

#include <allegro5/allegro.h>

// 整個遊戲程式：負責 Allegro 初始化、主迴圈（固定 60 FPS），並擁有各個管理器
class Game {
public:
    static constexpr int SCREEN_W = 1280;
    static constexpr int SCREEN_H = 720;
    static constexpr double FPS = 60.0;
    static constexpr double FRAME_DT = 1.0 / FPS;

    explicit Game(const DebugOptions& options);
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    bool init();      // 失敗回傳 false
    int run();        // 回傳程式結束碼
    void quit();      // 要求結束主迴圈（選單 Exit）

    InputManager& input();
    ResourceManager& resources();
    AudioManager& audio();
    SceneManager& scenes();
    GameSession& session();
    Random& random();
    SaveManager& save();

    bool isDebugDraw() const;
    bool isScreenshotMode() const;

private:
    int runNormal();
    int runScreenshot();
    void setupAssetDirectory();
    void loadUiFrames();
    void applySessionOptions();
    void updateDisplayArea();
    void handleDisplayInput(const ALLEGRO_EVENT& event);
    void drawFullscreenFrame();

    DebugOptions options;
    ALLEGRO_DISPLAY* display = nullptr;
    ALLEGRO_BITMAP* sceneCanvas = nullptr;
    Rect displayArea;
    double displayScale = 1.0;
    ALLEGRO_TIMER* timer = nullptr;
    ALLEGRO_EVENT_QUEUE* queue = nullptr;

    // 注意宣告順序：resources 要在 audio 之前建立、之後銷毀
    ResourceManager resourceManager;
    AudioManager audioManager{resourceManager};
    InputManager inputManager;
    SceneManager sceneManager;
    GameSession gameSession;
    Random randomGenerator;
    SaveManager saveManager{options.screenshot};   // 截圖模式不寫入存檔
    bool running = true;
};
