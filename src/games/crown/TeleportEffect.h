#pragma once

#include "games/crown/ItemEffect.h"

// 瞬移：自己跳到對手的位置（對手持殼且搶奪冷卻好時，下一幀就會搶到），HUD 顯示 1.5 秒的瞬移圖示
class TeleportEffect : public ItemEffect {
public:
    void apply(CrownPlayer& picker, CrownPlayer& opponent, CrownGame& game) override;
    std::string name() const override;
    bool isGood() const override;
};
