#pragma once

#include "entities/GameObject.h"

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

#include <string>

// 頭上的漂浮文字（例：撿到道具時的「加速！」）：1.2 秒內往上飄並淡出，時間到自己 kill()。
// pos 是文字開始的位置（世界座標）。
class FloatingText : public GameObject {
public:
    FloatingText(ALLEGRO_FONT* font, const std::string& text, const Vec2& start, ALLEGRO_COLOR color);

    void update(double dt) override;
    void draw() override;

private:
    ALLEGRO_FONT* font;
    std::string text;
    ALLEGRO_COLOR color;
    double age = 0;
};
