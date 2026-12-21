#include "games/fighting/PlatformCharacter.h"

#include "core/InputManager.h"
#include "games/fighting/ProjectileSpawner.h"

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

PlatformCharacter::PlatformCharacter(int playerIndex, CharacterId id, InputManager& input, const FightingMap& map,
                                     ProjectileSpawner& spawner)
    : Character(playerIndex, id, MAX_HP), input(input), map(map), spawner(spawner), moves(moveSetFor(id)) {
    move = &moves.light;
    placeAt(map.spawnPoint(playerIndex));
}

ALLEGRO_COLOR PlatformCharacter::playerColor(int playerIndex) {
    return playerIndex == 1 ? al_map_rgb(225, 85, 75) : al_map_rgb(65, 125, 225);
}

void PlatformCharacter::placeAt(const Vec2& spawn) {
    pos = spawn;
    velocity = Vec2(0, 0);
    pushTimer = 0;
    // Character 預設面向 {0,1}（俯視角的「朝下」），平台遊戲改成左右：面向世界中央（出生點是世界座標）
    setFacing(Vec2(spawn.x < WORLD_W / 2.0 ? 1 : -1, 0));
}

void PlatformCharacter::installSkill(std::unique_ptr<Skill> skill) {
    mySkill = skill.get();
    setSkill(0, std::move(skill));   // 技能的擁有權交給 Character 的技能欄（它會每幀更新冷卻）
}

void PlatformCharacter::setControlEnabled(bool enabled) { controlEnabled = enabled; }

// ───────────────────────── 每幀更新 ─────────────────────────

void PlatformCharacter::updateControl(double dt) {
    jumpEvent = false;   // 事件只維持一幀
    groundJumpEvent = false;
    landEvent = false;
    swingEvent = false;
    ultimateEvent = false;
    recordInput();
    // 命中停頓中（dt = 0）：只記錄按鍵緩衝，位置與計時器都不動
    if (dt <= 0) return;

    updateTimers(dt);
    rideMovingPlatform();
    if (forcedTimer > 0) {
        updateForcedMove(dt);   // 技能的強制位移：不走一般的跳／走／重力
        return;
    }
    updateGuard();
    updateAttack(dt);
    updateJump();
    updateWalk(dt);
    applyGravity(dt);
    moveAndCollide(dt);
    updatePushback(dt);
}

void PlatformCharacter::startPushback(double distance, int dir) {
    pushSpeed = dir * distance / FightingConfig::GUARD_PUSHBACK_TIME;
    pushTimer = FightingConfig::GUARD_PUSHBACK_TIME;
}

void PlatformCharacter::updatePushback(double dt) {
    // 和走路速度分開算：出招中地面速度會被歸零，推開也要照樣滑
    if (pushTimer <= 0) return;
    double step = std::min(dt, pushTimer);   // 最後一幀只滑剩下的時間，總距離剛好
    pos.x += pushSpeed * step;
    pushTimer -= dt;
}

void PlatformCharacter::recordInput() {
    if (!controlEnabled) return;
    // 「剛按下」只在那一幀有效，所以先存進緩衝計時器，等可以動的時候再執行
    if (input.wasPressed(playerIndex(), Action::Up)) jumpBufferTimer = JUMP_BUFFER;
    if (input.wasPressed(playerIndex(), Action::Action1)) attackBufferTimer = ATTACK_BUFFER;
    if (input.wasPressed(playerIndex(), Action::Action2)) heavyBufferTimer = ATTACK_BUFFER;
    if (input.wasPressed(playerIndex(), Action::Action3)) skillBufferTimer = ATTACK_BUFFER;
}

void PlatformCharacter::updateTimers(double dt) {
    coyoteTimer -= dt;
    jumpBufferTimer -= dt;
    attackBufferTimer -= dt;
    heavyBufferTimer -= dt;
    skillBufferTimer -= dt;
    heavyCooldown -= dt;
    guardStunTimer -= dt;
    dropTimer -= dt;
    flashTimer -= dt;
    skillAnimTimer -= dt;
    blockRecoilTimer -= dt;
    squashTimer -= dt;
    animTime += dt;
}

