#include "games/supply_game/SupplyCaptain.h"

#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "games/supply_game/SupplyGameConfig.h"

#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

SupplyCaptain::SupplyCaptain(int index, InputManager& inputManager, ALLEGRO_FONT* font, const Vec2& spawn)
    : playerIndex(index), input(inputManager), labelFont(font) {
    setPosition(spawn);
}

void SupplyCaptain::loadCharacterArt(ResourceManager& resources, CharacterId character) {
    const char* directions[] = {"down", "up", "left", "right"};
    const auto& info = CharacterInfo::get(character);
    for (std::size_t direction = 0; direction < walkFrames.size(); ++direction) {
        for (std::size_t frame = 0; frame < walkFrames[direction].size(); ++frame) {
            const auto path = info.framePath("walk", directions[direction], static_cast<int>(frame));
            if (!al_filename_exists(path.c_str())) continue;
            auto* bitmap = resources.bitmap(path);
            // The shared resource loader supplies a 64 × 64 bitmap when loading fails.
            if (bitmap && (al_get_bitmap_width(bitmap) != 64 || al_get_bitmap_height(bitmap) != 64)) {
                walkFrames[direction][frame] = bitmap;
            }
        }
        auto& frames = walkFrames[direction];
        const auto first = std::find_if(frames.begin(), frames.end(), [](auto* frame) { return frame != nullptr; });
        if (first != frames.end()) {
            for (auto*& frame : frames) {
                if (!frame) frame = *first;
            }
        }
    }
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
    moving = position.x != pos.x || position.y != pos.y;
    constexpr double walkPeriod = .48;
    walkTime = moving ? std::fmod(walkTime + dt, walkPeriod) : 0;
    setPosition(position);
}

Vec2 SupplyCaptain::facingDirection() const { return facing; }

void SupplyCaptain::draw() {
    const ALLEGRO_COLOR team = playerIndex == 1 ? al_map_rgb(83, 163, 246) : al_map_rgb(235, 117, 105);
    const ALLEGRO_COLOR shadow = al_premul_rgba(16, 24, 24, 158);
    const int direction = std::abs(facing.x) > std::abs(facing.y)
        ? (facing.x < 0 ? 2 : 3) : (facing.y < 0 ? 1 : 0);
    constexpr double secondsPerFrame = .12;
    const int frame = moving ? static_cast<int>(walkTime / secondsPerFrame) % 4 : 0;
    ALLEGRO_BITMAP* sprite = walkFrames[direction][frame];
    if (sprite) {
        al_draw_filled_ellipse(pos.x, pos.y + 17, 23, 8, shadow);
        al_draw_ellipse(pos.x, pos.y + 17, 23, 8, team, 2);
        const float w = al_get_bitmap_width(sprite);
        const float h = al_get_bitmap_height(sprite);
        const float height = 54;
        const float width = height * w / h;
        al_draw_scaled_bitmap(sprite, 0, 0, w, h, pos.x - width / 2, pos.y + 18 - height, width, height, 0);
    } else {
        al_draw_filled_circle(pos.x, pos.y, SupplyGameConfig::CAPTAIN_RADIUS, team);
        al_draw_circle(pos.x, pos.y, SupplyGameConfig::CAPTAIN_RADIUS, al_map_rgb(255, 251, 233), 2);
    }

    if (sprite) {
        al_draw_filled_rectangle(pos.x - 16, pos.y + 18, pos.x + 16, pos.y + 34, al_map_rgb(25, 37, 40));
        al_draw_rectangle(pos.x - 16, pos.y + 18, pos.x + 16, pos.y + 34, team, 1);
    }
    const char label[] = {'P', static_cast<char>('0' + playerIndex), '\0'};
    al_draw_text(labelFont, al_map_rgb(255, 251, 233), pos.x, sprite ? pos.y + 18 : pos.y - 8,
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
