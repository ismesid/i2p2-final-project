#include "games/crown/SelfStunEffect.h"

#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/CrownPlayer.h"

void SelfStunEffect::apply(CrownPlayer& picker, CrownPlayer& /*opponent*/, CrownGame& /*game*/) {
    picker.stun(CrownConfig::ITEM_STUN_SECONDS);
}

std::string SelfStunEffect::name() const { return "暈眩！"; }
bool SelfStunEffect::isGood() const { return false; }
