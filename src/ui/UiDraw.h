#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

#include <string>

// 常用的繪圖小工具（文字描邊、背景圖填滿、面板）
class UiDraw {
public:
    // 有描邊的文字（像素字在亮背景上也看得清楚）
    static void outlinedText(ALLEGRO_FONT* font, ALLEGRO_COLOR color, ALLEGRO_COLOR outline, float x, float y,
                             int flags, const std::string& text, int thickness = 2);
    // 圖片等比例放大到蓋滿整個畫面（多出的部分裁掉）
    static void coverScreen(ALLEGRO_BITMAP* bmp, ALLEGRO_COLOR tint);
    // 圖片等比例縮放到 maxW × maxH 以內，以 (cx, cy) 為中心
    static void fitImage(ALLEGRO_BITMAP* bmp, float cx, float cy, float maxW, float maxH, ALLEGRO_COLOR tint);
    // 半透明圓角面板
    static void panel(float x, float y, float w, float h, ALLEGRO_COLOR fill, ALLEGRO_COLOR border);
};
