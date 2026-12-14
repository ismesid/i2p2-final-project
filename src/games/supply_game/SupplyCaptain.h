#pragma once

#include "entities/GameObject.h"
#include "games/supply_game/SupplyGameConfig.h"
#include "utils/Rect.h"

class InputManager;
struct ALLEGRO_FONT;

class SupplyCaptain : public GameObject {
public:
    SupplyCaptain(int playerIndex, InputManager& input, ALLEGRO_FONT* labelFont, const Vec2& spawn);

    void update(double dt) override;
    void draw() override;

    Vec2 facingDirection() const;

    int availableWorkers() const;
    int storedWorkers() const;
    void setAvailableWorkers(int count);
    void setStoredWorkers(int count);
    void addAvailableWorkers(int count);
    void addStoredWorkers(int count);

private:
    int playerIndex;
    InputManager& input;
    ALLEGRO_FONT* labelFont;
    Vec2 facing;
    int availableWorkerCount = SupplyGameConfig::STARTING_WORKERS;
    int storedWorkerCount = 0;
};
