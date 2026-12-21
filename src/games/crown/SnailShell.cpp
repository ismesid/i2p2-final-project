#include "games/crown/SnailShell.h"

#include "core/ResourceManager.h"
#include "games/crown/CrownConfig.h"
#include "games/crown/CrownPlayer.h"

SnailShell::SnailShell(ResourceManager& resources, const Vec2& spawn)
    : image(resources.bitmap(CrownConfig::SHELL_IMAGE)), stealCooldown(CrownConfig::STEAL_COOLDOWN) {
    pos = spawn;
}

void SnailShell::update(double dt) {
    stealCooldown.update(dt);
    if (holderPlayer) pos = holderPlayer->position();
}

void SnailShell::draw() {
    // 有人拿著：殼由持有者自己畫（抱殼走路圖裡就有殼，或胸前補畫），這裡不畫（計畫 013 M3）
    if (holderPlayer) return;
    // 地上：原尺寸，以 pos 為中心
    const float imageW = al_get_bitmap_width(image);
    const float imageH = al_get_bitmap_height(image);
    al_draw_bitmap(image, pos.x - imageW / 2, pos.y - imageH / 2, 0);
}

double SnailShell::sortY() const {
    if (holderPlayer) return holderPlayer->sortY() + 0.01;
    return pos.y + al_get_bitmap_height(image) / 2.0;
}

CrownPlayer* SnailShell::holder() const { return holderPlayer; }
bool SnailShell::isOnGround() const { return holderPlayer == nullptr; }

void SnailShell::giveTo(CrownPlayer& player) {
    if (holderPlayer) holderPlayer->setHoldingShell(false);
    holderPlayer = &player;
    holderPlayer->setHoldingShell(true);
    pos = player.position();
}

void SnailShell::startStealCooldown() { stealCooldown.start(); }
bool SnailShell::canBeStolen() const { return stealCooldown.ready(); }
double SnailShell::stealCooldownRemaining() const { return stealCooldown.remaining(); }
