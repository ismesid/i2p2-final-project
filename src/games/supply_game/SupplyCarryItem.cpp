#include "games/supply_game/SupplyCarryItem.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

SupplyCarryItem::SupplyCarryItem(std::uint32_t id, const SupplyGameConfig::Supply& supply,
                                 const Vec2& position)
    : itemId(id), itemName(supply.name), rules(supply.carry), pointValue(supply.points),
      rewardWorkers(supply.workerReward), pos(position) {}

std::uint32_t SupplyCarryItem::id() const { return itemId; }
int SupplyCarryItem::spawnId() const { return spawnPointIndex + 1; }
const std::string& SupplyCarryItem::name() const { return itemName; }
int SupplyCarryItem::requiredWorkers() const { return rules.requiredWorkers; }
int SupplyCarryItem::maxWorkersPerPlayer() const { return rules.maxWorkersPerPlayer; }
double SupplyCarryItem::carrySpeedMultiplier() const { return rules.speedMultiplier; }
int SupplyCarryItem::points() const { return pointValue; }
int SupplyCarryItem::workerReward() const { return rewardWorkers; }
Vec2 SupplyCarryItem::position() const { return pos; }

int SupplyCarryItem::assignedWorkers(int team) const {
    if (team < 1 || team > 2) return 0;
    return assigned[team - 1];
}

bool SupplyCarryItem::canAssign(int team) const {
    if (team < 1 || team > 2) return false;
    return rules.requiredWorkers > 0 && assignedWorkers(team) < rules.maxWorkersPerPlayer;
}

void SupplyCarryItem::assignOne(int team) {
    if (team < 1 || team > 2) return;
    if (!canAssign(team)) return;
    ++assigned[team - 1];
}

void SupplyCarryItem::recall(int team) {
    if (team < 1 || team > 2) return;
    assigned[team - 1] = 0;
}

int SupplyCarryItem::carryingTeam() const {
    if (rules.requiredWorkers <= 0 || std::max(assigned[0], assigned[1]) < rules.requiredWorkers
        || assigned[0] == assigned[1]) return 0;
    return assigned[0] > assigned[1] ? 1 : 2;
}

double SupplyCarryItem::carryingSpeed() const {
    const int team = carryingTeam();
    if (team == 0) return 0;

    const int stronger = assigned[team - 1];
    const int weaker = assigned[2 - team];
    const double strengthRatio = static_cast<double>(stronger) / rules.requiredWorkers;
    const double contestRatio = 1.0 - static_cast<double>(weaker) / stronger;
    const double speed = SupplyGameConfig::BASE_CARRY_SPEED * rules.speedMultiplier * strengthRatio *
        std::pow(contestRatio, SupplyGameConfig::CARRY_CONTEST_EXPONENT);
    return std::min(speed, SupplyGameConfig::BASE_MAX_CARRY_SPEED * rules.speedMultiplier);
}

SupplyCarryItem::CarryStep SupplyCarryItem::planCarry(
    double dt, const Vec2& p1Base, const Vec2& p2Base, double baseRadius,
    double timeTolerance) const {
    const int team = carryingTeam();
    if (team == 0) return {pos};

    const Vec2 target = team == 1 ? p1Base : p2Base;
    const Vec2 offset = target - pos;
    const double distance = std::hypot(offset.x, offset.y);
    const double remaining = distance - baseRadius;
    constexpr double rounding = SupplyGameConfig::SCORE_RADIUS_ROUNDING_TOLERANCE;
    if (remaining <= rounding) return {pos, team, 0};
    if (dt <= 0) return {pos};

    const double speed = carryingSpeed();
    const double arrivalTime = remaining / speed;
    if (arrivalTime <= dt + timeTolerance) {
        return {target - offset * (baseRadius / distance), team, arrivalTime};
    }

    const Vec2 next = pos + offset * (speed * dt / distance);
    // A step that rounds onto the circle has also reached it.
    if (std::hypot(target.x - next.x, target.y - next.y) <= baseRadius + rounding) return {next, team, dt};
    return {next};
}

void SupplyCarryItem::applyPosition(const Vec2& position, bool trackMovement) {
    moved = trackMovement && (position.x != pos.x || position.y != pos.y);
    pos = position;
}

bool SupplyCarryItem::movedLastUpdate() const { return moved; }

double SupplyCarryItem::artDiameter() const {
    using Config = SupplyGameConfig;
    const bool small = rules.requiredWorkers == Config::SMALL.requiredWorkers;
    const bool seed = rewardWorkers > 0;
    const double radius = seed && small ? Config::SMALL_SEED_RADIUS : Config::ITEM_HALF_SIZE;
    // The original art spans about 19 pixels per 24-pixel cell. Keep that
    // visible size as the scoring-item baseline after trimming transparent edges.
    const double visibleFraction = seed ? (small ? 21.0 : 22.0) / 24 : 19.0 / 24;
    double scale = 1.15;
    if (rules.requiredWorkers == Config::MEDIUM.requiredWorkers) scale = 1.30;
    if (rules.requiredWorkers == Config::LARGE.requiredWorkers) scale = 1.45 * 1.10 * 1.5;
    if (rules.requiredWorkers == Config::GIANT.requiredWorkers) scale = 1.60 * 1.15 * 2.0;
    return 2 * radius * Config::ITEM_ART_SCALE * visibleFraction * scale;
}

void SupplyCarryItem::draw() const {
    const double halfSize = artDiameter() / 2;
    if (rewardWorkers > 0) {
        const float radius = halfSize;
        al_draw_filled_circle(pos.x, pos.y, radius, al_map_rgb(145, 224, 124));
        al_draw_circle(pos.x, pos.y, radius, al_map_rgb(40, 72, 32), SupplyGameConfig::ITEM_OUTLINE_WIDTH);
        return;
    }

    ALLEGRO_COLOR fill;
    if (rules.requiredWorkers == SupplyGameConfig::SMALL.requiredWorkers) fill = al_map_rgb(235, 220, 170);
    else if (rules.requiredWorkers == SupplyGameConfig::MEDIUM.requiredWorkers) fill = al_map_rgb(180, 220, 235);
    else fill = al_map_rgb(220, 190, 235);

    al_draw_filled_rectangle(static_cast<float>(pos.x - halfSize), static_cast<float>(pos.y - halfSize),
                             static_cast<float>(pos.x + halfSize), static_cast<float>(pos.y + halfSize), fill);
    al_draw_rectangle(static_cast<float>(pos.x - halfSize), static_cast<float>(pos.y - halfSize),
                      static_cast<float>(pos.x + halfSize), static_cast<float>(pos.y + halfSize),
                      al_map_rgb(40, 40, 40), SupplyGameConfig::ITEM_OUTLINE_WIDTH);
}
