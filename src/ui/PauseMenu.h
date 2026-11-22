#pragma once

#include "utils/Rect.h"

#include <string>

class AudioManager;
class InputManager;
class ResourceManager;

// 暫停選單：繼續 / 重新開始 / BGM 音量 / 音效音量 / 回大廳或主選單
// ESC 的開關由 MiniGame 統一處理（選單開著時按 ESC = 繼續），這裡不讀 ESC
class PauseMenu {
public:
    enum class Result { None, Resume, Restart, Exit };

    explicit PauseMenu(const std::string& exitLabel);

    void open();                          // 每次打開時游標回到「繼續」
    Result update(const InputManager& input, AudioManager& audio);
    void draw(ResourceManager& resources, const AudioManager& audio) const;

private:
    static constexpr int ITEM_COUNT = 5;
    enum Item { RESUME = 0, RESTART = 1, BGM = 2, SFX = 3, EXIT = 4 };

    Rect itemRect(int index) const;
    void changeVolume(int item, int step, AudioManager& audio);

    std::string exitText;
    int selected = 0;
};
