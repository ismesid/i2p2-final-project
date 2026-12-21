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
    // 面板：有設定像素風框（frame_panel.png）就用九宮格畫框、fill 當框內底色；沒有就畫半透明圓角框
    // border 只在退回圓角框時使用
    static void panel(float x, float y, float w, float h, ALLEGRO_COLOR fill, ALLEGRO_COLOR border);
    // 由 Game 在素材準備好之後設定（UiDraw 全是 static 函式，拿不到 ResourceManager）；nullptr = 用圓角框
    static void setPanelFrame(ALLEGRO_BITMAP* frame);

    // 九宮格：四個角照原比例（最近鄰放大 scale 倍）、四條邊拉長、中間拉滿，框的角不會變形
    // corner = 原圖裡角的像素數；面板太小時四個角等比縮小，不會重疊
    static void nineSlice(ALLEGRO_BITMAP* bmp, float x, float y, float w, float h, int corner, float scale,
                          ALLEGRO_COLOR tint);
};
