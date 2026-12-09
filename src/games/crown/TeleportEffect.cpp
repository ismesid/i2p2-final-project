#include "games/crown/TeleportEffect.h"

#include "core/AudioManager.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownGame.h"
#include "games/crown/CrownPlayer.h"

void TeleportEffect::apply(CrownPlayer& picker, CrownPlayer& opponent, CrownGame& game) {
    // 瞬移到對手的位置；若剛好和牆重疊，這一幀最後的 resolveStuck() 會推到最近的空位。
    game.addEffectSprite(picker.position(), CrownGame::TELEPORT_GLOW, &picker);
    picker.setPosition(opponent.position());
    game.addEffectSprite(picker.position(), CrownGame::TELEPORT_GLOW, &picker);
    game.audio().playSfx(CrownConfig::SFX_TELEPORT);
    game.flashHudIcon(picker, CrownConfig::ICON_TELEPORT);
}

std::string TeleportEffect::name() const { return "瞬移！"; }
bool TeleportEffect::isGood() const { return true; }
