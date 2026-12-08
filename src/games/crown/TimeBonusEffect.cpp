#include "games/crown/TimeBonusEffect.h"

#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/CrownPlayer.h"

void TimeBonusEffect::apply(CrownPlayer& picker, CrownPlayer& /*opponent*/, CrownGame& game) {
    picker.addHoldTime(CrownConfig::ITEM_TIME_BONUS);
    game.flashHudIcon(picker, CrownConfig::ICON_TIME);
}

std::string TimeBonusEffect::name() const { return "+5 秒！"; }
bool TimeBonusEffect::isGood() const { return true; }
