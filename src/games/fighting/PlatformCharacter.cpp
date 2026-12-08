#include "games/fighting/PlatformCharacter.h"

#include "core/InputManager.h"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

using namespace FightingConfig;

namespace {
// 讓 value 往 0 靠近 amount（不會衝過頭）
double approachZero(double value, double amount) {
    if (value > 0) return std::max(0.0, value - amount);
    return std::min(0.0, value + amount);
}
}  // namespace

PlatformCharacter::PlatformCharacter(int playerIndex, CharacterId id, InputManager& input, const FightingMap& map)
    : Character(playerIndex, id, MAX_HP), input(input), map(map) {
    pos = map.spawnPoint(playerIndex);
    // Character 預設面向 {0,1}（俯視角的「朝下」），平台遊戲要改成左右：P1 朝右、P2 朝左
    setFacing(Vec2(playerIndex == 1 ? 1 : -1, 0));
}

ALLEGRO_COLOR PlatformCharacter::playerColor(int playerIndex) {
    return playerIndex == 1 ? al_map_rgb(225, 85, 75) : al_map_rgb(65, 125, 225);
}

void PlatformCharacter::setControlEnabled(bool enabled) { controlEnabled = enabled; }

// ───────────────────────── 每幀更新 ─────────────────────────

void PlatformCharacter::updateControl(double dt) {
    recordInput();
    // 命中停頓中（dt = 0）：只記錄按鍵緩衝，位置與計時器都不動
    if (dt <= 0) return;

    updateTimers(dt);
    updateGuard();
    updateAttack(dt);
    updateJump();
    updateWalk(dt);
    applyGravity(dt);
    moveAndCollide(dt);
}

void PlatformCharacter::recordInput() {
    if (!controlEnabled) return;
    // 「剛按下」只在那一幀有效，所以先存進緩衝計時器，等可以動的時候再執行
    if (input.wasPressed(playerIndex(), Action::Up)) jumpBufferTimer = JUMP_BUFFER;
    if (input.wasPressed(playerIndex(), Action::Action1)) attackBufferTimer = ATTACK_BUFFER;
    if (input.wasPressed(playerIndex(), Action::Action2)) heavyBufferTimer = ATTACK_BUFFER;
}

void PlatformCharacter::updateTimers(double dt) {
    coyoteTimer -= dt;
    jumpBufferTimer -= dt;
    attackBufferTimer -= dt;
    heavyBufferTimer -= dt;
    heavyCooldown -= dt;
    guardStunTimer -= dt;
    dropTimer -= dt;
    flashTimer -= dt;
}

bool PlatformCharacter::isActing() const {
    return isStunned() || phase != AttackPhase::None || guardStunTimer > 0;
}

// ───────────────────────── 格擋 ─────────────────────────

void PlatformCharacter::updateGuard() {
    // 格擋硬直中一定維持格擋（不然連續攻擊的第二下就擋不到）
    if (guardStunTimer > 0) {
        guarding = true;
        return;
    }
    // 只有站在地面、按住下、沒在出招或受擊時才會格擋
    guarding = controlEnabled && onGround && !isStunned() && phase == AttackPhase::None &&
               input.isDown(playerIndex(), Action::Down);
}

bool PlatformCharacter::isGuarding() const { return guarding; }

int PlatformCharacter::modifyIncomingDamage(int amount) {
    if (!blockingThisHit) return amount;
    return std::max(1, static_cast<int>(std::lround(amount * GUARD_DAMAGE_RATIO)));
}

// ───────────────────────── 跳躍 ─────────────────────────

void PlatformCharacter::jump() {
    velocity.y = -JUMP_SPEED;
    onGround = false;
    standingOn = nullptr;
    jumpBufferTimer = 0;
    coyoteTimer = 0;
    jumpCutAvailable = true;
    guarding = false;   // 離地就不算格擋（同一幀的命中判定也不會被擋）
}

