#include "games/crown/DormSupervisor.h"

#include "core/AudioManager.h"
#include "core/ResourceManager.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "utils/Random.h"

#include <allegro5/allegro.h>

#include <cmath>
#include <cstdio>

namespace {
const char* DIR_NAMES[4] = {"up", "down", "left", "right"};
}

DormSupervisor::DormSupervisor(CrownGame& game, ResourceManager& resources)
    : WanderingNpc(game, CrownConfig::SUPERVISOR_SPEED, CrownConfig::SUPERVISOR_FEET_W,
                   CrownConfig::SUPERVISOR_FEET_H) {
    // 4 方向 × 4 格走路圖（和玩家相同的檔名規則）
    for (int d = 0; d < 4; ++d) {
        walk[d] = Animation(CrownConfig::SUPERVISOR_ANIMATION_FPS);
        for (int f = 0; f < CrownConfig::SUPERVISOR_FRAME_COUNT; ++f) {
            char path[96];
            std::snprintf(path, sizeof(path), CrownConfig::SUPERVISOR_FRAME_FORMAT, DIR_NAMES[d], f);
            walk[d].addFrame(resources.bitmap(path));
        }
    }
}

void DormSupervisor::placeAt(const Vec2& feet) {
    pos = feet;
    setRandomDirection();
    wanderTimer = 0;   // 下一幀重新決定方向
}

void DormSupervisor::update(double dt) {
    // 三個計時器都只往下數
    if (wallPause > 0) wallPause -= dt;
    if (touchCooldown > 0) touchCooldown -= dt;
    for (double& timer : ignoreTimers) {
        if (timer > 0) timer -= dt;
    }
    WanderingNpc::update(dt);   // think() → 走一步 → 撞牆就 onBlocked()
    updateFacing();
    walk[dirIndex].update(dt);
}

void DormSupervisor::think(double dt) {
    // 1. 有可以追的人（而且不是剛撞牆）→ 方向直接指向他
    if (wallPause <= 0) {
        if (CrownPlayer* target = findTarget()) {
            const Vec2 toTarget = target->position() - pos;
            if (toTarget.length() > 0) direction = toTarget.normalized();
            return;
        }
    }
    // 2. 沒有目標 → 隨機遊走，每 3 ×（0.5～1.5）秒換一次方向
    wanderTimer -= dt;
    if (wanderTimer <= 0) {
        setRandomDirection();
        wanderTimer = CrownConfig::SUPERVISOR_WANDER_SECONDS * game.random().real(0.5, 1.5);
    }
}

CrownPlayer* DormSupervisor::findTarget() {
    const Rect& area = game.map().supervisorArea();
    CrownPlayer* best = nullptr;
    double bestDistance = 0;
    for (int index = 1; index <= 2; ++index) {
        CrownPlayer& player = game.player(index);
        if (ignoreTimers[index - 1] > 0) continue;                                     // 忽略名單
        if (!area.contains(player.position().x, player.position().y)) continue;       // 不在活動範圍（左上農地）
        const double d = (player.position() - pos).length();
        if (!best || d < bestDistance) {
            best = &player;
            bestDistance = d;
        }
    }
    return best;
}

void DormSupervisor::onBlocked() {
    // 撞牆或走到範圍邊界：換一個能走的方向，1 秒內不追人（同舊作 wallCooldown，避免一直撞同一面牆）
    chooseFreeDirection();
    wallPause = CrownConfig::SUPERVISOR_WALL_PAUSE;
    wanderTimer = CrownConfig::SUPERVISOR_WANDER_SECONDS;
}

bool DormSupervisor::canStandAt(const Vec2& feet) const {
    return WanderingNpc::canStandAt(feet) && game.map().supervisorArea().contains(feet.x, feet.y);
}

bool DormSupervisor::canTouch(const CrownPlayer& player) const {
    return touchCooldown <= 0 && ignoreTimers[player.playerIndex() - 1] <= 0;
}

void DormSupervisor::onTouchPlayer(CrownPlayer& player) {
    // 暈眩 2 秒，但殼不會掉（和搶奪不同）
    player.stun(CrownConfig::SUPERVISOR_STUN_SECONDS);
    game.audio().playSfx(CrownConfig::SFX_HIT);
    touchCooldown = CrownConfig::SUPERVISOR_TOUCH_COOLDOWN;
    ignoreTimers[player.playerIndex() - 1] = CrownConfig::SUPERVISOR_IGNORE_SECONDS;
}

void DormSupervisor::updateFacing() {
    // 水平分量較大就是左右，否則上下（和玩家動畫同規則）
    if (std::abs(direction.x) > std::abs(direction.y)) {
        dirIndex = direction.x > 0 ? DIR_RIGHT : DIR_LEFT;
    } else {
        dirIndex = direction.y > 0 ? DIR_DOWN : DIR_UP;
    }
}

void DormSupervisor::draw() {
    ALLEGRO_BITMAP* frame = walk[dirIndex].currentFrame();
    if (!frame) return;
    // 圖片底部對齊腳底
    const float w = static_cast<float>(al_get_bitmap_width(frame));
    const float h = static_cast<float>(al_get_bitmap_height(frame));
    al_draw_bitmap(frame, static_cast<float>(pos.x) - w / 2, static_cast<float>(pos.y) - h, 0);
}
