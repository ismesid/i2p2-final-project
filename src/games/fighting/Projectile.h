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

    // 大招的重筆箭：射出前對手沒在格擋 → 這支箭不能被格擋（計畫 011）
    // 旗標跟著這支箭走，箭消失就沒了，不需要另外清除
    void setPierceGuard(bool pierce);
    bool piercesGuard() const;

private:
    double maxRange() const;   // 依種類回傳射程上限
    bool pierceGuard = false;
    double traveled = 0;       // 已經飛了多遠（px）
    Character& shooter;
    const AttackData& data;
    int dir;
    double speed;
    ProjectileType look;
    const FightingMap& map;
};
