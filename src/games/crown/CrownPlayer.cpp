#include "games/crown/CrownPlayer.h"

#include "core/InputManager.h"
#include "games/crown/BobStealthSkill.h"
#include "games/crown/BoostSkill.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/MysteryDashSkill.h"
#include "games/crown/RoachPullSkill.h"
#include "games/crown/WoodWallSkill.h"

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
    : TopDownCharacter(playerIndex, id, input, resources, game), spawn(spawn) {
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
        setSkill(ULT_SLOT, std::make_unique<BobStealthSkill>(*this));
        break;
    case CharacterId::Mystery:
        setSkill(ULT_SLOT, std::make_unique<MysteryDashSkill>(*this));
        break;
    }
}

void CrownPlayer::updateControl(double dt) {
    TopDownCharacter::updateControl(dt);   // 方向鍵移動與動畫
    if (pulled) return;   // 被 Roachy 吸附中完全不能操作（連技能鍵也無效）

    // 技能鍵：P1 F／G、P2 ,／.；能不能用（冷卻、暈眩）由 Skill::tryActivate() 判斷
    if (input.wasPressed(playerIndex(), Action::Action1)) skill(BOOST_SLOT)->tryActivate();
    if (input.wasPressed(playerIndex(), Action::Action2) && skill(ULT_SLOT)->tryActivate()) {
        showUltPose(CrownConfig::ULT_POSE_SECONDS);   // 大招發動：換成大招姿勢
    }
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

void CrownPlayer::setHoldingShell(bool holding) { holdingShell = holding; }
bool CrownPlayer::isHoldingShell() const { return holdingShell; }

double CrownPlayer::holdTime() const { return heldSeconds; }
void CrownPlayer::addHoldTime(double seconds) { heldSeconds += seconds; }
void CrownPlayer::setHoldTime(double seconds) { heldSeconds = seconds; }

bool CrownPlayer::canTouchShell() const { return !isStunned(); }

double CrownPlayer::speedMultiplier() const {
    const double speedUp = effectProduct(StatusType::SpeedUp);
    if (holdingShell) {
        // 持殼：變慢 15%，而且略過來源為 "item" 的減速（舊作的平衡設計）
        return speedUp * CrownConfig::HOLDER_SPEED / effectProduct(StatusType::SlowDown, "item");
    }
    return speedUp / effectProduct(StatusType::SlowDown);
}

double CrownPlayer::headDecorationHeight() const {
    if (!holdingShell) return 0;
    // 頭上的殼高度加上間隔，P1／P2 標記就畫在殼的上面
    return CrownConfig::SHELL_HEAD_H + CrownConfig::SHELL_HEAD_GAP;
}
