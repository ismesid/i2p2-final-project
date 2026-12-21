#include "ui/UiDraw.h"

#include "core/Game.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>

void UiDraw::outlinedText(ALLEGRO_FONT* font, ALLEGRO_COLOR color, ALLEGRO_COLOR outline, float x, float y,
                          int flags, const std::string& text, int thickness) {
    // 往 8 個方向各畫一次描邊色，再畫本體
    for (int dx = -thickness; dx <= thickness; dx += thickness) {
        for (int dy = -thickness; dy <= thickness; dy += thickness) {
            if (dx == 0 && dy == 0) continue;
            al_draw_text(font, outline, x + dx, y + dy, flags, text.c_str());
        }
    }
    al_draw_text(font, color, x, y, flags, text.c_str());
}

void UiDraw::coverScreen(ALLEGRO_BITMAP* bmp, ALLEGRO_COLOR tint) {
    float w = static_cast<float>(al_get_bitmap_width(bmp));
    float h = static_cast<float>(al_get_bitmap_height(bmp));
    float scale = std::max(Game::SCREEN_W / w, Game::SCREEN_H / h);
    float dw = w * scale;
    float dh = h * scale;
    al_draw_tinted_scaled_bitmap(bmp, tint, 0, 0, w, h, (Game::SCREEN_W - dw) / 2, (Game::SCREEN_H - dh) / 2, dw,
                                 dh, 0);
}

void UiDraw::fitImage(ALLEGRO_BITMAP* bmp, float cx, float cy, float maxW, float maxH, ALLEGRO_COLOR tint) {
    float w = static_cast<float>(al_get_bitmap_width(bmp));
    float h = static_cast<float>(al_get_bitmap_height(bmp));
    float scale = std::min(maxW / w, maxH / h);
    float dw = w * scale;
    float dh = h * scale;
    al_draw_tinted_scaled_bitmap(bmp, tint, 0, 0, w, h, cx - dw / 2, cy - dh / 2, dw, dh, 0);
}

namespace {
ALLEGRO_BITMAP* panelFrame = nullptr;   // 像素風面板框（計畫 013）；nullptr = 用圓角框
const int PANEL_CORNER = 8;             // frame_panel.png 角的大小（原圖像素）
const float PANEL_SCALE = 3;            // 原圖 1 像素 = 畫面 3 像素（和紅色按鈕的像素大小接近）
const float PANEL_FILL_INSET = 6;       // 底色往內縮一點，才不會從框的圓角露出來
}  // namespace

void UiDraw::setPanelFrame(ALLEGRO_BITMAP* frame) { panelFrame = frame; }

void UiDraw::panel(float x, float y, float w, float h, ALLEGRO_COLOR fill, ALLEGRO_COLOR border) {
    if (!panelFrame) {
        al_draw_filled_rounded_rectangle(x, y, x + w, y + h, 12, 12, fill);
        al_draw_rounded_rectangle(x, y, x + w, y + h, 12, 12, border, 3);
        return;
    }
    // 先畫各畫面自己的底色（保留原本的顏色與透明度），再蓋上框（框的內部是透明的）
    al_draw_filled_rectangle(x + PANEL_FILL_INSET, y + PANEL_FILL_INSET, x + w - PANEL_FILL_INSET,
                             y + h - PANEL_FILL_INSET, fill);
    nineSlice(panelFrame, x, y, w, h, PANEL_CORNER, PANEL_SCALE, al_map_rgb(255, 255, 255));
}

void UiDraw::nineSlice(ALLEGRO_BITMAP* bmp, float x, float y, float w, float h, int corner, float scale,
                       ALLEGRO_COLOR tint) {
    if (!bmp) return;
    const float srcW = static_cast<float>(al_get_bitmap_width(bmp));
    const float srcH = static_cast<float>(al_get_bitmap_height(bmp));
    const float c = static_cast<float>(corner);
    // 畫面上角的大小；面板太小就縮小角（最多佔一半）
    const float d = std::min({c * scale, w / 2, h / 2});
    // 三欄、三列的「原圖起點／長度」與「畫面起點／長度」
    const float sx[3] = {0, c, srcW - c};
    const float sw[3] = {c, srcW - 2 * c, c};
    const float sy[3] = {0, c, srcH - c};
    const float sh[3] = {c, srcH - 2 * c, c};
    const float dx[3] = {x, x + d, x + w - d};
    const float dw[3] = {d, w - 2 * d, d};
    const float dy[3] = {y, y + d, y + h - d};
    const float dh[3] = {d, h - 2 * d, d};
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (dw[col] <= 0 || dh[row] <= 0) continue;
            al_draw_tinted_scaled_bitmap(bmp, tint, sx[col], sy[row], sw[col], sh[row], dx[col], dy[row], dw[col],
                                         dh[row], 0);
        }
    }
}
