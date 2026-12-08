#include "games/crown/BobStealthSkill.h"

#include "games/crown/CrownConfig.h"
#include "games/crown/CrownPlayer.h"

BobStealthSkill::BobStealthSkill(CrownPlayer& owner)
    : Skill(owner, CrownConfig::ULT_COOLDOWN, CrownConfig::BOB_ICON), player(owner) {}

bool BobStealthSkill::isActive() const { return skillTimer > 0; }

bool BobStealthSkill::activate() {
    // 技能進行中再按 → 瞬移
    if (skillTimer > 0) {
        if (teleportsLeft <= 0) return false;   // 第三次無效
        return teleport();
    }

    skillTimer = CrownConfig::BOB_SKILL_SECONDS;
    teleportsLeft = CrownConfig::BOB_MAX_TELEPORTS;
    player.addEffect(StatusType::Invisible, CrownConfig::BOB_SKILL_SECONDS, 1, "bob");
    return true;
}

void BobStealthSkill::update(double dt) {
    Skill::update(dt);
    if (skillTimer <= 0) return;
    skillTimer -= dt;
    if (skillTimer <= 0) {
        skillTimer = 0;
        teleportsLeft = 0;
        player.clearEffect(StatusType::Invisible, "bob");
        startCooldown();   // Bob：技能結束才開始冷卻
    }
}

bool BobStealthSkill::teleport() {
    // 【新設計】不瞬移進牆：目標點被擋就每次縮短 10 px，直到找到可站的點
    const Vec2 dir = player.facing();
    for (double d = CrownConfig::BOB_TELEPORT_DISTANCE; d > 0; d -= CrownConfig::BOB_TELEPORT_SHRINK) {
        const Vec2 target = player.position() + dir * d;
        if (player.canStandAt(target)) {
            player.setPosition(target);
            teleportsLeft--;
            return true;
        }
    }
    return false;   // 前方完全被擋：這次不消耗
}

void BobStealthSkill::onOwnerStunned() {
    // 被暈眩立刻現形；技能計時與剩餘瞬移次數保留（同舊作）
    player.clearEffect(StatusType::Invisible, "bob");
}