bool PlatformCharacter::isActing() const {
    return isStunned() || phase != AttackPhase::None || guardStunTimer > 0 || forcedTimer > 0;
}

void PlatformCharacter::rideMovingPlatform() {
    // 移動平台這一幀已經先移動了（FightingGame 先更新地圖），站在上面的人跟著移動同樣的距離。
    // 上下浮動的平台（湖畔小船）一定要在 moveAndCollide() 之前先套用 deltaY：
    // 平台往上移時，腳底若沒先跟上，「上一幀腳底在平台頂端以上」就不成立，角色會穿過平台掉下去。
    if (onGround && standingOn) {
        pos.x += standingOn->deltaX;
        pos.y += standingOn->deltaY;
    }
}

// ───────────────────────── 技能：強制位移與衝刺 ─────────────────────────

void PlatformCharacter::startForcedMove(const Vec2& v, double seconds, bool steerable) {
    forcedVelocity = v;
    forcedTimer = seconds;
    forcedSteerable = steerable;
    guarding = false;
    if (v.y < 0) {   // 往上飛：離開平台
        onGround = false;
        standingOn = nullptr;
    }
}

void PlatformCharacter::startDashAttack(const AttackData& data, double seconds) {
    dashAttack = &data;
    dashTimer = seconds;
    dashConnected = false;
    swingEvent = true;
}

void PlatformCharacter::updateForcedMove(double dt) {
    guarding = false;
    velocity = forcedVelocity;
    if (forcedSteerable && controlEnabled) {
        // 拍翅中可以左右微調（才飛得回平台）
        int dir = 0;
        if (input.isDown(playerIndex(), Action::Left)) dir -= 1;
        if (input.isDown(playerIndex(), Action::Right)) dir += 1;
        velocity.x += dir * FLUTTER_STEER;
        if (dir != 0) setFacing(Vec2(dir, 0));
    }
    // 最後一幀只移動剩下的時間，距離才會剛好（例：閃步 200 px，不會多走一幀）
    double step = std::min(dt, forcedTimer);
    moveAndCollide(step);

    forcedTimer -= dt;
    dashTimer -= dt;
    if (forcedTimer <= 0) {
        // 結束：水平速度歸零；往上飛的結束時垂直速度也歸零，之後照重力自然落下
        forcedTimer = 0;
        dashTimer = 0;
        velocity.x = 0;
        if (forcedVelocity.y != 0) velocity.y = 0;
    }
}

bool PlatformCharacter::isDashing() const { return dashTimer > 0; }

void PlatformCharacter::cancelDash() {
    dashTimer = 0;
    forcedTimer = 0;
    skillAnimTimer = 0;   // 停下來就不要再顯示技能姿勢
    velocity.x = 0;
}

void PlatformCharacter::onStunned() {
    // 被打中：技能的位移與衝刺判定立刻中斷（擊退速度由 receiveHit 之後設定）
    forcedTimer = 0;
    dashTimer = 0;
    pushTimer = 0;        // 被推開到一半被打：改由擊退接手
    skillAnimTimer = 0;   // 技能動畫也一起中斷，改顯示受擊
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
    jumpEvent = true;
    squashKind = Squash::Jump;   // 起跳：先壓扁再拉長
    squashTimer = 0.10;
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
        groundJumpEvent = true;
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
    int dir = 0;
    if (controlEnabled) {
        if (input.isDown(playerIndex(), Action::Left)) dir -= 1;
        if (input.isDown(playerIndex(), Action::Right)) dir += 1;
    }
    if (phase != AttackPhase::None) {
        // 空中出招保留原本的速度。地面：輕攻擊可以邊走邊打（速度打折、不轉身），
        // 重攻擊（大招）站定出招 → 輕招靈活、大招有份量（參考平台格鬥遊戲的走打／衝刺攻擊）
        if (onGround) velocity.x = (move == &moves.light) ? dir * WALK_SPEED * LIGHT_ATTACK_MOVE_FACTOR : 0;
        return;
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
                if (velocity.y > 200) {   // 真的從空中落下（不是站在平台上每幀的貼地）
                    landEvent = true;
                    squashKind = Squash::Land;
                    squashTimer = 0.12;
                }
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
                phaseTimer += move->data->active;
                if (move->kind != AttackKind::Shoot) swingEvent = true;
                // 射擊型：進入判定階段的那一幀射出一次飛行道具
                if (move->kind == AttackKind::Shoot) {
                    fireProjectile(*move->data, move->projectileSpeed, move->projectileType);
                }
            } else if (phase == AttackPhase::Active) {
                phase = AttackPhase::Recovery;
                phaseTimer += move->data->recovery;
            } else {
                phase = AttackPhase::None;
            }
        }
    }
    tryStartAttack();
}

