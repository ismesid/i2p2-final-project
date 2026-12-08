#include "games/crown/CrownPlayer.h"

#include "games/crown/CrownConfig.h"

#include <array>

namespace {
const std::array<Vec2, 8> UNSTUCK_DIRECTIONS = {
    Vec2(1, 0), Vec2(-1, 0), Vec2(0, -1), Vec2(0, 1),
    Vec2(1, -1).normalized(), Vec2(-1, -1).normalized(),
    Vec2(1, 1).normalized(), Vec2(-1, 1).normalized()
};
}

CrownPlayer::CrownPlayer(int playerIndex, CharacterId id, InputManager& input, ResourceManager& resources,
                         TopDownWorld& world, const Vec2& spawn)
    : TopDownCharacter(playerIndex, id, input, resources, world), spawn(spawn) {
    setPosition(spawn);
}

void CrownPlayer::resolveStuck() {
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
