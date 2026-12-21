#include "games/crown/Dog.h"

#include "core/AudioManager.h"
#include "core/ResourceManager.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/CrownPlayer.h"
#include "utils/Random.h"

#include <allegro5/allegro.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

Dog::Dog(CrownGame& game, ResourceManager& resources, int index)
    : WanderingNpc(game, CrownConfig::DOG_SPEED, CrownConfig::DOG_FEET_W, CrownConfig::DOG_FEET_H),
      run(CrownConfig::DOG_ANIMATION_FPS),
      resources(resources) {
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
    // 腳印在狗消失後也要繼續淡出，所以每幀都更新
    for (DogFootprint& footprint : footprints) footprint.update(dt);
    while (!footprints.empty() && footprints.front().isDone()) footprints.pop_front();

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
    updateFootprints(dt, before);
    updateBark(dt);
}

void Dog::updateFootprints(double /*dt*/, const Vec2& before) {
    const Vec2 step = pos - before;
    const double moved = step.length();
    if (moved <= 0 || moved > CrownConfig::FOOTPRINT_SPACING * 4) return;   // 瞬間重生的位移不算走路
    walkedSinceFootprint += moved;
    if (walkedSinceFootprint < CrownConfig::FOOTPRINT_SPACING) return;
    walkedSinceFootprint = 0;

    // 左右腳交錯：往移動方向的垂直方向偏一點
    const Vec2 dir = step * (1.0 / moved);
    const Vec2 side(-dir.y, dir.x);
    leftFoot = !leftFoot;
    const double offset = leftFoot ? CrownConfig::FOOTPRINT_SIDE : -CrownConfig::FOOTPRINT_SIDE;
    footprints.emplace_back(pos + side * offset, std::atan2(dir.y, dir.x));
    if (static_cast<int>(footprints.size()) > CrownConfig::FOOTPRINT_MAX) footprints.pop_front();
}

void Dog::updateBark(double dt) {
    // 每 1.6～2.4 秒叫一聲，音量依「離最近玩家的距離」：音量 = (1 − 距離/700)²
    // 平方讓遠處幾乎聽不到、靠近才明顯變大，玩家可以聽聲辨位
    barkTimer -= dt;
    if (barkTimer > 0) return;
    barkTimer = game.random().real(CrownConfig::BARK_MIN_SECONDS, CrownConfig::BARK_MAX_SECONDS);
    const double d = std::min((game.player(1).position() - pos).length(), (game.player(2).position() - pos).length());
    const double closeness = std::max(0.0, 1.0 - d / CrownConfig::BARK_MAX_DIST);
    const double volume = closeness * closeness;
    if (volume >= CrownConfig::BARK_MIN_VOLUME) game.audio().playSfx(CrownConfig::SFX_DOG, volume);
}

void Dog::drawFootprints() const {
    ALLEGRO_BITMAP* image = resources.bitmap(CrownConfig::DOG_FOOTPRINT_IMAGE);
    for (const DogFootprint& footprint : footprints) footprint.draw(image);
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
    game.audio().playSfx(CrownConfig::SFX_DOG);   // 碰到時照舊叫一聲（最大音量）；平常的叫聲見 updateBark()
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
