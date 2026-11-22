#pragma once

#include "utils/Rect.h"

#include <string>

class ResourceManager;

// 按鈕外觀：紅色（主選單）或白色（模式選擇等）
enum class ButtonStyle { Red, White };

// 一顆按鈕：位置、文字、外觀，可以停用（顯示灰色）
class Button {
public:
    Button(const Rect& rect, const std::string& label, ButtonStyle style = ButtonStyle::Red);

    // hovered = 被游標選到；pressed = 剛按下（畫按下的樣子）
    void draw(ResourceManager& resources, bool hovered, bool pressed) const;
    bool contains(int x, int y) const;

    const Rect& rect() const;
    const std::string& label() const;
    void setLabel(const std::string& text);
    bool enabled() const;
    void setEnabled(bool value);

private:
    Rect area;
    std::string text;
    ButtonStyle style;
    bool isEnabled = true;
};