void PlatformCharacter::updateJump() {
    // 可變跳躍高度：跳起來後，上升中只要沒按住跳躍鍵 → 速度減半一次，跳得比較矮
    bool upDown = controlEnabled && input.isDown(playerIndex(), Action::Up);
    if (jumpCutAvailable && velocity.y < 0 && !upDown) {
        velocity.y *= JUMP_CUT;
        jumpCutAvailable = false;
    }

    // 出招、硬直中不能跳（緩衝會保留一下）；格擋中可以跳 → 等於解除格擋
    if (jumpBufferTimer <= 0 || isActing() || !controlEnabled) return;

    // 下穿平台：站在可下穿平台上，按住下＋跳 → 往下掉（優先於一般跳）
    bool downHeld = input.isDown(playerIndex(), Action::Down);
    if (downHeld && onGround && standingOn && standingOn->passThrough) {
        droppingFrom = standingOn;
        dropTimer = DROP_THROUGH_TIME;
        onGround = false;
        standingOn = nullptr;
        jumpBufferTimer = 0;
        coyoteTimer = 0;
        guarding = false;
        return;
    }

    if (coyoteTimer > 0) {
        jump();   // 地面跳（包含剛走出平台的土狼時間）
    } else if (airJumpsLeft > 0) {
        jump();   // 二段跳
        --airJumpsLeft;
    }
    // 都不行：緩衝留著，落地那一刻（0.1 秒內）就會自動跳
}

// ───────────────────────── 走路與物理 ─────────────────────────

void PlatformCharacter::updateWalk(double dt) {
    if (isStunned()) {
        // 被打飛：不能控制，水平速度慢慢減到 0
        velocity.x = approachZero(velocity.x, (onGround ? GROUND_FRICTION : AIR_FRICTION) * dt);
        return;
    }
    if (phase != AttackPhase::None) {
        if (onGround) velocity.x = 0;   // 地面出招會站定；空中出招保留原本的速度
        return;
    }

    int dir = 0;
    if (controlEnabled) {
        if (input.isDown(playerIndex(), Action::Left)) dir -= 1;
        if (input.isDown(playerIndex(), Action::Right)) dir += 1;
    }
    if (guarding) {
        // 格擋中不能移動，但可以按左右原地轉向（決定擋哪一邊）
        velocity.x = 0;
        if (dir != 0 && guardStunTimer <= 0) setFacing(Vec2(dir, 0));
        return;
    }
    velocity.x = dir * WALK_SPEED;
    if (dir != 0) setFacing(Vec2(dir, 0));
}

void PlatformCharacter::applyGravity(double dt) {
    // 上升和下落用不同重力：下落比較快，跳起來比較俐落、不會飄
    velocity.y += (velocity.y < 0 ? GRAVITY_UP : GRAVITY_FALL) * dt;
    if (velocity.y > MAX_FALL_SPEED) velocity.y = MAX_FALL_SPEED;
}

void PlatformCharacter::moveAndCollide(double dt) {
    const double halfW = BODY_W / 2;
    const double prevFeetY = pos.y;

    // 1. 先水平移動：碰到實心地面的「側邊」就推出去（例如掉進湖裡時貼著地面側邊）
    pos.x += velocity.x * dt;
    for (const Platform& p : map.platforms()) {
        if (p.passThrough) continue;
        if (!bodyRect().overlaps(p.box) || prevFeetY <= p.box.y + 1) continue;
        pos.x = (pos.x < p.box.center().x) ? p.box.x - halfW : p.box.right() + halfW;
    }

    // 2. 再垂直移動：只有「往下落、且上一幀腳底在平台頂端以上」才會站上去 → 單向平台
    pos.y += velocity.y * dt;
    onGround = false;
    standingOn = nullptr;
    if (velocity.y >= 0) {
        for (const Platform& p : map.platforms()) {
            if (p.passThrough && dropTimer > 0 && &p == droppingFrom) continue;   // 正在往下穿這塊
            bool overlapX = pos.x + halfW > p.box.x && pos.x - halfW < p.box.right();
            if (overlapX && prevFeetY <= p.box.y + 0.01 && pos.y >= p.box.y) {
                pos.y = p.box.y;
                velocity.y = 0;
                onGround = true;
                standingOn = &p;
                break;   // 一幀最多移動約 20 px（1200 px/s ÷ 60），不會同時穿過兩塊平台
            }
        }
    }

    if (onGround) {
        airJumpsLeft = AIR_JUMPS;
        coyoteTimer = COYOTE_TIME;   // 站著時一直補滿；離開平台後才開始倒數
        jumpCutAvailable = false;
    }
}

