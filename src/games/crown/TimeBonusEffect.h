#pragma once

#include "games/crown/ItemEffect.h"

// +5 秒：持有秒數直接 +5（可能因此直接獲勝），HUD 顯示 1.5 秒的時鐘圖示
class TimeBonusEffect : public ItemEffect {
public:
    void apply(CrownPlayer& picker, CrownPlayer& opponent, CrownGame& game) override;
    std::string name() const override;
    bool isGood() const override;
};
