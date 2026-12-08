#include "games/fighting/FlutterSkill.h"

#include "games/fighting/PlatformCharacter.h"

using namespace FightingConfig;

FlutterSkill::FlutterSkill(PlatformCharacter& owner, double cooldownSeconds)
    : Skill(owner, cooldownSeconds, ""), fighter(owner) {}

void FlutterSkill::update(double dt) {
    Skill::update(dt);   // 先更新冷卻（父類別）
    if (fighter.isOnGround()) usedInAir = false;   // 落地 → 下次滯空又可以用
}

bool FlutterSkill::canActivate() const { return Skill::canActivate() && !usedInAir; }

bool FlutterSkill::activate() {
    // 往上飛，期間可以左右微調方向（steerable = true）
    fighter.startForcedMove(Vec2(0, -FLUTTER_SPEED), FLUTTER_TIME, true);
    usedInAir = true;
    startCooldown();
    return true;
}
