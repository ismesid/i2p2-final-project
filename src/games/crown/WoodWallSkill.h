#pragma once

#include "entities/Skill.h"

class CrownGame;
class CrownPlayer;
class WoodWall;

// Student 大招：在面前放一面橫的木牆（5 秒），雙方都會被擋；對手撞到暈眩 1.5 秒（每面牆一次）。
// 牆還在時再按一次 → 提早收回。冷卻 10 秒從「牆消失」才開始。
class WoodWallSkill : public Skill {
public:
    WoodWallSkill(CrownPlayer& owner, CrownGame& game);

    void update(double dt) override;
    bool isActive() const override;   // 牆還在 = 使用中

protected:
    bool activate() override;

private:
    void removeWall();   // 收回牆並開始冷卻

    CrownPlayer& player;
    CrownGame& game;
    WoodWall* wall = nullptr;   // 目前放著的牆（物件由 CrownGame 擁有，這裡只借用）
    double wallTimer = 0;       // 牆還剩幾秒
};
