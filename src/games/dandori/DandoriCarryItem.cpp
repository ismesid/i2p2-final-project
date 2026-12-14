#include "games/dandori/DandoriCarryItem.h"

#include "games/dandori/DandoriConfig.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

namespace {

int teamSlot(int team) { return team - 1; }

}

DandoriCarryItem::DandoriCarryItem(std::uint32_t id, const std::string& name,
                                   int requiredWorkers, const Vec2& position)
    : itemId(id), itemName(name), required(requiredWorkers), pos(position) {}

std::uint32_t DandoriCarryItem::id() const { return itemId; }
const std::string& DandoriCarryItem::name() const { return itemName; }
int DandoriCarryItem::requiredWorkers() const { return required; }
Vec2 DandoriCarryItem::position() const { return pos; }
void DandoriCarryItem::setPosition(const Vec2& position) { pos = position; }

bool DandoriCarryItem::reserve(int team, int& stationIndex) {
    if (!canReserve(team)) return false;
    int slot = teamSlot(team);
    const int stationCount = 2 * required;
    for (int station = 0; station < stationCount; ++station) {
        const bool reserved = std::find(reservedStations[slot].begin(), reservedStations[slot].end(), station)
                           != reservedStations[slot].end();
        const bool attached = std::find(attachedStations[slot].begin(), attachedStations[slot].end(), station)
                           != attachedStations[slot].end();
        if (!reserved && !attached) {
            reservedStations[slot].push_back(station);
            stationIndex = station;
            return true;
        }
    }
    return false;
}

void DandoriCarryItem::markAttached(int team, int stationIndex) {
    int slot = teamSlot(team);
    auto reserved = std::find(reservedStations[slot].begin(), reservedStations[slot].end(), stationIndex);
    if (reserved != reservedStations[slot].end()) reservedStations[slot].erase(reserved);

    if (std::find(attachedStations[slot].begin(), attachedStations[slot].end(), stationIndex)
        == attachedStations[slot].end()) {
        attachedStations[slot].push_back(stationIndex);
    }
}

void DandoriCarryItem::release(int team, int stationIndex) {
    int slot = teamSlot(team);
    reservedStations[slot].erase(std::remove(reservedStations[slot].begin(), reservedStations[slot].end(), stationIndex),
                                 reservedStations[slot].end());
    attachedStations[slot].erase(std::remove(attachedStations[slot].begin(), attachedStations[slot].end(), stationIndex),
                                 attachedStations[slot].end());
}

bool DandoriCarryItem::canReserve(int team) const {
    return reservedCount(team) + attachedCount(team) < 2 * required;
}

int DandoriCarryItem::reservedCount(int team) const {
    return static_cast<int>(reservedStations[teamSlot(team)].size());
}

int DandoriCarryItem::attachedCount(int team) const {
    return static_cast<int>(attachedStations[teamSlot(team)].size());
}

Vec2 DandoriCarryItem::stationPosition(int team, int stationIndex) const {
    const int ringColumns = 6;
    const int ring = stationIndex / ringColumns;
    const int slot = stationIndex % ringColumns;
    const double lateral = (slot - 2.5) * DandoriConfig::WORKER_SPACING_X;
    const double backward = 58 + ring * DandoriConfig::WORKER_SPACING_Y;

    Vec2 station = pos;
    station.x += team == 1 ? -backward : backward;
    station.y += lateral;
    station.x = std::clamp(station.x, DandoriConfig::WORKER_RADIUS,
                           DandoriConfig::WORLD_W - DandoriConfig::WORKER_RADIUS);
    station.y = std::clamp(station.y, DandoriConfig::WORKER_RADIUS,
                           DandoriConfig::WORLD_H - DandoriConfig::WORKER_RADIUS);
    return station;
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
