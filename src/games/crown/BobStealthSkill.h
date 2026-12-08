#pragma once

#include "entities/Skill.h"

class CrownGame;
class CrownPlayer;

// Bob 大招：5 秒內隱形（每 0.5 秒在隱形／現形之間交替），期間再按大招 → 往面向瞬移 120 px（最多 2 次）。
// 隱形狀態只存在一個地方：擁有者身上的 Invisible 效果（來源 "bob"），
// HUD 的隱形圖示和 CrownGame 的「對手畫面要不要畫 Bob」都讀這個效果。
// 被暈眩 → 立刻現形，但 5 秒內剩下的瞬移次數仍可用。冷卻 10 秒從技能結束才開始。
class BobStealthSkill : public Skill {
public:
    BobStealthSkill(CrownPlayer& owner, CrownGame& game);

    void update(double dt) override;
    void onOwnerStunned() override;
    bool isActive() const override;

protected:
    bool activate() override;

private:
    bool teleport();   // 回傳是否真的瞬移（找不到可站的點就不消耗次數）

    CrownPlayer& player;
    CrownGame& game;   // 瞬移時放光效、播音效
    double skillTimer = 0;   // 技能還剩幾秒（> 0 = 使用中）
    int teleportsLeft = 0;
};
