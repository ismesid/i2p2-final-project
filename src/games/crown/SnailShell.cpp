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
    const float imageW = al_get_bitmap_width(image);
    const float imageH = al_get_bitmap_height(image);
    if (!holderPlayer) {
        // 地上：原尺寸，以 pos 為中心
        al_draw_bitmap(image, pos.x - imageW / 2, pos.y - imageH / 2, 0);
        return;
    }

    // 頭上：縮小一點，底部貼著持有者頭頂；透明度跟著持有者（M4 Bob 隱形時一起變淡）
    const float w = static_cast<float>(CrownConfig::SHELL_HEAD_W);
    const float h = static_cast<float>(CrownConfig::SHELL_HEAD_H);
    const float x = static_cast<float>(holderPlayer->position().x) - w / 2;
    const float bottom = static_cast<float>(holderPlayer->headTopY() - CrownConfig::SHELL_HEAD_GAP);
    const float a = static_cast<float>(holderPlayer->alphaValue());
    al_draw_tinted_scaled_bitmap(image, al_map_rgba_f(a, a, a, a), 0, 0, imageW, imageH, x, bottom - h, w, h, 0);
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

void SnailShell::drop(const Vec2& groundPos) {
    if (holderPlayer) holderPlayer->setHoldingShell(false);
    holderPlayer = nullptr;
    pos = groundPos;
}

void SnailShell::startStealCooldown() { stealCooldown.start(); }
bool SnailShell::canBeStolen() const { return stealCooldown.ready(); }
double SnailShell::stealCooldownRemaining() const { return stealCooldown.remaining(); }
