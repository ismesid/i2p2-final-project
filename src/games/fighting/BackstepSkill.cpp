#include "games/fighting/BackstepSkill.h"

#include "games/fighting/PlatformCharacter.h"

using namespace FightingConfig;

BackstepSkill::BackstepSkill(PlatformCharacter& owner, double cooldownSeconds)
    : Skill(owner, cooldownSeconds, ""), fighter(owner) {}

bool BackstepSkill::activate() {
    // 速度 = 距離 ÷ 時間，方向 = 面向的反方向（面向不變，仍然看著對手）
    double speed = BACKSTEP_DIST / BACKSTEP_TIME;
    fighter.startForcedMove(Vec2(-fighter.facingSign() * speed, 0), BACKSTEP_TIME);
    startCooldown();
    return true;
}
