#include "core/Game.h"

#include "core/AssetPaths.h"

#include "scenes/SceneFactory.h"
#include "scenes/TitleScene.h"
#include "ui/CooldownIcon.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_acodec.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>

#include <algorithm>
#include <cstdio>

namespace {
void injectReplayFrame(const DebugOptions& options, InputManager& input, int frame) {
    for (const auto& event : options.inputs) {
        if (event.frame != frame) continue;
        if (!event.text.empty()) input.injectText(event.text);
        else input.injectKey(event.keycode, event.down);
    }
}
}

Game::Game(const DebugOptions& opts) : options(opts) { randomGenerator.seed(options.seed); }

Game::~Game() {
    // 先刪場景、停音樂、釋放素材，最後才關閉 Allegro 的視窗與事件
    sceneManager.shutdown();
    audioManager.stopBgm();
    // UiDraw／CooldownIcon 記住的框圖片即將被釋放，先清掉指標
    UiDraw::setPanelFrame(nullptr);
    CooldownIcon::setSlotFrame(nullptr);
    resourceManager.clear();
    if (queue) al_destroy_event_queue(queue);
    if (timer) al_destroy_timer(timer);
    if (sceneCanvas) al_destroy_bitmap(sceneCanvas);
    if (display) al_destroy_display(display);
}

bool Game::init() {
    if (!al_init()) {
        std::fprintf(stderr, "Allegro 初始化失敗\n");
        return false;
    }
    al_init_image_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_init_primitives_addon();
    al_install_keyboard();
    al_install_mouse();

    // 音效：沒有音效裝置也能玩（只是沒有聲音）
    bool audioOk = al_install_audio() && al_init_acodec_addon() && al_reserve_samples(16);
    audioManager.setAvailable(audioOk);
    if (!audioOk) std::fprintf(stderr, "音效初始化失敗，遊戲將靜音執行\n");

    setupAssetDirectory();
    // 存檔路徑 save/ 是相對於專案根目錄，所以要在切換資料夾之後才讀
    saveManager.load();
    audioManager.setBgmVolume(saveManager.bgmVolume());
    audioManager.setSfxVolume(saveManager.sfxVolume());

    al_set_new_window_title("King of the House");
    al_set_new_display_flags(options.screenshot ? ALLEGRO_WINDOWED : ALLEGRO_FULLSCREEN_WINDOW);
    display = al_create_display(SCREEN_W, SCREEN_H);
    if (!display) {
        std::fprintf(stderr, "無法建立視窗\n");
        return false;
    }
    if (!options.screenshot) {
        sceneCanvas = al_create_bitmap(SCREEN_W, SCREEN_H);
        if (!sceneCanvas) {
            std::fprintf(stderr, "無法建立遊戲畫布\n");
            return false;
        }
        updateDisplayArea();
    }

    timer = al_create_timer(FRAME_DT);
    queue = al_create_event_queue();
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));
    // 截圖模式不接收真實鍵盤滑鼠，結果只由 --input 決定
    if (!options.screenshot) {
        al_register_event_source(queue, al_get_keyboard_event_source());
        al_register_event_source(queue, al_get_mouse_event_source());
    }
    loadUiFrames();
    return true;
}

// 像素風面板框、技能格框（計畫 013 M3）：建立視窗後才能載入圖片
// ResourceManager 找不到檔案會回傳洋紅方塊，所以先確認檔案存在；缺檔就傳 nullptr，退回原本的圓角框
void Game::loadUiFrames() {
    auto loadIfExists = [this](const char* path) -> ALLEGRO_BITMAP* {
        return al_filename_exists(path) ? resourceManager.bitmap(path) : nullptr;
    };
    UiDraw::setPanelFrame(loadIfExists(AssetPaths::FRAME_PANEL));
    CooldownIcon::setSlotFrame(loadIfExists(AssetPaths::FRAME_SLOT));
}

// 素材路徑基準：找到含有 assets/ 的資料夾並切換過去
// （從 repo 根目錄執行、在 build/ 或 build/debug/ 裡執行 game.exe 都能找到素材）
void Game::setupAssetDirectory() {
    ALLEGRO_PATH* path = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
    if (!path) return;
    for (int tries = 0; tries < 3; tries++) {
        ALLEGRO_PATH* probe = al_clone_path(path);
        al_append_path_component(probe, "assets");
        bool found = al_filename_exists(al_path_cstr(probe, ALLEGRO_NATIVE_PATH_SEP));
        al_destroy_path(probe);
        if (found) {
            al_change_directory(al_path_cstr(path, ALLEGRO_NATIVE_PATH_SEP));
            break;
        }
        // 往上一層（build/debug/ → build/ → 專案根目錄）
        if (al_get_path_num_components(path) == 0) break;
        al_remove_path_component(path, -1);
    }
    al_destroy_path(path);
}

// 把命令列的 --p1 / --p2 / --mode 套進 GameSession（截圖用，正常遊玩沒給就是預設值）
void Game::applySessionOptions() {
    CharacterInfo::fromKey(options.p1, gameSession.p1Char);
    CharacterInfo::fromKey(options.p2, gameSession.p2Char);
    gameSession.mode = (options.mode == "story") ? GameMode::Story : GameMode::Free;
}

int Game::run() {
    applySessionOptions();
    return options.screenshot ? runScreenshot() : runNormal();
}

void Game::updateDisplayArea() {
    const int width = al_get_display_width(display);
    const int height = al_get_display_height(display);
    displayScale = std::min(static_cast<double>(width) / SCREEN_W, static_cast<double>(height) / SCREEN_H);
    const double scaledWidth = SCREEN_W * displayScale;
    const double scaledHeight = SCREEN_H * displayScale;
    displayArea = Rect((width - scaledWidth) / 2.0, (height - scaledHeight) / 2.0, scaledWidth, scaledHeight);
}

