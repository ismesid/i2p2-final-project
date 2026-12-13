#pragma once

#include "entities/GameObject.h"
#include "utils/Rect.h"

class InputManager;
struct ALLEGRO_FONT;

class DandoriCaptain : public GameObject {
public:
    DandoriCaptain(int playerIndex, InputManager& input, ALLEGRO_FONT* labelFont, const Vec2& spawn);

    void update(double dt) override;
    void draw() override;

    Vec2 facingDirection() const;

private:
    int playerIndex;
    InputManager& input;
    ALLEGRO_FONT* labelFont;
    Vec2 facing{0, 1};
};