void PlatformCharacter::tryStartAttack() {
    // 可以動了、而且緩衝裡有按鍵 → 出招（格擋中不能出招）。優先順序：重攻擊 > 輕攻擊 > 技能
    if (isActing() || !controlEnabled || guarding) return;

    if (heavyBufferTimer > 0 && heavyCooldown <= 0 && energy() >= HEAVY_COST) {
        // 重攻擊＝大招：能量集滿才能用，發動時能量歸零並開始冷卻
        // 同時發出「大招事件」→ FightingGame 在這一幀結尾凍結全場、播放大招演出（計畫 011）
        spendEnergy(HEAVY_COST);
        heavyCooldown = HEAVY_COOLDOWN;
        startAttack(moves.heavy);
        ultimateEvent = true;
    } else if (attackBufferTimer > 0 && !lightBlockedByPen()) {
        startAttack(moves.light);
    } else if (skillBufferTimer > 0 && mySkill) {
        // 技能：多型呼叫，不需要知道是哪一個角色的技能
        if (mySkill->tryActivate()) {
            skillBufferTimer = 0;
            // 技能動畫：至少 0.3 秒；有強制位移（閃步、衝刺、拍翅）就演到位移結束
            skillAnimTotal = std::max(SKILL_ANIM_TIME, forcedTimer);
            skillAnimTimer = skillAnimTotal;
        }
    }
}

bool PlatformCharacter::lightBlockedByPen() const {
    // Bob 的筆：場上已經有一支 → 不出招（不空揮），等筆消失；這段時間按 H 技能照樣可以用
    return moves.light.kind == AttackKind::Shoot &&
           spawner.countOwnedBy(*this, moves.light.projectileType) >= PEN_LIMIT;
}

void PlatformCharacter::startAttack(const Move& m) {
    move = &m;
    phase = AttackPhase::Startup;
    phaseTimer = m.data->startup;
    attackConnected = false;
    attackBufferTimer = 0;
    heavyBufferTimer = 0;
}

void PlatformCharacter::fireProjectile(const AttackData& data, double speed, ProjectileType type) {
    // 從胸口高度、身體前緣射出
    Vec2 center(pos.x + facingSign() * (BODY_W / 2 + data.reachW / 2), pos.y - BODY_H * 0.6);
    spawner.spawnProjectile(*this, data, center, facingSign(), speed, type);
}

double PlatformCharacter::heavyCooldownRatio() const { return std::max(0.0, heavyCooldown / HEAVY_COOLDOWN); }
double PlatformCharacter::skillCooldownRatio() const { return mySkill ? mySkill->cooldownRatio() : 0; }
void PlatformCharacter::refillForDemo() {
    addEnergy(MAX_ENERGY - energy());
    heavyCooldown = 0;
    if (mySkill) mySkill->resetCooldown();
}

void PlatformCharacter::clearEnergyForDemoEnd() { addEnergy(-energy()); }

double PlatformCharacter::heavyCooldownRemaining() const { return std::max(0.0, heavyCooldown); }
double PlatformCharacter::skillCooldownRemaining() const { return mySkill ? mySkill->cooldownRemaining() : 0; }

Rect PlatformCharacter::bodyRect() const { return Rect(pos.x - BODY_W / 2, pos.y - BODY_H, BODY_W, BODY_H); }

