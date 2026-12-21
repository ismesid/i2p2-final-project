#include "entities/Skill.h"

#include "entities/Character.h"

Skill::Skill(Character& owner, double cooldownSeconds, const std::string& iconPath)
    : owner(owner), cooldown(cooldownSeconds), icon(iconPath) {}

bool Skill::tryActivate() {
    if (!canActivate()) return false;
    return activate();
}

void Skill::update(double dt) { cooldown.update(dt); }

double Skill::cooldownRatio() const { return cooldown.ratio(); }
double Skill::cooldownRemaining() const { return cooldown.remaining(); }
void Skill::resetCooldown() { cooldown.reset(); }
const std::string& Skill::iconPath() const { return icon; }

bool Skill::canActivate() const { return cooldown.ready() && !owner.isStunned(); }

void Skill::startCooldown() { cooldown.start(); }
