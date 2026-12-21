#include "games/crown/TopDownCharacter.h"

#include "core/AssetPaths.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "games/crown/CrownConfig.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
const char* DIR_NAMES[4] = {"up", "down", "left", "right"};
}

TopDownCharacter::TopDownCharacter(int playerIndex, CharacterId id, InputManager& input,
                                   ResourceManager& resources, TopDownWorld& world)
    : Character(playerIndex, id, 100), input(input), resources(resources), world(world) {
    // 載入 4 方向 × 4 格的走路圖與大招圖
    const CharacterInfo& info = CharacterInfo::get(id);
    for (int d = 0; d < 4; d++) {
        walk[d] = Animation(8);
        ult[d] = Animation(8);
        for (int f = 0; f < 4; f++) {
            walk[d].addFrame(resources.bitmap(info.framePath("walk", DIR_NAMES[d], f)));
            ult[d].addFrame(resources.bitmap(info.framePath("ult", DIR_NAMES[d], f)));
        }
    }
    // 抱殼走路圖（計畫 013 M3）：ResourceManager 缺檔會回傳洋紅方塊，所以先確認 16 張都在才載入；
    // 少任何一張，這個角色就整組不用，改在胸前畫殼（不會有的方向是新圖、有的方向是洋紅方塊）
    hasCarryFrames = info.hasAllFrames("carry");
    if (hasCarryFrames) {
        for (int d = 0; d < 4; d++) {
            carry[d] = Animation(8);
            for (int f = 0; f < 4; f++) carry[d].addFrame(resources.bitmap(info.framePath("carry", DIR_NAMES[d], f)));
        }
    }
    // 原圖高度不一樣（Bob 137、Mystery 155、Student／Roachy 169）→ 用「正面站立」那張算倍率，
    // 同一個角色的所有影格都用同一個倍率，動畫才不會忽大忽小
    ALLEGRO_BITMAP* stand = walk[DIR_DOWN].currentFrame();
    if (stand && al_get_bitmap_height(stand) > 0) {
        scale = CrownConfig::CHARACTER_DRAW_HEIGHT / al_get_bitmap_height(stand);
    }
}

double TopDownCharacter::drawScale() const { return scale; }

Rect TopDownCharacter::feetRect() const { return feetRectAt(pos); }

Rect TopDownCharacter::feetRectAt(const Vec2& p) const {
    // pos 是腳底中心，碰撞框在腳底往上 FEET_H 的範圍
    return Rect(p.x - FEET_W / 2, p.y - FEET_H, FEET_W, FEET_H);
}

Vec2 TopDownCharacter::readInputDirection() const {
    int player = playerIndex();
    double dx = 0;
    double dy = 0;
    if (input.isDown(player, Action::Left)) dx -= 1;
    if (input.isDown(player, Action::Right)) dx += 1;
    if (input.isDown(player, Action::Up)) dy -= 1;
    if (input.isDown(player, Action::Down)) dy += 1;
    return Vec2(dx, dy);
}

void TopDownCharacter::updateControl(double dt) {
    if (ultPoseTimer > 0) ultPoseTimer -= dt;
    stunSpin += dt;

    Vec2 dir = canMoveByInput() ? readInputDirection() : Vec2(0, 0);
    moving = (dir.x != 0 || dir.y != 0);
    if (!moving) {
        walk[dirIndex].reset();
        ult[dirIndex].reset();
        carry[dirIndex].reset();
        return;
    }

    // 面向：記下 8 方向；動畫用 4 方向（水平分量較大就是左右，否則上下，和舊作相同）
    setFacing(dir);
    if (std::abs(dir.x) > std::abs(dir.y)) {
        dirIndex = dir.x > 0 ? DIR_RIGHT : DIR_LEFT;
    } else {
        dirIndex = dir.y > 0 ? DIR_DOWN : DIR_UP;
    }

    // 斜走先正規化，避免斜向比較快
    const double stepLength = BASE_SPEED * speedMultiplier() * dt;
    if (moveBy(dir.normalized() * stepLength)) tryCornerSlide(dir, stepLength);
    walk[dirIndex].update(dt);
    ult[dirIndex].update(dt);
    carry[dirIndex].update(dt);
}

