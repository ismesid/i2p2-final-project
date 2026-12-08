#include "games/crown/SlowDownEffect.h"

#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/CrownPlayer.h"

void SlowDownEffect::apply(CrownPlayer& picker, CrownPlayer& /*opponent*/, CrownGame& /*game*/) {
    picker.addEffect(StatusType::SlowDown, CrownConfig::ITEM_SLOW_SECONDS, CrownConfig::ITEM_SLOW_DIVISOR, "item");
}

std::string SlowDownEffect::name() const { return "減速！"; }
bool SlowDownEffect::isGood() const { return false; }
