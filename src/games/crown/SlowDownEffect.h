#pragma once

#include "games/crown/ItemEffect.h"

// 減速：自己 ÷1.5、5 秒；持殼時不生效（CrownPlayer::speedMultiplier() 略過來源 "item" 的減速，同舊作）
class SlowDownEffect : public ItemEffect {
public:
    void apply(CrownPlayer& picker, CrownPlayer& opponent, CrownGame& game) override;
    std::string name() const override;
    bool isGood() const override;
};
