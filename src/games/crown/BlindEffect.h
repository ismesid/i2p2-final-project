#pragma once

#include "games/crown/ItemEffect.h"

// 視野縮小：對手的鏡頭放大到 2 倍 3 秒，看得到的範圍變小
class BlindEffect : public ItemEffect {
public:
    void apply(CrownPlayer& picker, CrownPlayer& opponent, CrownGame& game) override;
    std::string name() const override;
    bool isGood() const override;
};