bool PlatformCharacter::hasActiveHitbox() const {
    if (dashTimer > 0) return !dashConnected;
    // 射擊型的判定在飛行道具身上，角色本身沒有判定框
    return phase == AttackPhase::Active && move->kind != AttackKind::Shoot && !attackConnected;
}

Rect PlatformCharacter::attackHitbox() const {
    const AttackData& a = currentAttack();
    double chestY = pos.y - BODY_H * 0.6;
    double x = (facingSign() > 0) ? pos.x + BODY_W / 2 : pos.x - BODY_W / 2 - a.reachW;
    return Rect(x, chestY - a.reachH / 2, a.reachW, a.reachH);
}

const AttackData& PlatformCharacter::currentAttack() const { return (dashTimer > 0) ? *dashAttack : *move->data; }
AttackKind PlatformCharacter::currentKind() const { return (dashTimer > 0) ? AttackKind::Melee : move->kind; }

void PlatformCharacter::markAttackConnected() {
    if (dashTimer > 0) dashConnected = true;   // 每次衝刺只命中一次
    else attackConnected = true;
}

int PlatformCharacter::facingSign() const { return facing().x < 0 ? -1 : 1; }
bool PlatformCharacter::isAttacking() const { return phase != AttackPhase::None || dashTimer > 0; }
bool PlatformCharacter::isOnGround() const { return onGround; }
const Platform* PlatformCharacter::platformBelow() const { return onGround ? standingOn : nullptr; }

// ───────────────────────── 受擊 ─────────────────────────

