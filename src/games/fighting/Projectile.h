#pragma once

#include "entities/GameObject.h"
#include "games/fighting/FightingConfig.h"
#include "utils/Rect.h"

class Character;
class FightingMap;

// 飛行道具：Bob 的筆、重筆箭，Student 丟的原文書
// 繼承 GameObject：和角色一樣有 update / draw
// 水平直線飛行；飛出畫面、撞到實心地面、或命中一次後消失（kill）
// 注意：pos 是「中心點」（角色的 pos 是腳底）
class Projectile : public GameObject {
public:
    Projectile(Character& owner, const AttackData& attack, const Vec2& center, int direction, double speed,
               ProjectileType type, const FightingMap& map);

    void update(double dt) override;
    void draw() override;

    Rect hitbox() const;
    const Character& owner() const;
    const AttackData& attack() const;
    int direction() const;   // 擊退方向＝飛行方向
    ProjectileType type() const;

private:
    Character& shooter;
    const AttackData& data;
    int dir;
    double speed;
    ProjectileType look;
    const FightingMap& map;
};
