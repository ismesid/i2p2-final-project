#include "games/dandori/DandoriCarryItem.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>

DandoriCarryItem::DandoriCarryItem(std::uint32_t id, const std::string& name,
                                   int requiredWorkers, const Vec2& position)
    : itemId(id), itemName(name), required(requiredWorkers), pos(position) {}

std::uint32_t DandoriCarryItem::id() const { return itemId; }
const std::string& DandoriCarryItem::name() const { return itemName; }
int DandoriCarryItem::requiredWorkers() const { return required; }
Vec2 DandoriCarryItem::position() const { return pos; }

int DandoriCarryItem::assignedWorkers(int team) const {
    if (team < 1 || team > 2) return 0;
    return assigned[team - 1];
}

bool DandoriCarryItem::canAssign(int team) const {
    if (team < 1 || team > 2) return false;
    return assignedWorkers(team) < 2 * required;
}

void DandoriCarryItem::assignOne(int team) {
    if (team < 1 || team > 2) return;
    if (!canAssign(team)) return;
    ++assigned[team - 1];
}

void DandoriCarryItem::recall(int team) {
    if (team < 1 || team > 2) return;
    assigned[team - 1] = 0;
}

void DandoriCarryItem::draw() const {
    ALLEGRO_COLOR fill;
    if (required == 1) fill = al_map_rgb(235, 220, 170);
    else if (required == 5) fill = al_map_rgb(180, 220, 235);
    else fill = al_map_rgb(220, 190, 235);

    al_draw_filled_rectangle(static_cast<float>(pos.x - 18), static_cast<float>(pos.y - 18),
                             static_cast<float>(pos.x + 18), static_cast<float>(pos.y + 18), fill);
    al_draw_rectangle(static_cast<float>(pos.x - 18), static_cast<float>(pos.y - 18),
                      static_cast<float>(pos.x + 18), static_cast<float>(pos.y + 18),
                      al_map_rgb(40, 40, 40), 3);
}
