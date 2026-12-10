#pragma once

#include "entities/GameObject.h"

struct ALLEGRO_BITMAP;

// 一顆水花水滴（計畫 008）：玩家在水坑裡走動時，CrownGame 一次生幾顆。
// 往上噴出後受重力往下掉，越接近壽命終點越小越透明，壽命到就 kill()。
// ownerIndex 是踩水的玩家（1、2）：Bob 隱形時對手那側不畫，避免水花暴露位置。
class SplashParticle : public GameObject {
public:
    SplashParticle(ALLEGRO_BITMAP* image, const Vec2& start, const Vec2& velocity, double life, int ownerIndex);

    void update(double dt) override;
    void draw() override;
    int ownerIndex() const;

private:
    ALLEGRO_BITMAP* image;
    Vec2 velocity;
    double life;       // 總壽命（秒）
    double age = 0;
    int owner;
};