// ───────────────────────── 攻擊 ─────────────────────────

void PlatformCharacter::updateAttack(double dt) {
    // 招式三階段：前搖 → 判定 → 後搖 → 結束
    if (phase != AttackPhase::None) {
        phaseTimer -= dt;
        while (phaseTimer <= 0 && phase != AttackPhase::None) {
            if (phase == AttackPhase::Startup) {
                phase = AttackPhase::Active;
                phaseTimer += attack->active;
            } else if (phase == AttackPhase::Active) {
                phase = AttackPhase::Recovery;
                phaseTimer += attack->recovery;
            } else {
                phase = AttackPhase::None;
            }
        }
    }

    // 可以動了、而且緩衝裡有攻擊鍵 → 出招（格擋中不能出招）
    if (isActing() || !controlEnabled || guarding) return;
    if (heavyBufferTimer > 0 && heavyCooldown <= 0 && energy() >= HEAVY_COST) {
        // 重攻擊：能量集滿才能用，發動時能量歸零並開始冷卻
        spendEnergy(HEAVY_COST);
        heavyCooldown = HEAVY_COOLDOWN;
        startAttack(HEAVY_ATTACK);
    } else if (attackBufferTimer > 0) {
        startAttack(LIGHT_ATTACK);
    }
}

void PlatformCharacter::startAttack(const AttackData& data) {
    attack = &data;
    phase = AttackPhase::Startup;
    phaseTimer = attack->startup;
    attackConnected = false;
    attackBufferTimer = 0;
    heavyBufferTimer = 0;
}

double PlatformCharacter::heavyCooldownRatio() const { return std::max(0.0, heavyCooldown / HEAVY_COOLDOWN); }

Rect PlatformCharacter::bodyRect() const { return Rect(pos.x - BODY_W / 2, pos.y - BODY_H, BODY_W, BODY_H); }

bool PlatformCharacter::hasActiveHitbox() const { return phase == AttackPhase::Active && !attackConnected; }

Rect PlatformCharacter::attackHitbox() const {
    double chestY = pos.y - BODY_H * 0.6;
    double x = (facingSign() > 0) ? pos.x + BODY_W / 2 : pos.x - BODY_W / 2 - attack->reachW;
    return Rect(x, chestY - attack->reachH / 2, attack->reachW, attack->reachH);
}

const AttackData& PlatformCharacter::currentAttack() const { return *attack; }
void PlatformCharacter::markAttackConnected() { attackConnected = true; }
int PlatformCharacter::facingSign() const { return facing().x < 0 ? -1 : 1; }
bool PlatformCharacter::isAttacking() const { return phase != AttackPhase::None; }
const Platform* PlatformCharacter::platformBelow() const { return onGround ? standingOn : nullptr; }

// ───────────────────────── 受擊 ─────────────────────────

