#include "games/dandori/DandoriCaptain.h"

#include "core/InputManager.h"
#include "games/dandori/DandoriConfig.h"

#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

DandoriCaptain::DandoriCaptain(int index, InputManager& inputManager, ALLEGRO_FONT* font, const Vec2& spawn)
    : playerIndex(index), input(inputManager), labelFont(font) {
    setPosition(spawn);
}

void DandoriCaptain::update(double dt) {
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
    position.x += direction.x * DandoriConfig::CAPTAIN_SPEED * dt;
    position.y += direction.y * DandoriConfig::CAPTAIN_SPEED * dt;
    position.x = std::clamp(position.x, DandoriConfig::CAPTAIN_RADIUS,
                            DandoriConfig::WORLD_W - DandoriConfig::CAPTAIN_RADIUS);
    position.y = std::clamp(position.y, DandoriConfig::CAPTAIN_RADIUS,
                            DandoriConfig::WORLD_H - DandoriConfig::CAPTAIN_RADIUS);
    setPosition(position);
}

Vec2 DandoriCaptain::facingDirection() const { return facing; }

void DandoriCaptain::draw() {
    ALLEGRO_COLOR fill = playerIndex == 1 ? al_map_rgb(70, 150, 255) : al_map_rgb(255, 100, 100);
    al_draw_filled_circle(static_cast<float>(pos.x), static_cast<float>(pos.y),
                          DandoriConfig::CAPTAIN_RADIUS, fill);
    al_draw_circle(static_cast<float>(pos.x), static_cast<float>(pos.y),
                   DandoriConfig::CAPTAIN_RADIUS, al_map_rgb(255, 255, 255), 3);

    char label[4];
    label[0] = 'P';
    label[1] = static_cast<char>('0' + playerIndex);
    label[2] = '\0';
    al_draw_text(labelFont, al_map_rgb(255, 255, 255), pos.x, pos.y - 8,
                 ALLEGRO_ALIGN_CENTRE, label);

    char workerText[16];
    std::snprintf(workerText, sizeof(workerText), "%d", availableWorkerCount);
    al_draw_text(labelFont, al_map_rgb(255, 255, 255), pos.x,
                 pos.y - DandoriConfig::CAPTAIN_RADIUS - 18,
                 ALLEGRO_ALIGN_CENTRE, workerText);
}

int DandoriCaptain::availableWorkers() const { return availableWorkerCount; }
int DandoriCaptain::storedWorkers() const { return storedWorkerCount; }
void DandoriCaptain::setAvailableWorkers(int count) {
    availableWorkerCount = std::max(0, count);
}
void DandoriCaptain::setStoredWorkers(int count) {
    storedWorkerCount = std::max(0, count);
}
void DandoriCaptain::addAvailableWorkers(int count) {
    availableWorkerCount = std::max(0, availableWorkerCount + count);
}
void DandoriCaptain::addStoredWorkers(int count) {
    storedWorkerCount = std::max(0, storedWorkerCount + count);
}
