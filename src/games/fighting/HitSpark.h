#pragma once

#include "entities/GameObject.h"

#include <allegro5/allegro.h>

#include <vector>

class ResourceManager;

// 命中火花：在命中點播一次短動畫，播完自己 kill()（格擋改用 BlockBurst，計畫 011）
// 繼承 GameObject：和角色、飛行道具一樣有 update / draw，由 FightingGame 統一管理
class HitSpark : public GameObject {
public:
    // big = 重攻擊（畫大一點）
    HitSpark(ResourceManager& res, const Vec2& where, bool big);

    void update(double dt) override;
    void draw() override;

private:
    std::vector<ALLEGRO_BITMAP*> frames;
    double timer = 0;
    double duration;
    double scale;
};