void Game::handleDisplayInput(const ALLEGRO_EVENT& event) {
    if (event.type != ALLEGRO_EVENT_MOUSE_AXES && event.type != ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
        inputManager.handleEvent(event);
        return;
    }

    // 用繪製畫布的同一份尺寸與偏移，把滑鼠座標換回選單使用的座標。
    ALLEGRO_EVENT logicalEvent = event;
    const double x = (event.mouse.x - displayArea.x) / displayScale;
    const double y = (event.mouse.y - displayArea.y) / displayScale;
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) {
        logicalEvent.mouse.x = static_cast<int>(x);
        logicalEvent.mouse.y = static_cast<int>(y);
    } else {
        // 點在黑邊沒有遊戲動作。滑鼠移到黑邊時回報畫布外的位置。
        if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) return;
        logicalEvent.mouse.x = -1;
        logicalEvent.mouse.y = -1;
    }
    inputManager.handleEvent(logicalEvent);
}

void Game::drawFullscreenFrame() {
    ALLEGRO_TRANSFORM identity;
    al_identity_transform(&identity);

    al_set_target_bitmap(sceneCanvas);
    al_use_transform(&identity);
    al_reset_clipping_rectangle();
    al_clear_to_color(al_map_rgb(0, 0, 0));
    sceneManager.draw();

    al_set_target_backbuffer(display);
    al_use_transform(&identity);
    al_reset_clipping_rectangle();
    al_clear_to_color(al_map_rgb(0, 0, 0));
    al_draw_scaled_bitmap(sceneCanvas, 0, 0, SCREEN_W, SCREEN_H,
                          displayArea.x, displayArea.y, displayArea.w, displayArea.h, 0);
    al_flip_display();
}

int Game::runNormal() {
    sceneManager.start(std::make_unique<TitleScene>(*this));
    al_start_timer(timer);
    bool redraw = false;
    const bool replay = options.debugDraw && !options.inputs.empty();
    int replayFrame = 0;
    if (replay) inputManager.setRealInputEnabled(false);

    while (running) {
        ALLEGRO_EVENT event;
        al_wait_for_event(queue, &event);

        if (event.type == ALLEGRO_EVENT_TIMER) {
            if (replay) injectReplayFrame(options, inputManager, ++replayFrame);
            // 固定 dt 更新：遊戲速度不受電腦快慢影響
            sceneManager.update(FRAME_DT);
            inputManager.endFrame();
            redraw = true;
        } else if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            running = false;
        } else if (event.type == ALLEGRO_EVENT_DISPLAY_RESIZE) {
            if (al_acknowledge_resize(display)) {
                updateDisplayArea();
                redraw = true;
            }
        } else if (event.type == ALLEGRO_EVENT_DISPLAY_SWITCH_IN) {
            updateDisplayArea();
            redraw = true;
        } else {
            handleDisplayInput(event);
        }

        // 事件都處理完才畫，電腦慢時跳過繪圖但不跳過更新
        if (redraw && al_is_event_queue_empty(queue)) {
            redraw = false;
            drawFullscreenFrame();
        }
    }
    return 0;
}

int Game::runScreenshot() {
    inputManager.setRealInputEnabled(false);
    audioManager.setMuted(true);
    sceneManager.setInstant(true);

    std::unique_ptr<Scene> scene = SceneFactory::createByName(options.sceneName, *this);
    if (!scene) {
        std::fprintf(stderr, "不認得的場景名稱：%s\n", options.sceneName.c_str());
        DebugOptions::printUsage();
        return 1;
    }
    // 建構場景 → onEnter() → 套用 --set → 開始第 1 幀
    sceneManager.start(std::move(scene));
    for (const auto& kv : options.sets) {
        if (sceneManager.current()) sceneManager.current()->applyDebugOption(kv.first, kv.second);
    }

    for (int frame = 1; frame <= options.frames && running; frame++) {
        // 1. 套用這一幀的模擬按鍵
        injectReplayFrame(options, inputManager, frame);
        // 2. 更新
        sceneManager.update(FRAME_DT);
        inputManager.endFrame();
        // 3. 繪圖
        al_clear_to_color(al_map_rgb(0, 0, 0));
        sceneManager.draw();
        // 4. 存檔（一定要在 flip 之前）
        bool isLast = (frame == options.frames);
        bool isShot = std::find(options.shotAt.begin(), options.shotAt.end(), frame) != options.shotAt.end();
        if (isLast || isShot) {
            std::string out = isLast ? options.outPath : DebugOptions::shotPath(options.outPath, frame);
            if (!al_save_bitmap(out.c_str(), al_get_backbuffer(display))) {
                std::fprintf(stderr, "存檔失敗：%s\n", out.c_str());
                return 1;
            }
        }
        al_flip_display();
        // 讓視窗不會被系統判定為沒有回應
        ALLEGRO_EVENT event;
        while (al_get_next_event(queue, &event)) {
        }
    }
    return 0;
}

void Game::quit() { running = false; }

InputManager& Game::input() { return inputManager; }
ResourceManager& Game::resources() { return resourceManager; }
AudioManager& Game::audio() { return audioManager; }
SceneManager& Game::scenes() { return sceneManager; }
GameSession& Game::session() { return gameSession; }
Random& Game::random() { return randomGenerator; }
SaveManager& Game::save() { return saveManager; }

bool Game::isDebugDraw() const { return options.debugDraw; }
bool Game::isScreenshotMode() const { return options.screenshot; }
