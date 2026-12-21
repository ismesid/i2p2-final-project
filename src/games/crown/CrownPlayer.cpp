#include "games/crown/CrownPlayer.h"

#include "core/AudioManager.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "games/crown/BobStealthSkill.h"
#include "games/crown/BoostSkill.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/MysteryDashSkill.h"
#include "games/crown/RoachPullSkill.h"
#include "games/crown/WoodWallSkill.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

namespace {
// 推出時的檢查順序固定：右、左、上、下，再來四個斜向；同一個距離先找到的方向就用它
const std::array<Vec2, 8> UNSTUCK_DIRECTIONS = {
    Vec2(1, 0), Vec2(-1, 0), Vec2(0, -1), Vec2(0, 1),
    Vec2(1, -1).normalized(), Vec2(-1, -1).normalized(),
    Vec2(1, 1).normalized(), Vec2(-1, 1).normalized()
};
}

CrownPlayer::CrownPlayer(int playerIndex, CharacterId id, InputManager& input, ResourceManager& resources,
                         CrownGame& game, const Vec2& spawn)
    : TopDownCharacter(playerIndex, id, input, resources, game), game(game), spawn(spawn) {
    setPosition(spawn);

    // 技能欄：slot 0 = 共通加速；slot 1 = 依角色的大招。
    // 這是整個遊戲裡唯一依角色分支的地方，之後一律透過 Skill* 呼叫（多型）。
    setSkill(BOOST_SLOT, std::make_unique<BoostSkill>(*this));
    switch (id) {
    case CharacterId::Student:
        setSkill(ULT_SLOT, std::make_unique<WoodWallSkill>(*this, game));
        break;
    case CharacterId::Roachy:
        setSkill(ULT_SLOT, std::make_unique<RoachPullSkill>(*this, game));
        break;
    case CharacterId::Bob:
        setSkill(ULT_SLOT, std::make_unique<BobStealthSkill>(*this, game));
        break;
    case CharacterId::Mystery:
        setSkill(ULT_SLOT, std::make_unique<MysteryDashSkill>(*this, game));
        break;
    }
}

void CrownPlayer::update(double dt) {
    Character::update(dt);   // 暈眩、狀態效果、技能 → updateControl()
    updateGhosts(dt);
    if (tauntTimer > 0) tauntTimer -= dt;
    if (tauntCooldown > 0) tauntCooldown -= dt;
}

void CrownPlayer::clearCooldownsForDemo() {
    for (int slot = 0; slot < SKILL_SLOTS; ++slot) {
        if (Skill* s = skill(slot)) s->resetCooldown();
    }
    tauntCooldown = 0;
}

void CrownPlayer::updateControl(double dt) {
    TopDownCharacter::updateControl(dt);   // 方向鍵移動與動畫
    if (pulled) return;   // 被 Roachy 吸附中完全不能操作（連技能鍵也無效）
    updateFootsteps(dt);
    updateSplash(dt);

    // 技能鍵：P1 F／G、P2 ,／.；能不能用（冷卻、暈眩）由 Skill::tryActivate() 判斷
    if (input.wasPressed(playerIndex(), Action::Action1) && skill(BOOST_SLOT)->tryActivate()) {
        game.audio().playSfx(CrownConfig::SFX_BOOST);
    }
    if (input.wasPressed(playerIndex(), Action::Action2) && skill(ULT_SLOT)->tryActivate()) {
        showUltPose(CrownConfig::ULT_POSE_SECONDS);   // 大招發動：換成大招姿勢
    }

    // 嘲諷（H／/）：頭上冒出表情 + 笑聲，冷卻 2 秒；純裝飾，不影響遊戲
    if (input.wasPressed(playerIndex(), Action::Action3) && tauntCooldown <= 0) {
        tauntTimer = CrownConfig::TAUNT_SECONDS;
        tauntCooldown = CrownConfig::TAUNT_COOLDOWN;
        game.audio().playSfx(CrownConfig::SFX_LAUGH);
    }
}

