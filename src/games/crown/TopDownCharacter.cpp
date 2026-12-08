#include "games/crown/TopDownCharacter.h"

#include "core/AssetPaths.h"
#include "core/InputManager.h"
#include "core/ResourceManager.h"
#include "ui/UiDraw.h"

#include <allegro5/allegro_primitives.h>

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
}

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
    double speed = BASE_SPEED * speedMultiplier();
    moveBy(dir.normalized() * (speed * dt));
    walk[dirIndex].update(dt);
    ult[dirIndex].update(dt);
}

bool TopDownCharacter::moveBy(const Vec2& delta) {
    bool blocked = false;
    // 先試 x
    Vec2 tryX(pos.x + delta.x, pos.y);
    if (!world.isBlocked(feetRectAt(tryX), *this)) {
        pos = tryX;
    } else if (delta.x != 0) {
        blocked = true;
    }
    // 再試 y
    Vec2 tryY(pos.x, pos.y + delta.y);
    if (!world.isBlocked(feetRectAt(tryY), *this)) {
        pos = tryY;
    } else if (delta.y != 0) {
        blocked = true;
    }
    return blocked;
}

ALLEGRO_BITMAP* TopDownCharacter::currentFrame() const {
    const Animation& anim = (ultPoseTimer > 0) ? ult[dirIndex] : walk[dirIndex];
    return anim.currentFrame();
}

double TopDownCharacter::headTopY() const {
    ALLEGRO_BITMAP* frame = currentFrame();
    return frame ? pos.y - al_get_bitmap_height(frame) : pos.y;
}

void TopDownCharacter::draw() {
    ALLEGRO_BITMAP* frame = currentFrame();
    if (!frame) return;

    // 圖片底部對齊腳底
    float w = al_get_bitmap_width(frame);
    float h = al_get_bitmap_height(frame);
    float a = static_cast<float>(alpha);
    al_draw_tinted_bitmap(frame, al_map_rgba_f(a, a, a, a), pos.x - w / 2, pos.y - h, 0);

    // 頭上由下往上依序是：蝸牛殼（持殼時，由 SnailShell 畫）→ 暈眩星星 → P1／P2 標記，三者不重疊
    const float headTop = pos.y - h;
    const float shellSpace = static_cast<float>(headDecorationHeight());
    const float starSize = static_cast<float>(STUN_ICON_SIZE);
    float stackTop = headTop - shellSpace;   // 目前已經堆到哪個高度

    // 暈眩中：頭頂上方畫暈眩星星並左右晃動
    if (isStunned()) {
        ALLEGRO_BITMAP* dizzy = resources.bitmap(AssetPaths::ICON_DIZZY);
        float sway = static_cast<float>(std::sin(stunSpin * 8) * 6);
        UiDraw::fitImage(dizzy, pos.x + sway, stackTop - 2 - starSize / 2, starSize, starSize,
                         al_map_rgba_f(a, a, a, a));
        stackTop -= starSize + 2;
    }

    // 最上面：P1 / P2 標記
    ALLEGRO_COLOR color = playerIndex() == 1 ? al_map_rgba_f(0.3f * a, 0.6f * a, 1.0f * a, a)
                                             : al_map_rgba_f(1.0f * a, 0.3f * a, 0.3f * a, a);
    float tipY = stackTop - 8;
    al_draw_filled_triangle(pos.x - 10, tipY - 14, pos.x + 10, tipY - 14, pos.x, tipY, color);
    ALLEGRO_FONT* font = resources.font(AssetPaths::FONT_CHINESE, 20);
    UiDraw::outlinedText(font, color, al_map_rgba_f(0, 0, 0, a), pos.x, tipY - 40, ALLEGRO_ALIGN_CENTRE,
                         playerIndex() == 1 ? "P1" : "P2", 2);
}

bool TopDownCharacter::canMoveByInput() const { return inputEnabled && !isStunned(); }

void TopDownCharacter::setInputEnabled(bool enabled) { inputEnabled = enabled; }
void TopDownCharacter::setAlpha(double value) { alpha = value; }
void TopDownCharacter::showUltPose(double seconds) { ultPoseTimer = seconds; }
bool TopDownCharacter::isMoving() const { return moving; }
double TopDownCharacter::alphaValue() const { return alpha; }
int TopDownCharacter::animationFrame() const { return walk[dirIndex].frameIndex(); }
