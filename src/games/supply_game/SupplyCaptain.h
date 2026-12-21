#pragma once

#include "entities/CharacterInfo.h"
#include "entities/GameObject.h"
#include "games/supply_game/SupplyGameConfig.h"
#include "utils/Rect.h"

#include <array>

class InputManager;
class ResourceManager;
struct ALLEGRO_BITMAP;

class SupplyCaptain : public GameObject {
public:
    SupplyCaptain(int playerIndex, InputManager& input, const Vec2& spawn);

    void loadCharacterArt(ResourceManager& resources, CharacterId character);
    void update(double dt) override;
    void draw() override;

    Vec2 facingDirection() const;
    Rect artBounds() const;
    ALLEGRO_BITMAP* portraitFrame() const;

    int availableWorkers() const;
    int storedWorkers() const;
    void setAvailableWorkers(int count);
    void setStoredWorkers(int count);
    void addAvailableWorkers(int count);
    void addStoredWorkers(int count);

private:
    int playerIndex;
    InputManager& input;
    ALLEGRO_BITMAP* currentSprite() const;
    float artScale = 1.0f;
    Vec2 facing;
    std::array<std::array<ALLEGRO_BITMAP*, 4>, 4> walkFrames{};
    double walkTime = 0;
    bool moving = false;
    int availableWorkerCount = SupplyGameConfig::STARTING_WORKERS;
    int storedWorkerCount = 0;
};
