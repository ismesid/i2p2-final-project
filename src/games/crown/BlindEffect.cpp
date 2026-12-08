#include "games/crown/BlindEffect.h"

#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/CrownPlayer.h"

void BlindEffect::apply(CrownPlayer& /*picker*/, CrownPlayer& opponent, CrownGame& /*game*/) {
    // 只加上 Blind 效果；CrownGame 畫圖時看到對手有 Blind，就把他那一側的鏡頭放大
    opponent.addEffect(StatusType::Blind, CrownConfig::BLIND_SECONDS, 1, "item");
}

std::string BlindEffect::name() const { return "對手視野縮小！"; }
bool BlindEffect::isGood() const { return true; }
