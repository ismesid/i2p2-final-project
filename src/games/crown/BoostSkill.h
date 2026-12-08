#pragma once

#include "entities/Skill.h"

// 四個角色共通的加速（F／,）：1 秒內速度 ×1.5，冷卻 6 秒（按下就開始冷卻）。
// 用 "boost" 當效果來源，所以不會蓋掉道具加速（來源 "item"），兩者相乘。
class BoostSkill : public Skill {
public:
    explicit BoostSkill(Character& owner);

    void update(double dt) override;
    bool isActive() const override;

protected:
    bool activate() override;

private:
    double activeTimer = 0;   // 加速還剩幾秒（給 HUD 亮框）
};
