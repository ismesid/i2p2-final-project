#include "games/crown/TeleportEffect.h"

#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/CrownPlayer.h"

void TeleportEffect::apply(CrownPlayer& picker, CrownPlayer& opponent, CrownGame& game) {
    // 若剛好和牆重疊，這一幀最後的 resolveStuck() 會推到最近的空位。
    // （M6 加入跳下高台後：對手在空中時改用他的落地點，避免落進紅磚立面）
    picker.setPosition(opponent.position());
    game.flashHudIcon(picker, CrownConfig::ICON_TELEPORT);
}

std::string TeleportEffect::name() const { return "瞬移！"; }
bool TeleportEffect::isGood() const { return true; }
