#pragma once

#include "games/crown/ItemEffect.h"

// 加速：自己 ×1.5、5 秒（來源 "item"，和加速技能分開計時、互相相乘）
class SpeedUpEffect : public ItemEffect {
public:
    void apply(CrownPlayer& picker, CrownPlayer& opponent, CrownGame& game) override;
    std::string name() const override;
    bool isGood() const override;
};
