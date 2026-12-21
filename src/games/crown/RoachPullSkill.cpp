#include "games/crown/RoachPullSkill.h"

#include "core/AudioManager.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>

RoachPullSkill::RoachPullSkill(CrownPlayer& owner, CrownGame& game)
    : Skill(owner, CrownConfig::ULT_COOLDOWN, CrownConfig::ROACH_ICON), player(owner), game(game) {}

bool RoachPullSkill::isActive() const { return state != State::Idle; }

bool RoachPullSkill::canActivate() const { return Skill::canActivate() && state == State::Idle; }

bool RoachPullSkill::activate() {
    state = State::Charging;
    chargeTimer = CrownConfig::ROACH_CHARGE_SECONDS;
    // 蓄力時自己加速（來源 "roach"，和加速技能分開計算）
    player.addEffect(StatusType::SpeedUp, CrownConfig::ROACH_CHARGE_SECONDS, CrownConfig::ROACH_CHARGE_SPEEDUP,
                     "roach");
    startCooldown();   // Roachy：按下就開始冷卻
    return true;
}

void RoachPullSkill::update(double dt) {
    Skill::update(dt);
    if (state == State::Charging) {
        chargeTimer -= dt;
        if (chargeTimer <= 0) finishCharge();
    } else if (state == State::Pulling) {
        updatePull(dt);
    }
}

void RoachPullSkill::finishCharge() {
    state = State::Idle;
    CrownPlayer& opponent = game.opponentOf(player);
    if ((opponent.position() - player.position()).length() > CrownConfig::ROACH_RADIUS) return;   // 圈外：沒事

    if (opponent.isHoldingShell()) {
        // 對手持殼：開始吸附，對手在吸附期間不能操作
        state = State::Pulling;
        stuckTimer = 0;
        opponent.setPulled(true);
    } else {
        opponent.stun(CrownConfig::ROACH_STUN_SECONDS);
    }
}

void RoachPullSkill::updatePull(double dt) {
    CrownPlayer& opponent = game.opponentOf(player);
    // 吸附途中殼已經不在對手身上（例如被別的方式搶走）→ 停止
    if (!opponent.isHoldingShell()) {
        stopPull();
        return;
    }

    const Vec2 toMe = player.position() - opponent.position();
    const double dist = toMe.length();
    if (dist < CrownConfig::ROACH_GRAB_RANGE) {
        // 吸到身邊，但 Roachy 自己暈眩中不能碰殼 → 原地等暈眩結束再搶
        if (!player.canTouchShell()) return;
        // 直接搶殼（不受原本的搶奪冷卻限制），對手暈眩 3 秒，重新開始搶奪冷卻
        stopPull();
        opponent.stun(CrownConfig::STEAL_STUN_SECONDS);
        game.shell().giveTo(player);
        game.shell().startStealCooldown();
        game.audio().playSfx(CrownConfig::SFX_HIT);
        return;
    }

    // 【新設計】用一般移動吸過來（會被牆擋），不會把對手拖進牆裡
    const double step = std::min(CrownConfig::ROACH_PULL_SPEED * dt, dist);
    const Vec2 before = opponent.position();
    opponent.pushBy(toMe.normalized() * step);
    const bool madeProgress = (opponent.position() - before).length() > step * 0.5;
    stuckTimer = madeProgress ? 0 : stuckTimer + dt;
    if (stuckTimer >= CrownConfig::ROACH_PULL_STUCK_SECONDS) stopPull();   // 卡住太久 → 放棄，不搶殼
}

void RoachPullSkill::stopPull() {
    state = State::Idle;
    game.opponentOf(player).setPulled(false);
}

void RoachPullSkill::onOwnerStunned() {
    // 組員 A 裁示：蓄力中被暈 → 中斷不發動；吸附中被暈 → 停止吸附、不搶殼
    if (state == State::Charging) {
        state = State::Idle;
        player.clearEffect(StatusType::SpeedUp, "roach");
    } else if (state == State::Pulling) {
        stopPull();
    }
}

void RoachPullSkill::draw() {
    if (state != State::Charging) return;
    // 黃色範圍圈：越接近發動越不透明
    const Vec2 center = player.position();
    const float progress = static_cast<float>(1.0 - chargeTimer / CrownConfig::ROACH_CHARGE_SECONDS);
    const float radius = static_cast<float>(CrownConfig::ROACH_RADIUS);
    al_draw_filled_circle(center.x, center.y, radius, al_premul_rgba(255, 230, 60, static_cast<int>(30 + 40 * progress)));
    al_draw_circle(center.x, center.y, radius, al_map_rgb(255, 220, 40), 4);
}