bool TopDownCharacter::moveBy(const Vec2& delta) {
    // 先 x 再 y；兩軸都走完整步才算沒被擋
    const bool fullX = moveAxis(delta.x, true);
    const bool fullY = moveAxis(delta.y, false);
    return !(fullX && fullY);
}

bool TopDownCharacter::moveAxis(double amount, bool horizontal) {
    if (amount == 0) return true;
    const Vec2 axis = horizontal ? Vec2(1, 0) : Vec2(0, 1);
    // 1. 整步不撞 → 直接走
    if (!world.isBlocked(feetRectAt(pos + axis * amount), *this)) {
        pos = pos + axis * amount;
        return true;
    }
    // 2. 會撞 → 每次往前 1 px（最後一次可能不到 1 px），走到剛好貼牆，不會留下一條縫
    const double sign = amount > 0 ? 1 : -1;
    double remaining = std::abs(amount);
    while (remaining > 0) {
        const double step = std::min(1.0, remaining);
        const Vec2 next = pos + axis * (step * sign);
        if (world.isBlocked(feetRectAt(next), *this)) break;
        pos = next;
        remaining -= step;
    }
    return false;
}

void TopDownCharacter::tryCornerSlide(const Vec2& dir, double stepLength) {
    // 斜走（兩軸都有輸入）不修正：斜走本來就會沿牆滑
    const bool horizontal = dir.x != 0;
    if (horizontal == (dir.y != 0)) return;

    const Vec2 forward = horizontal ? Vec2(dir.x * stepLength, 0) : Vec2(0, dir.y * stepLength);
    const Vec2 side = horizontal ? Vec2(0, 1) : Vec2(1, 0);   // 和前進方向垂直
    // 由近到遠找「往旁邊偏 offset px 後，這一步就不撞」的位置；同距離先試右（或下）再試左（或上）
    for (int offset = 1; offset <= CrownConfig::CORNER_NUDGE; ++offset) {
        for (int sign : {1, -1}) {
            const Vec2 shifted = pos + side * (offset * sign);
            if (world.isBlocked(feetRectAt(shifted), *this)) continue;            // 旁邊本身站不下
            if (world.isBlocked(feetRectAt(shifted + forward), *this)) continue;  // 偏過去還是會撞
            // 找到了：這一幀最多側移 CORNER_STEP px，下一幀再繼續，看起來是「滑」進去而不是瞬移
            const Vec2 target = pos + side * (std::min(CrownConfig::CORNER_STEP, double(offset)) * sign);
            if (!world.isBlocked(feetRectAt(target), *this)) pos = target;
            return;
        }
    }
}

ALLEGRO_BITMAP* TopDownCharacter::currentFrame() const {
    if (ultPoseTimer > 0) return ult[dirIndex].currentFrame();
    if (carrying && hasCarryFrames) return carry[dirIndex].currentFrame();
    return walk[dirIndex].currentFrame();
}

bool TopDownCharacter::needsChestShell() const { return carrying && (!hasCarryFrames || ultPoseTimer > 0); }

void TopDownCharacter::drawChestShell(float bob, float sizeScale) const {
    ALLEGRO_BITMAP* shell = resources.bitmap(CrownConfig::SHELL_IMAGE);
    const float w = static_cast<float>(CrownConfig::SHELL_HELD_W) * sizeScale;
    const float h = static_cast<float>(CrownConfig::SHELL_HELD_H) * sizeScale;
    const float cy = static_cast<float>(pos.y - CrownConfig::CHARACTER_DRAW_HEIGHT * CrownConfig::SHELL_HELD_Y) + bob;
    const float a = static_cast<float>(alpha);
    al_draw_tinted_scaled_bitmap(shell, al_map_rgba_f(a, a, a, a), 0, 0, al_get_bitmap_width(shell),
                                 al_get_bitmap_height(shell), static_cast<float>(pos.x) - w / 2, cy - h / 2, w, h, 0);
}

double TopDownCharacter::headTopY() const {
    ALLEGRO_BITMAP* frame = currentFrame();
    return frame ? pos.y - al_get_bitmap_height(frame) * scale : pos.y;
}