bool PlatformCharacter::receiveHit(const AttackData& hit, int direction) {
    // 正面格擋：正在格擋，而且面向攻擊者（攻擊者在 -direction 那一側）
    if (guarding && facingSign() == -direction) {
        blockingThisHit = true;
        takeDamage(hit.damage);   // 會經過覆寫的 modifyIncomingDamage → 只剩 20%
        blockingThisHit = false;
        guardStunTimer = hit.guardStun;
        guarding = true;
        return true;              // 不被擊退、不閃白
    }

    takeDamage(hit.damage);
    stun(hit.hitstun);
    phase = AttackPhase::None;   // 被打會中斷自己的招式
    jumpCutAvailable = false;    // 被打飛的上升速度不能被「放開跳躍鍵」砍半
    flashTimer = HIT_FLASH_TIME;
    setFacing(Vec2(-direction, 0));   // 轉向攻擊者

    guarding = false;

    // 擊退：HP 越低飛越遠 → 實際擊退 = 基礎擊退 × (1 + (100 − 目前 HP) / 100)
    double power = hit.knockback * (1.0 + static_cast<double>(MAX_HP - hp()) / MAX_HP);
    // 方向＝往被打的方向＋往上 30°
    const double angle = KNOCKBACK_ANGLE_DEG * ALLEGRO_PI / 180.0;
    applyKnockback(Vec2(direction * std::cos(angle) * power, -std::sin(angle) * power));
    return false;
}

void PlatformCharacter::applyKnockback(const Vec2& impulse) {
    velocity = impulse;
    if (impulse.y < 0) {
        onGround = false;
        standingOn = nullptr;
    }
}

// ───────────────────────── 繪製（F1：色塊） ─────────────────────────

void PlatformCharacter::draw() {
    Rect b = bodyRect();
    ALLEGRO_COLOR color = playerColor(playerIndex());
    if (flashTimer > 0) color = al_map_rgb(255, 255, 255);   // 受擊閃白
    else if (isStunned()) color = al_map_rgb_f(color.r * 0.7f, color.g * 0.7f, color.b * 0.7f);

    al_draw_filled_rounded_rectangle(b.x, b.y, b.right(), b.bottom(), 8, 8, color);
    al_draw_rounded_rectangle(b.x, b.y, b.right(), b.bottom(), 8, 8, al_map_rgb(40, 40, 50), 3);

    // 眼睛：看出面向
    double eyeX = pos.x + facingSign() * 12;
    al_draw_filled_circle(eyeX, b.y + 22, 6, al_map_rgb(255, 255, 255));
    al_draw_filled_circle(eyeX + facingSign() * 2, b.y + 22, 3, al_map_rgb(30, 30, 40));

    // 出招：前搖畫收拳，判定階段畫伸出的拳頭（就是判定框）
    if (phase == AttackPhase::Startup) {
        double fistX = pos.x + facingSign() * (BODY_W / 2);
        al_draw_filled_circle(fistX, pos.y - BODY_H * 0.6, 9, al_map_rgb(250, 220, 160));
    } else if (phase == AttackPhase::Active || phase == AttackPhase::Recovery) {
        Rect h = attackHitbox();
        double fistX = (facingSign() > 0) ? h.right() - 10 : h.x + 10;
        double chestY = h.center().y;
        float fistR = (attack == &HEAVY_ATTACK) ? 17 : 11;   // 重攻擊的拳頭比較大
        al_draw_line(pos.x, chestY, fistX, chestY, al_map_rgb(250, 220, 160), 8);
        al_draw_filled_circle(fistX, chestY, fistR, al_map_rgb(250, 220, 160));
        al_draw_circle(fistX, chestY, fistR, al_map_rgb(40, 40, 50), 2);
    }

    // 格擋：身體前方一面半透明護盾；剛擋下攻擊時比較亮
    if (guarding) {
        double shieldX = pos.x + facingSign() * (BODY_W / 2 + 6);
        float alpha = (guardStunTimer > 0) ? 0.9f : 0.55f;
        al_draw_filled_rounded_rectangle(shieldX - 5, b.y + 4, shieldX + 5, b.bottom() - 4, 4, 4,
                                         al_map_rgba_f(0.55f * alpha, 0.85f * alpha, 1.0f * alpha, alpha));
    }
}