bool CrownPlayer::isInPuddle() const {
    // 腳底往上 5 px 為中心的 40×8 小框（同舊作）：只有腳真的踩進去才算，身體擦過水坑邊緣不算
    return game.map().inPuddle(Rect(pos.x - 20, pos.y - 9, 40, 8));
}

void CrownPlayer::updateSplash(double dt) {
    if (!isMoving() || !isInPuddle()) {
        splashTimer = 0;   // 下次一踏進水坑（或在水裡重新起步）馬上濺
        return;
    }
    splashTimer -= dt;
    if (splashTimer <= 0) {
        game.addSplash(pos, *this);
        splashTimer = CrownConfig::SPLASH_INTERVAL;
    }
}

void CrownPlayer::updateFootsteps(double dt) {
    if (!isMoving()) {
        footstepTimer = 0;   // 停下來再走，第一步馬上有聲音
        return;
    }
    footstepTimer -= dt;
    if (footstepTimer <= 0) {
        game.audio().playSfx(CrownConfig::SFX_FOOTSTEP, CrownConfig::FOOTSTEP_GAIN);
        footstepTimer = CrownConfig::FOOTSTEP_INTERVAL;
    }
}

void CrownPlayer::updateGhosts(double dt) {
    for (Ghost& ghost : ghosts) ghost.age += dt;
    ghosts.erase(std::remove_if(ghosts.begin(), ghosts.end(),
                                [](const Ghost& g) { return g.age >= CrownConfig::GHOST_SECONDS; }),
                 ghosts.end());

    // 加速技能使用中、而且有在移動 → 每 0.05 秒在目前位置留一個殘影
    if (!skill(BOOST_SLOT)->isActive() || !isMoving()) return;
    ghostTimer -= dt;
    if (ghostTimer <= 0) {
        ghosts.push_back(Ghost{position(), currentFrame(), 0});
        ghostTimer = CrownConfig::GHOST_INTERVAL;
    }
}

void CrownPlayer::draw() {
    const float a = static_cast<float>(alphaValue());   // Bob 隱形時己方畫面是半透明

    // 1. 加速殘影：越舊越淡，帶一點藍色
    for (const Ghost& ghost : ghosts) {
        if (!ghost.frame) continue;
        const float k = static_cast<float>(CrownConfig::GHOST_ALPHA * (1.0 - ghost.age / CrownConfig::GHOST_SECONDS)) * a;
        const float srcW = static_cast<float>(al_get_bitmap_width(ghost.frame));
        const float srcH = static_cast<float>(al_get_bitmap_height(ghost.frame));
        const float w = srcW * static_cast<float>(drawScale());   // 殘影和本體一樣大
        const float h = srcH * static_cast<float>(drawScale());
        al_draw_tinted_scaled_bitmap(ghost.frame, al_map_rgba_f(0.5f * k, 0.8f * k, k, k), 0, 0, srcW, srcH,
                                     static_cast<float>(ghost.feet.x) - w / 2, static_cast<float>(ghost.feet.y) - h, w,
                                     h, 0);
    }

    // 2. 角色本體（含抱著的殼、暈眩漩渦）
    TopDownCharacter::draw();
    const float headTop = static_cast<float>(headTopY());

    // 3. 嘲諷表情：畫在頭的右上方，不和暈眩漩渦疊在一起
    if (tauntTimer > 0) drawTaunt(headTop);
}

void CrownPlayer::drawTaunt(float headTop) {
    ALLEGRO_BITMAP* emote = resources.bitmap(CrownConfig::TAUNT_IMAGE);
    const float size = static_cast<float>(CrownConfig::TAUNT_SIZE);
    const float a = static_cast<float>(alphaValue());
    // 剛出現時從小彈到正常大小（前 0.15 秒）
    const double shown = CrownConfig::TAUNT_SECONDS - tauntTimer;
    const float pop = static_cast<float>(std::min(shown / 0.15, 1.0));
    UiDraw::fitImage(emote, static_cast<float>(pos.x) + 48, headTop + 10, size * pop, size * pop,
                     al_map_rgba_f(a, a, a, a));
}

