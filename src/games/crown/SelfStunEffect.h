#pragma once

#include "games/crown/ItemEffect.h"

// 自己暈眩 1.5 秒
class SelfStunEffect : public ItemEffect {
public:
    void apply(CrownPlayer& picker, CrownPlayer& opponent, CrownGame& game) override;
    std::string name() const override;
    bool isGood() const override;
};
