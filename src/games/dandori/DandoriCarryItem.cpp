#include "games/dandori/DandoriCarryItem.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

DandoriCarryItem::DandoriCarryItem(std::uint32_t id, const DandoriConfig::Supply& supply,
                                 const Vec2& position)
    : itemId(id), itemName(supply.name), rules(supply.carry), pointValue(supply.points),
      rewardWorkers(supply.workerReward), pos(position) {}

std::uint32_t DandoriCarryItem::id() const { return itemId; }
int DandoriCarryItem::spawnId() const { return spawnPointIndex + 1; }
const std::string& DandoriCarryItem::name() const { return itemName; }
int DandoriCarryItem::requiredWorkers() const { return rules.requiredWorkers; }
int DandoriCarryItem::maxWorkersPerPlayer() const { return rules.maxWorkersPerPlayer; }
double DandoriCarryItem::carrySpeedMultiplier() const { return rules.speedMultiplier; }
int DandoriCarryItem::points() const { return pointValue; }
int DandoriCarryItem::workerReward() const { return rewardWorkers; }
Vec2 DandoriCarryItem::position() const { return pos; }

int DandoriCarryItem::assignedWorkers(int team) const {
    if (team < 1 || team > 2) return 0;
    return assigned[team - 1];
}

bool DandoriCarryItem::canAssign(int team) const {
    if (team < 1 || team > 2) return false;
    return rules.requiredWorkers > 0 && assignedWorkers(team) < rules.maxWorkersPerPlayer;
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

int DandoriCarryItem::carryingTeam() const {
    if (rules.requiredWorkers <= 0 || std::max(assigned[0], assigned[1]) < rules.requiredWorkers
        || assigned[0] == assigned[1]) return 0;
    return assigned[0] > assigned[1] ? 1 : 2;
}

double DandoriCarryItem::carryingSpeed() const {
    const int team = carryingTeam();
    if (team == 0) return 0;

    const int stronger = assigned[team - 1];
    const int weaker = assigned[2 - team];
    const double strengthRatio = static_cast<double>(stronger) / rules.requiredWorkers;
    const double contestRatio = 1.0 - static_cast<double>(weaker) / stronger;
    const double speed = DandoriConfig::BASE_CARRY_SPEED * rules.speedMultiplier * strengthRatio *
        std::pow(contestRatio, DandoriConfig::CARRY_CONTEST_EXPONENT);
    return std::min(speed, DandoriConfig::BASE_MAX_CARRY_SPEED * rules.speedMultiplier);
}

DandoriCarryItem::CarryStep DandoriCarryItem::planCarry(
    double dt, const Vec2& p1Base, const Vec2& p2Base, double baseRadius,
    double timeTolerance) const {
    const int team = carryingTeam();
    if (team == 0) return {pos};

    const Vec2 target = team == 1 ? p1Base : p2Base;
    const Vec2 offset = target - pos;
    const double distance = std::hypot(offset.x, offset.y);
    const double remaining = distance - baseRadius;
    constexpr double rounding = DandoriConfig::SCORE_RADIUS_ROUNDING_TOLERANCE;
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

void DandoriCarryItem::applyPosition(const Vec2& position, bool trackMovement) {
    moved = trackMovement && (position.x != pos.x || position.y != pos.y);
    pos = position;
}

bool DandoriCarryItem::movedLastUpdate() const { return moved; }

void DandoriCarryItem::draw() const {
    if (rewardWorkers > 0) {
        const float radius = rules.requiredWorkers == DandoriConfig::SMALL.requiredWorkers ? 12 : DandoriConfig::ITEM_HALF_SIZE;
        al_draw_filled_circle(pos.x, pos.y, radius, al_map_rgb(145, 224, 124));
        al_draw_circle(pos.x, pos.y, radius, al_map_rgb(40, 72, 32), DandoriConfig::ITEM_OUTLINE_WIDTH);
        return;
    }

    ALLEGRO_COLOR fill;
    if (rules.requiredWorkers == DandoriConfig::SMALL.requiredWorkers) fill = al_map_rgb(235, 220, 170);
    else if (rules.requiredWorkers == DandoriConfig::MEDIUM.requiredWorkers) fill = al_map_rgb(180, 220, 235);
    else fill = al_map_rgb(220, 190, 235);

    constexpr double halfSize = DandoriConfig::ITEM_HALF_SIZE;
    al_draw_filled_rectangle(static_cast<float>(pos.x - halfSize), static_cast<float>(pos.y - halfSize),
                             static_cast<float>(pos.x + halfSize), static_cast<float>(pos.y + halfSize), fill);
    al_draw_rectangle(static_cast<float>(pos.x - halfSize), static_cast<float>(pos.y - halfSize),
                      static_cast<float>(pos.x + halfSize), static_cast<float>(pos.y + halfSize),
                      al_map_rgb(40, 40, 40), DandoriConfig::ITEM_OUTLINE_WIDTH);
}
