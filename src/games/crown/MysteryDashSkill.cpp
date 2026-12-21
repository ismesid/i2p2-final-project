#include "games/crown/MysteryDashSkill.h"

#include "core/AudioManager.h"
#include "core/ResourceManager.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/CrownPlayer.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

MysteryDashSkill::MysteryDashSkill(CrownPlayer& owner, CrownGame& game)
    : Skill(owner, CrownConfig::ULT_COOLDOWN, CrownConfig::DASH_ICON), player(owner), game(game) {}

bool MysteryDashSkill::isActive() const { return state != State::Idle; }

bool MysteryDashSkill::activate() {
    switch (state) {
    case State::Idle:
        // 開始衝刺：記下原點
        origin = player.position();
        dashDir = player.facing();
        dashTimer = 0;
        state = State::Dashing;
        player.setSkillMoving(true);   // 衝刺中不能用方向鍵
        game.addEffectSprite(origin, CrownGame::DASH_GLOW, &player);
        return true;
    case State::Marked:
        // 標記期間再按 → 開始回程，冷卻從這裡開始
        state = State::Returning;
        player.setSkillMoving(true);
        player.setPassingThroughWalls(true);   // 回程穿牆，這段期間不做卡牆保險
        game.audio().playSfx(CrownConfig::SFX_TELEPORT);
        startCooldown();
        return true;
    case State::Dashing:
    case State::Returning:
        return false;   // 衝刺中、回程中再按無效（同舊作）
    }
    return false;
}

void MysteryDashSkill::update(double dt) {
    Skill::update(dt);
    pulseTimer += dt;
    switch (state) {
    case State::Dashing:
        updateDash(dt);
        break;
    case State::Marked:
        markTimer -= dt;
        if (markTimer <= 0) {
            // 5 秒內沒按：標記消失、人留在原地，冷卻從這裡開始
            clearMark();
            startCooldown();
        }
        break;
    case State::Returning:
        updateReturn(dt);
        break;
    case State::Idle:
        break;
    }
}

void MysteryDashSkill::updateDash(double dt) {
    dashTimer += dt;
    const double t = std::min(dashTimer / CrownConfig::DASH_SECONDS, 1.0);
    // 【新設計】速度曲線 sin(πt)：慢 → 快 → 慢；乘上 π/2 讓 0.5 秒的總位移剛好 300 px
    const double speed = std::sin(ALLEGRO_PI * t) * (CrownConfig::DASH_DISTANCE / CrownConfig::DASH_SECONDS) * (ALLEGRO_PI / 2);
    double remaining = speed * dt;

    // 每 8 px 檢查一次牆，撞到就停（避免一次跳太遠穿牆）
    while (remaining > 0) {
        const double step = std::min(remaining, CrownConfig::DASH_CHECK_STEP);
        if (!player.tryStep(dashDir * step)) {
            endDash();
            return;
        }
        remaining -= step;
    }
    if (dashTimer >= CrownConfig::DASH_SECONDS) endDash();
}

void MysteryDashSkill::endDash() {
    // 【新設計】不論跑完、撞牆或被暈，標記都照常倒數 5 秒（舊作撞牆／被暈時標記不倒數，冷卻永遠不開始）
    state = State::Marked;
    markTimer = CrownConfig::DASH_MARK_SECONDS;
    player.setSkillMoving(false);
}

void MysteryDashSkill::updateReturn(double dt) {
    const Vec2 toOrigin = origin - player.position();
    const double dist = toOrigin.length();
    if (dist < CrownConfig::DASH_ARRIVE_DISTANCE) {
        player.setPosition(origin);
        game.addEffectSprite(origin, CrownGame::DASH_GLOW, &player);
        clearMark();
        return;
    }
    // 最後 50 px 減速（sin 曲線），其餘以 1500 px/s 直線前進；直接改位置，所以會穿牆
    double factor = 1.0;
    if (dist < CrownConfig::DASH_RETURN_SLOW_ZONE) factor = std::sin(dist / CrownConfig::DASH_RETURN_SLOW_ZONE * ALLEGRO_PI / 2);
    const double move = std::min(factor * CrownConfig::DASH_RETURN_SPEED * dt, dist);
    player.setPosition(player.position() + toOrigin.normalized() * move);
}

void MysteryDashSkill::clearMark() {
    state = State::Idle;
    markTimer = 0;
    player.setSkillMoving(false);
    player.setPassingThroughWalls(false);
}

void MysteryDashSkill::onOwnerStunned() {
    // 衝刺中被暈：停在當下位置，標記保留並開始倒數
    if (state == State::Dashing) endDash();
    // 【新設計】回程中被暈：不中斷（中途停下會卡在牆裡），暈眩時間抵達後照常生效
}

void MysteryDashSkill::draw() {
    if (state != State::Marked && state != State::Returning && state != State::Dashing) return;
    // 原點標記：地上的紫色圈 + 叉叉。存在多久由技能決定（最多 5 秒、回程抵達就消失），
    // 所以由技能自己畫；一次性的「衝刺起點光」才交給 EffectSprite
    // 計畫 013：改成「平貼在地上的問號」圖，只換外觀；可見性（兩邊都看得到）和繪製順序都不變
    const float x = static_cast<float>(origin.x);
    const float y = static_cast<float>(origin.y) - 6;
    const float pulse = 1.0f + 0.05f * static_cast<float>(std::sin(pulseTimer * 5));   // 縮放 0.95～1.05
    // 底下一層紫光（加法混色，看起來會發光）
    int op, src, dst;
    al_get_blender(&op, &src, &dst);
    al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ONE);
    const float glow = 0.25f + 0.15f * static_cast<float>(std::sin(pulseTimer * 5));
    al_draw_filled_ellipse(x, y, MARK_W * 0.55f * pulse, MARK_W * 0.27f * pulse, al_map_rgba_f(0.5f * glow, 0.2f * glow, 0.9f * glow, 0));
    al_set_blender(op, src, dst);

    ALLEGRO_BITMAP* mark = game.resources().bitmap(CrownConfig::MYSTERY_MARK_IMAGE);
    const float srcW = static_cast<float>(al_get_bitmap_width(mark));
    const float srcH = static_cast<float>(al_get_bitmap_height(mark));
    const float w = MARK_W * pulse;
    const float h = w * srcH / srcW;
    al_draw_scaled_bitmap(mark, 0, 0, srcW, srcH, x - w / 2, y - h / 2, w, h, 0);
}
