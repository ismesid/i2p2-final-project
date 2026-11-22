#pragma once

#include "ui/Button.h"

#include <vector>

class InputManager;
class ResourceManager;

// 一組按鈕：鍵盤（上下或左右移動、確認）與滑鼠（移上去選、點擊）都能操作
class ButtonMenu {
public:
    void addButton(const Button& button);
    Button& button(int index);
    int count() const;

    // 每幀呼叫；有按鈕被確認時回傳它的索引，否則回傳 -1
    int update(const InputManager& input);
    void draw(ResourceManager& resources) const;

    int selected() const;
    void setSelected(int index);

private:
    void move(int step);   // 往前／後移動游標，跳過停用的按鈕

    std::vector<Button> buttons;
    int selectedIndex = 0;
    double pressedTimer = 0;   // 剛按下時畫按下的樣子
};
