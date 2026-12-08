#include "games/crown/SpeedUpEffect.h"

#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/CrownPlayer.h"

void SpeedUpEffect::apply(CrownPlayer& picker, CrownPlayer& /*opponent*/, CrownGame& /*game*/) {
    picker.addEffect(StatusType::SpeedUp, CrownConfig::ITEM_SPEED_SECONDS, CrownConfig::ITEM_SPEED_MULTIPLIER, "item");
}

std::string SpeedUpEffect::name() const { return "加速！"; }
bool SpeedUpEffect::isGood() const { return true; }
