#include "ui/Button.h"

#include "core/AssetPaths.h"
#include "core/ResourceManager.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro.h>

#include <algorithm>

Button::Button(const Rect& rect, const std::string& label, ButtonStyle style)
    : area(rect), text(label), style(style) {}

void Button::draw(ResourceManager& resources, bool hovered, bool pressed) const {
    // 依狀態選底圖
    const char* path;
    if (style == ButtonStyle::Red) {
        path = pressed ? AssetPaths::BUTTON_RED_PRESSED : (hovered ? AssetPaths::BUTTON_RED_HOVER : AssetPaths::BUTTON_RED);
    } else {
        path = pressed ? AssetPaths::BUTTON_WHITE_PRESSED
                       : (hovered ? AssetPaths::BUTTON_WHITE_HOVER : AssetPaths::BUTTON_WHITE);
    }
    ALLEGRO_BITMAP* bmp = resources.bitmap(path);

    // 停用時變暗；被選到時稍微放大
    ALLEGRO_COLOR tint = isEnabled ? al_map_rgb(255, 255, 255) : al_map_rgb(110, 110, 110);
    float grow = (hovered && isEnabled) ? 6.0f : 0.0f;
    al_draw_tinted_scaled_bitmap(bmp, tint, 0, 0, al_get_bitmap_width(bmp), al_get_bitmap_height(bmp),
                                 area.x - grow, area.y - grow / 2, area.w + grow * 2, area.h + grow, 0);

    // 文字：紅色按鈕用米白字＋深色描邊；白色按鈕底圖是半透明的，用白字＋深色粗描邊才看得清楚
    // 英文按鈕使用英數像素字型。含中文的標籤使用可顯示中文的字型。
    bool isAscii = std::all_of(text.begin(), text.end(), [](unsigned char c) { return c < 0x80; });
    int fontSize = (style == ButtonStyle::Red) ? 24 : 30;
    ALLEGRO_FONT* font = resources.font(isAscii ? AssetPaths::FONT_NUMBER : AssetPaths::FONT_CHINESE,
                                        isAscii ? fontSize : fontSize + 6);
    ALLEGRO_COLOR color = isEnabled ? al_map_rgb(255, 245, 220) : al_map_rgb(170, 170, 170);
    ALLEGRO_COLOR outline = (style == ButtonStyle::Red) ? al_map_rgb(70, 25, 20) : al_map_rgb(40, 30, 50);
    int thickness = (style == ButtonStyle::Red) ? 2 : 3;
    float textY = area.y + area.h / 2 - al_get_font_line_height(font) / 2.0f;
    UiDraw::outlinedText(font, color, outline, area.x + area.w / 2, textY, ALLEGRO_ALIGN_CENTRE, text, thickness);
}

bool Button::contains(int x, int y) const { return area.contains(x, y); }

const Rect& Button::rect() const { return area; }
const std::string& Button::label() const { return text; }
void Button::setLabel(const std::string& value) { text = value; }
bool Button::enabled() const { return isEnabled; }
void Button::setEnabled(bool value) { isEnabled = value; }
