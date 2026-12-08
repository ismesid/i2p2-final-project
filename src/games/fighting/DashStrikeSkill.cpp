#include "games/fighting/DashStrikeSkill.h"

#include "games/fighting/PlatformCharacter.h"

using namespace FightingConfig;

DashStrikeSkill::DashStrikeSkill(PlatformCharacter& owner, double cooldownSeconds)
    : Skill(owner, cooldownSeconds, ""), fighter(owner) {}

bool DashStrikeSkill::activate() {
    // 兩件事一起開始：強制往前移動＋衝刺期間身前有判定框
    fighter.startForcedMove(Vec2(fighter.facingSign() * DASH_SPEED, 0), DASH_TIME);
    fighter.startDashAttack(DASH_STRIKE, DASH_TIME);
    startCooldown();
    return true;
}
