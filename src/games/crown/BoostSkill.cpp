#include "games/crown/BoostSkill.h"

#include "entities/Character.h"
#include "games/crown/CrownConfig.h"

BoostSkill::BoostSkill(Character& owner)
    : Skill(owner, CrownConfig::BOOST_COOLDOWN, CrownConfig::BOOST_ICON) {}

void BoostSkill::update(double dt) {
    Skill::update(dt);
    if (activeTimer > 0) activeTimer -= dt;
}

bool BoostSkill::isActive() const { return activeTimer > 0; }

bool BoostSkill::activate() {
    owner.addEffect(StatusType::SpeedUp, CrownConfig::BOOST_SECONDS, CrownConfig::BOOST_MULTIPLIER, "boost");
    activeTimer = CrownConfig::BOOST_SECONDS;
    startCooldown();   // 加速：按下就開始冷卻
    return true;
}