void TopDownCharacter::drawStunStars(float centerX, float headTop, float spriteW, bool front) const {
    // 3 顆暈眩漩渦沿著頭頂的橢圓繞圈；橢圓後半圈（sin < 0）畫在頭後面並變淡，看起來像繞著頭轉
    ALLEGRO_BITMAP* star = resources.bitmap(CrownConfig::STUN_STAR_IMAGE);
    const float starW = al_get_bitmap_width(star) * STUN_STAR_SCALE;
    const float starH = al_get_bitmap_height(star) * STUN_STAR_SCALE;
    const float radiusX = spriteW * 0.32f;
    const float radiusY = 8;
    const float a = static_cast<float>(alpha);
    for (int k = 0; k < 3; ++k) {
        const double theta = stunSpin * 4.5 + k * 2 * ALLEGRO_PI / 3;
        const bool isFront = std::sin(theta) >= 0;
        if (isFront != front) continue;
        const float x = centerX + static_cast<float>(std::cos(theta)) * radiusX;
        const float y = headTop + 4 + static_cast<float>(std::sin(theta)) * radiusY;
        const float fade = front ? a : a * 0.45f;
        al_draw_tinted_scaled_bitmap(star, al_map_rgba_f(fade, fade, fade, fade), 0, 0, al_get_bitmap_width(star),
                                     al_get_bitmap_height(star), x - starW / 2, y - starH / 2, starW, starH, 0);
    }
}

void TopDownCharacter::draw() {
    ALLEGRO_BITMAP* frame = currentFrame();
    if (!frame) return;

    float srcW = al_get_bitmap_width(frame);
    float srcH = al_get_bitmap_height(frame);
    float w = srcW * static_cast<float>(scale);
    float h = srcH * static_cast<float>(scale);
    float a = static_cast<float>(alpha);

    // 暈眩動畫（計畫 013）：以腳底為軸左右搖晃 ±8°，再加一點上下晃動
    float angle = 0;
    float bob = 0;
    if (isStunned()) {
        angle = static_cast<float>(std::sin(stunSpin * 6) * STUN_SWAY_DEGREES * ALLEGRO_PI / 180);
        bob = static_cast<float>(-std::abs(std::sin(stunSpin * 6)) * 3);
    }
    // 殼改成抱在胸前（計畫 013 M3），頭上不再有東西，暈眩漩渦直接繞著頭頂
    const float headTop = pos.y - h;

    if (isStunned()) drawStunStars(static_cast<float>(pos.x), headTop, w, false);   // 後半圈先畫
    // 背對鏡頭抱殼時，殼被身體擋住 → 在身體後面畫一個大一點的殼，讓殼邊從身體兩側露出來，看得出誰拿著殼
    if (carrying && !needsChestShell() && dirIndex == DIR_UP) drawChestShell(bob, CrownConfig::SHELL_BACK_SCALE);
    // 圖片底部中心對齊腳底（旋轉的軸心也在腳底）
    al_draw_tinted_scaled_rotated_bitmap(frame, al_map_rgba_f(a, a, a, a), srcW / 2, srcH, static_cast<float>(pos.x),
                                         static_cast<float>(pos.y) + bob, static_cast<float>(scale),
                                         static_cast<float>(scale), angle, 0);
    // 退回方案：圖裡沒有殼時，殼畫在角色圖上面（背對鏡頭時也畫在前面，才看得出誰拿著殼）
    if (needsChestShell()) drawChestShell(bob, 1.0f);
    if (isStunned()) drawStunStars(static_cast<float>(pos.x), headTop, w, true);
    // 頭上的 P1／P2 標記已拿掉（組員 A 2026-12-21）：兩位玩家用分割畫面與 HUD 分辨
}

bool TopDownCharacter::canMoveByInput() const { return inputEnabled && !isStunned(); }

void TopDownCharacter::setInputEnabled(bool enabled) { inputEnabled = enabled; }
void TopDownCharacter::setAlpha(double value) { alpha = value; }
void TopDownCharacter::showUltPose(double seconds) { ultPoseTimer = seconds; }
void TopDownCharacter::setCarrying(bool value) { carrying = value; }
bool TopDownCharacter::isMoving() const { return moving; }
double TopDownCharacter::alphaValue() const { return alpha; }
int TopDownCharacter::animationFrame() const { return walk[dirIndex].frameIndex(); }
