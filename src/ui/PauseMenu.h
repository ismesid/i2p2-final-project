#pragma once

#include "ui/VolumeSlider.h"
#include "utils/Rect.h"

#include <string>
#include <vector>

class AudioManager;
class InputManager;
class ResourceManager;

// 暫停選單：繼續 / 重新開始 /（按鍵說明）/ BGM 音量 / 音效音量 / 回大廳或主選單
// ESC 的開關由 MiniGame 統一處理（選單開著時按 ESC = 繼續），這裡不讀 ESC
class PauseMenu {
public:
    enum class Result { None, Resume, Restart, Controls, Exit };

    explicit PauseMenu(const std::string& exitLabel);

    void open();                          // 每次打開時游標回到「繼續」
    // true = 多一項「Controls」（有開場按鍵說明的小遊戲才開，計畫 010）
    void setHasControls(bool hasControls);
    // dt：按住左右鍵連續調音量需要計時
    Result update(const InputManager& input, AudioManager& audio, double dt);
    void draw(ResourceManager& resources, const AudioManager& audio) const;

private:
    enum Item { RESUME, RESTART, CONTROLS, BGM, SFX, EXIT };

    int itemCount() const;
    float panelHeight() const;   // 面板高度跟著項目數變
    float panelY() const;
    Rect itemRect(int index) const;
    void layoutSliders();   // 項目數改變時，重新擺放兩條拉桿的位置

    std::string exitText;
    // 目前顯示的項目（依序）；selected 是這個 vector 的位置
    // 用 vector 而不是固定編號：多插一項 Controls 時，後面的音量列、離開不會錯位
    std::vector<Item> items = {RESUME, RESTART, BGM, SFX, EXIT};
    int selected = 0;
    VolumeSlider bgmSlider{"Music"};
    VolumeSlider sfxSlider{"Sound"};
};