bool PlatformCharacter::receiveHit(const AttackData& hit, int direction, bool canBlock) {
    // 正面格擋：正在格擋，而且面向攻擊者（攻擊者在 -direction 那一側）
    if (canBlock && guarding && facingSign() == -direction) {
        blockingThisHit = true;
        takeDamage(hit.damage);   // 會經過覆寫的 modifyIncomingDamage → 只剩 20%
        blockingThisHit = false;
        guardStunTimer = hit.guardStun;
        guarding = true;
        blockRecoilTimer = BLOCK_RECOIL_TIME;
        return true;              // 不被擊退、不閃白
    }

    // 沒擋下（含「凍結前沒在格擋」的大招）：格擋硬直歸零，不然下一幀 updateGuard 又會把 guarding 設回 true
    guardStunTimer = 0;

    takeDamage(hit.damage);
    stun(hit.hitstun);           // 會呼叫 onStunned → 中斷技能位移
    heavyHitTaken = hit.shakeOnHit;   // 重攻擊、衝刺（會震畫面的招）→ 強受擊圖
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

// ───────────────────────── 繪製（計畫 007：角色圖片） ─────────────────────────

void PlatformCharacter::setSprites(const FighterSprites* s) { sprites = s; }

FighterAction PlatformCharacter::currentAction(int& index) const {
    // 依優先順序決定現在演哪個動作、第幾格
    index = 0;
    // 大招凍結中：演起手影格（依演出進度選格，凍結時角色不更新，所以進度由 FightingGame 給）
    if (ultimatePose >= 0) {
        index = static_cast<int>(ultimatePose * sprites->frameCount(FighterAction::Ultimate));
        return FighterAction::Ultimate;
    }
    if (isDead()) return FighterAction::Ko;
    if (isStunned()) {
        index = heavyHitTaken ? 1 : 0;   // 強受擊用第 1 格；沒有 fight_hit_1 時 FighterSprites 會夾回第 0 格
        return FighterAction::Hit;
    }
    if (skillAnimTimer > 0) {
        if (forcedTimer > 0 && forcedSteerable) {
            index = static_cast<int>(animTime * 10) % 2;   // 拍翅：兩格交替
        } else {
            // 一次性動作：依「已經過的時間 ÷ 總時間」選格，動畫長度永遠和技能時間同步
            double progress = 1.0 - skillAnimTimer / skillAnimTotal;
            index = static_cast<int>(progress * sprites->frameCount(FighterAction::Skill));
        }
        return FighterAction::Skill;
    }
    if (phase != AttackPhase::None) {
        // 招式：前搖＝第 0 格、判定＝第 1 格（伸出去的那格）、後搖＝最後一格 → 判定和畫面一定同步
        FighterAction action = (move == &moves.heavy) ? FighterAction::Heavy : FighterAction::Light;
        int count = sprites->frameCount(action);
        if (action == FighterAction::Heavy && count >= 6) {
            // 重攻擊 6 格（計畫 011）：前搖依進度播 0→1→2、判定播 3、後搖依進度播 4→5
            // 秒數不變，只是同一段時間塞更多格 → 動作更細緻、判定仍和畫面同步
            double total = (phase == AttackPhase::Startup) ? move->data->startup : move->data->recovery;
            double progress = (total > 0) ? std::clamp(1.0 - phaseTimer / total, 0.0, 0.999) : 0;
            if (phase == AttackPhase::Startup) index = static_cast<int>(progress * 3);
            else if (phase == AttackPhase::Active) index = 3;
            else index = 4 + static_cast<int>(progress * 2);
        } else {
            // 3 格：前搖＝第 0 格、判定＝第 1 格（伸出去的那格）、後搖＝最後一格
            index = (phase == AttackPhase::Startup) ? 0 : (phase == AttackPhase::Active) ? 1 : count - 1;
        }
        return action;
    }
    if (guarding) return FighterAction::Guard;
    if (!onGround) return (velocity.y < 0) ? FighterAction::Jump : FighterAction::Fall;
    if (std::abs(velocity.x) > 1) {
        index = static_cast<int>(animTime * 8) % 4;   // 走路：每秒 8 格循環
        return FighterAction::Walk;
    }
    index = static_cast<int>(animTime * 2) % 2;       // 待機：每秒 2 格（呼吸）
    return FighterAction::Idle;
}

void PlatformCharacter::drawSprite(ALLEGRO_BITMAP* bmp, double centerX, ALLEGRO_COLOR tint) const {
    // 畫布中心對準 centerX、畫布底邊對準腳底；朝左時以中心水平翻轉，位置不會偏移
    // 起跳／落地時寬高各乘上壓扁拉伸倍率（腳底位置不變）
    double kx = 1, ky = 1;
    squashScale(kx, ky);
    const float sx = static_cast<float>(sprites->scale() * kx);
    const float sy = static_cast<float>(sprites->scale() * ky);
    const float w = al_get_bitmap_width(bmp);
    const float h = al_get_bitmap_height(bmp);
    int flags = (facingSign() < 0) ? ALLEGRO_FLIP_HORIZONTAL : 0;
    al_draw_tinted_scaled_bitmap(bmp, tint, 0, 0, w, h, centerX - w * sx / 2, pos.y - h * sy, w * sx, h * sy, flags);
}

void PlatformCharacter::squashScale(double& sx, double& sy) const {
    sx = sy = 1;
    if (squashTimer <= 0) return;
    if (squashKind == Squash::Jump) {
        // 前 0.05 秒壓扁（寬 106%、高 94%），後 0.05 秒拉長（寬 96%、高 106%）
        bool first = squashTimer > 0.05;
        sx = first ? 1.06 : 0.96;
        sy = first ? 0.94 : 1.06;
    } else if (squashKind == Squash::Land) {
        // 前 0.05 秒壓低（寬 108%、高 90%），後 0.07 秒慢慢回彈到原樣
        if (squashTimer > 0.07) {
            sx = 1.08;
            sy = 0.90;
        } else {
            double k = squashTimer / 0.07;   // 1 → 0
            sx = 1 + 0.08 * k;
            sy = 1 - 0.10 * k;
        }
    }
}

void PlatformCharacter::draw() {
    if (!sprites) return;
    int index = 0;
    FighterAction action = currentAction(index);
    ALLEGRO_BITMAP* bmp = sprites->frame(action, index);
    if (!bmp) return;

    // 衝刺：身後兩個半透明殘影
    if (dashTimer > 0) {
        for (int i = 2; i >= 1; --i) {
            float a = 0.4f / i;
            drawSprite(bmp, pos.x - facingSign() * 30.0 * i, al_map_rgba_f(a, a, a, a));
        }
    }

    // 剛擋下攻擊：畫面往後縮幾 px（只是繪製偏移，碰撞框不動）
    double drawX = pos.x;
    if (blockRecoilTimer > 0) drawX -= facingSign() * BLOCK_RECOIL_PX * (blockRecoilTimer / BLOCK_RECOIL_TIME);

    // 本體：受擊硬直中稍微變暗
    ALLEGRO_COLOR tint = isStunned() ? al_map_rgb(200, 200, 200) : al_map_rgb(255, 255, 255);
    drawSprite(bmp, drawX, tint);

    // 受擊閃白：用「相加」混色再畫一次 → 顏色往白色加亮，畫完立刻恢復預設混色
    if (flashTimer > 0) {
        int op, src, dst;
        al_get_blender(&op, &src, &dst);
        al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ONE);
        drawSprite(bmp, drawX, al_map_rgb(255, 255, 255));
        al_set_blender(op, src, dst);
    }

    drawAttack();

    // 格擋：不畫護盾（計畫 011：拿掉「塑膠牆」），格擋姿勢圖本身就是防守；
    // 只在防守部位（書、交叉前腳、筆、舉起的手）每 0.4 秒閃一下小高光
    if (guarding && ultimatePose < 0) {
        double phaseInCycle = std::fmod(animTime, GUARD_GLINT_PERIOD) / GUARD_GLINT_PERIOD;
        if (phaseInCycle < 0.3) drawGuardGlint(al_map_rgb(255, 245, 215), 3);
    }
}

