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

void UiDraw::panel(float x, float y, float w, float h, ALLEGRO_COLOR fill, ALLEGRO_COLOR border) {
    al_draw_filled_rounded_rectangle(x, y, x + w, y + h, 12, 12, fill);
    al_draw_rounded_rectangle(x, y, x + w, y + h, 12, 12, border, 3);
}
