#pragma once

#include "utils/Rect.h"

#include <string>

class InputManager;
class ResourceManager;

// 一列音量拉桿：「標籤 + 軌道 + 把手 + 百分比」
// 暫停選單和主選單的 Settings 共用這個類別（組合），兩個地方長得一樣，程式也只寫一次
// 拉桿本身不碰 AudioManager：update() 回傳新的值，由呼叫端決定要套用到 BGM 還是音效
class VolumeSlider {
public:
    static constexpr double STEP = 0.05;   // 鍵盤每按一下 ±5%

    explicit VolumeSlider(const std::string& label);

    void setRect(const Rect& row);   // 整列的位置
    const Rect& rect() const;

    // selected = 鍵盤游標停在這一列；value = 目前音量（0~1）
    // 回傳新的音量（以 5% 為一格）。沒有操作時回傳原本的值
    double update(const InputManager& input, double dt, bool selected, double value);
    bool isDragging() const;

    void draw(ResourceManager& resources, double value, bool selected) const;

private:
    Rect trackRect() const;
    double valueAtMouse(int mouseX) const;
    static double snap(double value);   // 四捨五入到 5% 的格子

    std::string label;
    Rect row;
    double repeatTimer = 0;   // 按住左右鍵時，下一次自動移動的倒數
    bool dragging = false;    // 滑鼠正在拖曳把手
};