bool CrownPlayer::canMoveByInput() const {
    return TopDownCharacter::canMoveByInput() && !pulled && !skillMoving;
}

void CrownPlayer::resolveStuck() {
    // Mystery 回程中會穿牆，這時不能推出，否則每幀被推回去、永遠回不到原點（同舊作 isReturning）
    if (passingThroughWalls) return;
    if (!world.isBlocked(feetRect(), *this)) return;

    // 先查離現在最近的一圈，測到能容納完整腳底框的位置就移過去。
    for (int distance = CrownConfig::UNSTUCK_STEP; distance <= CrownConfig::UNSTUCK_DISTANCE;
         distance += CrownConfig::UNSTUCK_STEP) {
        for (const Vec2& direction : UNSTUCK_DIRECTIONS) {
            const Vec2 candidate = position() + direction * distance;
            if (!world.isBlocked(feetRectAt(candidate), *this)) {
                setPosition(candidate);
                return;
            }
        }
    }

    // 除錯若把人放到屋頂太遠的地方，以可站的出生點恢復。
    if (!world.isBlocked(feetRectAt(spawn), *this)) setPosition(spawn);
}

bool CrownPlayer::canStandAt(const Vec2& feet) const { return !world.isBlocked(feetRectAt(feet), *this); }

bool CrownPlayer::tryStep(const Vec2& delta) {
    const Vec2 target = position() + delta;
    if (!canStandAt(target)) return false;
    setPosition(target);
    return true;
}

void CrownPlayer::pushBy(const Vec2& delta) { moveBy(delta); }
void CrownPlayer::setPulled(bool value) { pulled = value; }
void CrownPlayer::setSkillMoving(bool value) { skillMoving = value; }
void CrownPlayer::setPassingThroughWalls(bool value) { passingThroughWalls = value; }
bool CrownPlayer::isPassingThroughWalls() const { return passingThroughWalls; }

bool CrownPlayer::isInHiddenPhase() const {
    const double remaining = effectRemaining(StatusType::Invisible);
    if (remaining <= 0) return false;
    // 從發動起算第幾個 0.5 秒：第 0、2、4… 段隱形，第 1、3、5… 段現形（舊作從隱形開始）
    const double elapsed = CrownConfig::BOB_SKILL_SECONDS - remaining;
    const int segment = static_cast<int>(std::floor(elapsed / CrownConfig::BOB_BLINK_SECONDS));
    return segment % 2 == 0;
}

void CrownPlayer::setHoldingShell(bool holding) {
    holdingShell = holding;
    setCarrying(holding);   // 換成抱殼的走路動畫（計畫 013 M3）
}
bool CrownPlayer::isHoldingShell() const { return holdingShell; }

double CrownPlayer::holdTime() const { return heldSeconds; }
void CrownPlayer::addHoldTime(double seconds) { heldSeconds += seconds; }
void CrownPlayer::setHoldTime(double seconds) { heldSeconds = seconds; }

bool CrownPlayer::canTouchShell() const { return !isStunned(); }

double CrownPlayer::speedMultiplier() const {
    const double speedUp = effectProduct(StatusType::SpeedUp);
    if (holdingShell) {
        // 持殼：變慢 15%，而且略過來源為 "item" 的減速（舊作的平衡設計）；也不受水坑減速
        return speedUp * CrownConfig::HOLDER_SPEED / effectProduct(StatusType::SlowDown, "item");
    }
    // 水坑是「踩在裡面」的狀態，不是有時間的效果，所以直接在這裡乘，不放進狀態效果清單
    const double puddle = isInPuddle() ? CrownConfig::PUDDLE_SLOW : 1.0;
    return speedUp / effectProduct(StatusType::SlowDown) * puddle;
}

