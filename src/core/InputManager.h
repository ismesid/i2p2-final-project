#pragma once

#include <allegro5/allegro.h>

#include <string>

// 玩家可以做的抽象動作（遊戲邏輯只認這些，不直接認鍵盤代碼）
enum class Action { Up, Down, Left, Right, Action1, Action2, Action3 };

// 鍵盤與滑鼠輸入：把 Allegro 事件轉成「按住」與「這一幀剛按下」
class InputManager {
public:
    InputManager();

    // 主迴圈收到鍵盤／滑鼠事件時呼叫
    void handleEvent(const ALLEGRO_EVENT& event);
    // 每幀更新結束時呼叫：清掉「剛按下」旗標
    void endFrame();

    // 玩家動作（player = 1 或 2）。isDown 與 wasPressed 可以同時查，用來組合按鍵（例：下＋上）
    bool isDown(int player, Action action) const;
    bool wasPressed(int player, Action action) const;

    // 選單操作：兩位玩家都能操作選單
    bool menuUp() const;
    bool menuDown() const;
    bool menuLeft() const;
    bool menuRight() const;
    bool menuConfirm() const;     // F、逗號、Enter、空白鍵
    bool backPressed() const;     // ESC
    bool anyKeyPressed() const;

    // 直接查某個實體按鍵這一幀是否剛按下（例如劇情的 Space、Demo 模式的 0 鍵；計畫 014）
    bool wasKeyPressed(int keycode) const;

    // 滑鼠
    int mouseX() const;
    int mouseY() const;
    bool mouseMoved() const;      // 這一幀滑鼠有移動
    bool mouseClicked() const;    // 這一幀左鍵剛按下
    bool mouseHeld() const;       // 左鍵按住中（拖曳音量拉桿用）

    // 模擬輸入（截圖除錯模式用）
    const std::string& typedText() const { return typed; }
    void injectText(const std::string& text);
    void injectKey(int keycode, bool down);
    // false = 忽略真實鍵盤滑鼠事件（截圖模式）
    void setRealInputEnabled(bool enabled);

    // 鍵帽上要印的字（按鍵說明用），例：(1, Action1) → "F"、(2, Up) → "↑"
    // 方向鍵回傳 "↑" "↓" "←" "→"：字型不一定有這幾個字，ControlsGuide 看到它們會改畫三角形
    static std::string keyLabel(int player, Action action);

    // 把除錯用名稱（P1_UP、P2_A1、ESC、ENTER、1…）轉成 Allegro 按鍵代碼，找不到回傳 -1
    static int debugKeyCode(const std::string& name);

private:
    std::string typed;
    static int keyFor(int player, Action action);
    void setKey(int keycode, bool down);

    bool keyDown[ALLEGRO_KEY_MAX];
    bool keyPressed[ALLEGRO_KEY_MAX];
    bool anyPressed = false;
    int mousePosX = -1;
    int mousePosY = -1;
    bool mouseMovedFlag = false;
    bool mouseClickedFlag = false;
    bool mouseHeldFlag = false;
    bool realInputEnabled = true;
};
