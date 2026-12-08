#pragma once

#include "games/fighting/FightingConfig.h"
#include "utils/Vec2.h"

class Character;

// 「能生出飛行道具的東西」（純介面）
// 角色和技能只認得這個介面，不需要知道 FightingGame 的其他細節 → 降低耦合
// FightingGame 實作它：把飛行道具放進自己的清單、每幀更新與判定命中
class ProjectileSpawner {
public:
    virtual ~ProjectileSpawner() = default;

    // center = 飛行道具中心；direction = +1 往右、-1 往左
    virtual void spawnProjectile(Character& owner, const AttackData& attack, const Vec2& center, int direction,
                                 double speed, ProjectileType type) = 0;
    // 這個角色在場上還有幾個某種飛行道具（Bob 的筆最多 1 支；重筆箭不算）
    virtual int countOwnedBy(const Character& owner, ProjectileType type) const = 0;
};
