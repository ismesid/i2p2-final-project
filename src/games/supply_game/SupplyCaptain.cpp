#include "games/supply_game/SupplyCaptain.h"

#include "core/InputManager.h"
#include "games/supply_game/SupplyGameConfig.h"

#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

SupplyCaptain::SupplyCaptain(int index, InputManager& inputManager, ALLEGRO_FONT* font, const Vec2& spawn)
    : playerIndex(index), input(inputManager), labelFont(font) {
    setPosition(spawn);
}

void SupplyCaptain::update(double dt) {
    Vec2 direction;
    direction.x = input.isDown(playerIndex, Action::Right) ? 1 : 0;
    direction.x -= input.isDown(playerIndex, Action::Left) ? 1 : 0;
    direction.y = input.isDown(playerIndex, Action::Down) ? 1 : 0;
    direction.y -= input.isDown(playerIndex, Action::Up) ? 1 : 0;

    const double length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length > 0) {
        direction.x /= length;
        direction.y /= length;
        facing = direction;
    }

    Vec2 position = pos;
    position.x += direction.x * SupplyGameConfig::CAPTAIN_SPEED * dt;
    position.y += direction.y * SupplyGameConfig::CAPTAIN_SPEED * dt;
    position.x = std::clamp(position.x, SupplyGameConfig::CAPTAIN_RADIUS,
                            SupplyGameConfig::WORLD_W - SupplyGameConfig::CAPTAIN_RADIUS);
    position.y = std::clamp(position.y, SupplyGameConfig::CAPTAIN_RADIUS,
                            SupplyGameConfig::WORLD_H - SupplyGameConfig::CAPTAIN_RADIUS);
    setPosition(position);
}

Vec2 SupplyCaptain::facingDirection() const { return facing; }

void SupplyCaptain::draw() {
    ALLEGRO_COLOR fill = playerIndex == 1 ? al_map_rgb(70, 150, 255) : al_map_rgb(255, 100, 100);
    al_draw_filled_circle(static_cast<float>(pos.x), static_cast<float>(pos.y),
                          SupplyGameConfig::CAPTAIN_RADIUS, fill);
    al_draw_circle(static_cast<float>(pos.x), static_cast<float>(pos.y),
                   SupplyGameConfig::CAPTAIN_RADIUS, al_map_rgb(255, 255, 255), 3);

    char label[4];
    label[0] = 'P';
    label[1] = static_cast<char>('0' + playerIndex);
    label[2] = '\0';
    al_draw_text(labelFont, al_map_rgb(255, 255, 255), pos.x, pos.y - 8,
                 ALLEGRO_ALIGN_CENTRE, label);

}

int SupplyCaptain::availableWorkers() const { return availableWorkerCount; }
int SupplyCaptain::storedWorkers() const { return storedWorkerCount; }
void SupplyCaptain::setAvailableWorkers(int count) {
    availableWorkerCount = std::max(0, count);
}
void SupplyCaptain::setStoredWorkers(int count) {
    storedWorkerCount = std::max(0, count);
}
void SupplyCaptain::addAvailableWorkers(int count) {
    availableWorkerCount = std::max(0, availableWorkerCount + count);
}
void SupplyCaptain::addStoredWorkers(int count) {
    storedWorkerCount = std::max(0, storedWorkerCount + count);
}
