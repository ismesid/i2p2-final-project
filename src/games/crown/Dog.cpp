#include "games/crown/Dog.h"

#include "core/AudioManager.h"
#include "core/ResourceManager.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"

#include <allegro5/allegro.h>

#include <cstdio>

Dog::Dog(CrownGame& game, ResourceManager& resources, int index)
    : WanderingNpc(game, CrownConfig::DOG_SPEED, CrownConfig::DOG_FEET_W, CrownConfig::DOG_FEET_H),
      run(CrownConfig::DOG_ANIMATION_FPS) {
    const char* format = (index == 0) ? CrownConfig::DOG1_FRAME_FORMAT : CrownConfig::DOG2_FRAME_FORMAT;
    for (int f = 0; f < CrownConfig::DOG_FRAME_COUNT; ++f) {
        char path[96];
        std::snprintf(path, sizeof(path), format, f);
        run.addFrame(resources.bitmap(path));
    }
}

bool Dog::isPresent() const { return present; }
bool Dog::hasAppeared() const { return appearedOnce; }

void Dog::appearAt(const Vec2& feet) {
    pos = feet;
    present = true;
    appearedOnce = true;
    respawnTimer = 0;
    stuckCount = 0;
    turnTimer = CrownConfig::DOG_TURN_SECONDS;
    setRandomDirection();
}

void Dog::update(double dt) {
    if (!present) {
        // 消失中：倒數完在地圖邊緣重生（首次出現前 respawnTimer = 0，由 CrownGame 安排）
        if (respawnTimer > 0) {
            respawnTimer -= dt;
            if (respawnTimer <= 0) appearAt(game.randomDogSpot());
        }
        return;
    }
    const Vec2 before = pos;
    WanderingNpc::update(dt);
    if ((pos - before).length() > 0) stuckCount = 0;   // 有走動就不算「連續」卡住
    run.update(dt);
}

void Dog::think(double dt) {
    // 每 10 秒隨機換方向
    turnTimer -= dt;
    if (turnTimer <= 0) {
        setRandomDirection();
        turnTimer = CrownConfig::DOG_TURN_SECONDS;
    }
}

void Dog::onBlocked() {
    // 撞牆：找新方向；連續卡住 4 次就直接在邊緣重生，避免狗卡死在角落
    chooseFreeDirection();
    stuckCount++;
    if (stuckCount >= CrownConfig::DOG_STUCK_LIMIT) appearAt(game.randomDogSpot());
}

void Dog::onTouchPlayer(CrownPlayer& /*player*/) {
    // 碰到玩家：在附近掉一個道具箱，自己消失 5 秒
    game.spawnItemNear(pos);
    game.audio().playSfx(CrownConfig::SFX_DOG);   // 【新設計】舊作依距離循環的狗叫，簡化成碰到時叫一聲
    present = false;
    respawnTimer = CrownConfig::DOG_RESPAWN_SECONDS;
}

void Dog::draw() {
    if (!present) return;
    ALLEGRO_BITMAP* frame = run.currentFrame();
    if (!frame) return;
    // 圖片底部對齊腳底；原圖面向右，往左走時水平翻轉
    const float w = static_cast<float>(al_get_bitmap_width(frame));
    const float h = static_cast<float>(al_get_bitmap_height(frame));
    const int flags = (direction.x < 0) ? ALLEGRO_FLIP_HORIZONTAL : 0;
    al_draw_bitmap(frame, static_cast<float>(pos.x) - w / 2, static_cast<float>(pos.y) - h, flags);
}
