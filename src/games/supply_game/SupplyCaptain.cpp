#include "games/supply_game/SupplyCaptain.h"

#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "games/supply_game/SupplyGameConfig.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

SupplyCaptain::SupplyCaptain(int index, InputManager& inputManager, const Vec2& spawn)
    : playerIndex(index), input(inputManager) {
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
    for (const auto& frames : walkFrames) {
        if (frames.front()) {
            artScale = SupplyGameConfig::CAPTAIN_ART_HEIGHT / al_get_bitmap_height(frames.front());
            break;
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

ALLEGRO_BITMAP* SupplyCaptain::currentSprite() const {
    const int direction = std::abs(facing.x) > std::abs(facing.y)
        ? (facing.x < 0 ? 2 : 3) : (facing.y < 0 ? 1 : 0);
    constexpr double secondsPerFrame = .12;
    const int frame = moving ? static_cast<int>(walkTime / secondsPerFrame) % 4 : 0;
    return walkFrames[direction][frame];
}

ALLEGRO_BITMAP* SupplyCaptain::portraitFrame() const { return walkFrames.front().front(); }

Rect SupplyCaptain::artBounds() const {
    if (auto* sprite = currentSprite()) {
        const double w = al_get_bitmap_width(sprite) * artScale;
        const double h = al_get_bitmap_height(sprite) * artScale;
        return {pos.x - w / 2, pos.y - h, w, h};
    }
    constexpr double radius = SupplyGameConfig::CAPTAIN_RADIUS * 1.2;
    return {pos.x - radius, pos.y - radius, 2 * radius, 2 * radius};
}

void SupplyCaptain::draw() {
    const auto team = playerIndex == 1 ? al_map_rgb(90, 160, 255) : al_map_rgb(255, 95, 95);
    const Rect bounds = artBounds();
    if (auto* sprite = currentSprite()) {
        al_draw_filled_ellipse(pos.x, pos.y, 38, 12, al_premul_rgba(16, 24, 24, 158));
        al_draw_ellipse(pos.x, pos.y, 38, 12, team, 3);
        al_draw_scaled_bitmap(sprite, 0, 0, al_get_bitmap_width(sprite), al_get_bitmap_height(sprite),
                              bounds.x, bounds.y, bounds.w, bounds.h, 0);
    } else {
        al_draw_filled_circle(pos.x, pos.y, bounds.w / 2, team);
        al_draw_circle(pos.x, pos.y, bounds.w / 2, al_map_rgb(255, 251, 233), 2);
    }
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