Vec2 PlatformCharacter::guardAnchor() const {
    GuardAnchor a = guardAnchorFor(characterId());
    return Vec2(pos.x + facingSign() * a.dx, pos.y + a.dy);
}

void PlatformCharacter::drawGuardGlint(ALLEGRO_COLOR color, float size) const {
    // 小小的十字星光：一個方塊＋上下左右四個點（像素風，不用圖片）
    Vec2 c = guardAnchor();
    float x = static_cast<float>(c.x);
    float y = static_cast<float>(c.y);
    al_draw_filled_rectangle(x - size / 2, y - size / 2, x + size / 2, y + size / 2, color);
    al_draw_filled_rectangle(x - size / 2, y - size * 2, x + size / 2, y - size, color);
    al_draw_filled_rectangle(x - size / 2, y + size, x + size / 2, y + size * 2, color);
    al_draw_filled_rectangle(x - size * 2, y - size / 2, x - size, y + size / 2, color);
    al_draw_filled_rectangle(x + size, y - size / 2, x + size * 2, y + size / 2, color);
}

bool PlatformCharacter::ultimateStartedThisFrame() const { return ultimateEvent; }

bool PlatformCharacter::isUsingHeavy() const {
    return phase != AttackPhase::None && move == &moves.heavy && dashTimer <= 0;
}

bool PlatformCharacter::isInHeavyStartup() const { return phase == AttackPhase::Startup && move == &moves.heavy; }

void PlatformCharacter::setUltimatePose(double progress) { ultimatePose = progress; }

void PlatformCharacter::drawAttack() const {
    // 圖片已經畫出出拳、揮書、拉弓；這裡只補「圖片畫不出來的判定範圍」：Roachy 拉人的長前腳（220 px）
    if (phase != AttackPhase::Active || move->kind != AttackKind::Pull) return;
    Rect h = attackHitbox();
    double chestY = h.center().y;
    double frontX = pos.x + facingSign() * (BODY_W / 2);
    double tipX = (facingSign() > 0) ? h.right() : h.x;
    al_draw_line(frontX, chestY, tipX, chestY, al_map_rgb(110, 70, 40), 4);
    al_draw_filled_circle(tipX, chestY, 7, al_map_rgb(110, 70, 40));
}

bool PlatformCharacter::jumpedThisFrame() const { return jumpEvent; }
bool PlatformCharacter::groundJumpedThisFrame() const { return groundJumpEvent; }
bool PlatformCharacter::landedThisFrame() const { return landEvent; }
bool PlatformCharacter::swungThisFrame() const { return swingEvent; }
